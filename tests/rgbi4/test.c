// Exercise the real view renderer with synthetic DMA input and a host framebuffer.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "capture.h"
#include "source.h"
#include "video.h"
#include "view.h"
#include "rgbi4.h"

static const source_mode_t mode = { .data_bits = 4, .active_w = 640, .def_vscale = 2 };
static uint32_t raw[480][164], fb[56000], expanded[160];
static uint8_t palette[16] = {0,21,32,53,8,29,36,61,2,23,34,55,10,31,42,63};
static uint16_t pairs[256];
static uint phase, display_lines = 480;
uint32_t capture_field_phase(void) { return phase; }
uint32_t capture_line_cycles(void) { return 16380; }
static uint depth, height, os, rows, first, repeat;

const source_mode_t *source_active(void) { return &mode; }
uint capture_width(void) { return 656; }
uint capture_height(void) { return height; }
uint capture_oversample(void) { return os; }
uint capture_samples(void) { return 656 * os; }
uint32_t capture_spp(void) { return os << 16; }
const uint8_t *capture_raw_line(uint y) { assert(y < height); return (const uint8_t *)raw[y]; }
uint32_t *video_fb(void) { return fb; }
uint video_fb_width(void) { return 640; }
uint video_fb_bpp(void) { return depth; }
uint video_fb_words(void) { return 640 * depth / 32; }
uint video_fb_rows(void) { return depth == 4 ? display_lines : 350; }
uint video_lines(void) { return display_lines; }
const uint8_t *video_cga_rgb222(void) { return palette; }
const uint8_t *video_ega_rgb222(void) { return NULL; }
const uint16_t *video_rgbi_pairs(void) { return pairs; }
void video_set_vmap(uint f, uint r, uint n) { first = f; repeat = r; rows = n; }

static void check(int offset, uint scale)
{
    memset(fb, 0xab, sizeof fb);
    view_set_hpos(offset);
    view_set_vscale(scale);
    view_render();
    uint n = height > 480 / scale ? 480 / scale : height;
    assert(rows == n && repeat == scale && first == (480 - n * scale) / 2);
    for (uint y = 0; y < n; ++y) {
        const uint8_t *line = (const uint8_t *)(fb + y * video_fb_words());
        if (depth == 4) {
            rgbi4_expand(expanded, line, 640, pairs);
            line = (const uint8_t *)expanded;
        }
        const uint8_t *src = capture_raw_line(y + (height - n) / 2);
        for (int x = 0; x < 640; ++x) {
            int k = x - offset;
            uint s = (uint)k * os + os / 2;
            uint index = k < 0 || k >= 656 ? 0 : (src[s/2] >> (4*(s%2))) & 15;
            assert(line[x] == palette[index]);
        }
    }
    assert(fb[n * video_fb_words()] == 0xababababu);
}

static void test_weave(void)
{
    depth = 4;
    os = 1;
    view_set_hpos(0);
    view_set_vscale(2);
    for (uint swap = 0; swap < 2; ++swap) {
        view_field_mode(true, swap, 0);
        for (uint i = 0; i < 10; ++i) {
            phase = i & 1 ? 8190 : 0;
            height = i & 1 ? 310 : 308;
            memset(raw, i & 1 ? 0x55 : 0xaa, sizeof raw);
            for (uint y = 0; y < height; ++y) raw[y][0] = y;
            view_render();
        }
        assert(repeat == 1 && rows == 480);
        for (uint y = 0; y < 480; ++y) {
            assert(fb[y * 80] == y / 2 + 34 + ((y & 1) ^ swap));
            assert(fb[y * 80 + 79] == (((y & 1) ^ swap) ? 0x55555555u : 0xaaaaaaaau));
        }
        view_render(); // one missed field
        assert(repeat == 1);
        view_render(); // progressive input
        assert(repeat == 2 && rows == 240);
    }
    // Reacquire after a live switch and hold both crop origins through jitter.
    view_field_mode(true, false, 0);
    for (uint i = 0; i < 16; ++i) {
        phase = i < 8 ? 0 : (i & 1 ? 8184 : 0);
        height = i < 8 ? 309 : (i & 1 ? 310 : 308);
        view_render();
        if (i < 8) assert(repeat == 2);
    }
    assert(repeat == 1 && rows == 480);
    phase = 0;
    height = 307;
    view_render();
    assert(fb[0] == 34 && fb[80] == 35);
    phase = UINT32_MAX;
    view_render();
    assert(repeat == 2);
    view_field_mode(false, false, 0);
    for (uint i = 0; i < 10; ++i) {
        phase = i & 1 ? 8184 : 0;
        view_render();
        assert(repeat == 2);
    }
    view_field_reset();
}

static void test_ifli576(void)
{
    display_lines = 576;
    depth = 4;
    os = 1;
    view_set_hpos(0);
    view_set_vpos(-8);
    view_set_vscale(2);
    view_field_mode(true, false, 0);
    memset(fb, 0xab, sizeof fb);
    for (uint f = 0; f < 10; ++f) {
        phase = f & 1 ? 8184 : 0;
        height = f & 1 ? 313 : 311;
        for (uint y = 0; y < height; ++y)
            for (uint w = 0; w < 80; ++w)
                raw[y][w] = (y * 2 + (f & 1)) * 80 + w;
        view_render();
    }
    assert(first == 0 && rows == 576 && repeat == 1);
    for (uint y = 0; y < 576; ++y)
        for (uint w = 0; w < 80; ++w)
            assert(fb[y * 80 + w] == (y + 38 + 2 * (y & 1)) * 80 + w);
    assert(fb[576 * 80] == 0xababababu);
    height = 309;
    phase = 0;
    for (uint i = 0; i < 4; ++i) view_render();
    assert(first == 0 && rows == 288 && repeat == 2);
}

int main(void)
{
    rgbi4_build(pairs, palette);
    for (uint i = 0; i < 256; ++i)
        assert(pairs[i] == (palette[i%16] | palette[i/16] << 8));
    for (uint y = 0; y < 480; ++y)
        for (uint x = 0; x < sizeof raw[y]; ++x)
            ((uint8_t *)raw[y])[x] = (uint8_t)(x * 37 + y * 13);
    view_init();
    const int offsets[] = {-19, -16, -3, 0, 1, 16};
    for (depth = 4; depth <= 8; depth += 4)
        for (os = 1; os <= 2; ++os)
            for (uint i = 0; i < sizeof offsets / sizeof offsets[0]; ++i) {
                height = 309; check(offsets[i], 2);
                height = 261; check(offsets[i], 1);
                if (depth == 4) { height = 480; check(offsets[i], 1); }
            }
    test_weave();
    test_ifli576();
    puts("PASS: weave, swap, progressive fallback, 256 palette pairs, 60 render cases plus 576p IFLI and progressive fallback");
}
