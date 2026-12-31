#ifndef TTL2DVI_VIEW_H
#define TTL2DVI_VIEW_H

#include <stdbool.h>
#include "pico/types.h"     // uint

// Apply the active source's defaults. Call once, after video_init().
void view_init(void);

// Composite the last captured frame into the DVI framebuffer. Call after a
// successful capture_grab().
void view_render(void);
#ifdef TTL_C128_PACKED
void view_field_reset(void);
void view_field_mode(bool enabled, bool swap, int offset);
int  view_field_get_mode(void);     // 0 = off, 1 = auto, 2 = swap
int  view_field_get_offset(void);   // -4..4
void view_field_status(void);
#endif

// Grey level (0..3) for VIDEO alone and VIDEO+INTENSITY. Applies next frame.
void view_set_mda_levels(uint normal, uint bright);
uint view_get_mda_normal(void);
uint view_get_mda_bright(void);

// Display-side framing, applies next frame. vscale 1..4 shows each source line
// on N display lines (core1 repeats it); vpos (source lines, + = down) and
// hpos (source px, + = right) move the already captured image.
void view_set_vscale(int n);
uint view_get_vscale(void);
void view_set_vpos(int n);
int  view_get_vpos(void);
void view_set_hpos(int n);
int  view_get_hpos(void);

#endif
