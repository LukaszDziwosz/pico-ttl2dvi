#ifndef TTL2DVI_RGBI4_H
#define TTL2DVI_RGBI4_H

#include <stdint.h>

// Capture and framebuffer both put the left pixel in the low nibble.
// One table lookup expands two indices, including the CGA brown correction.
static inline void rgbi4_build(uint16_t pairs[256], const uint8_t rgb[16])
{
    for (unsigned i = 0; i < 256; ++i)
        pairs[i] = rgb[i & 15u] | (uint16_t)rgb[i >> 4] << 8;
}

// RP2350 is little-endian. Emit four RGB222 pixels per aligned SIO input word.
static inline void rgbi4_expand(uint32_t *restrict dst, const uint8_t *restrict src,
                                unsigned pixels, const uint16_t pairs[256])
{
    for (unsigned i = 0; i < pixels / 4; ++i)
        dst[i] = pairs[src[2*i]] | (uint32_t)pairs[src[2*i+1]] << 16;
}

#endif
