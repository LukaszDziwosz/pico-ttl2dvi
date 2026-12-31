# C128 packed framebuffer experiment

Enable `TTL_C128_PACKED` to test 4-bit RGBI storage and automatic field
weaving. The default build still uses 8-bit RGB222. Select C128 with
`source 2` and use the standard vertical scale of 2.

| C128 storage | Bytes per row | Bytes for 640 × 480 | Display rows available |
|---|---:|---:|---:|
| RGB222 in bytes | 640 | 307,200 | 350 |
| Packed RGBI | 320 | 153,600 | 480 |

The shared 224,000-byte allocation still accommodates EGA. The packed C128
image leaves 70,400 bytes inside that allocation, not additional heap.
Capture still uses a separate 196,000-byte raw buffer for one grab.

At 1× sampling, core 0 can copy the packed input directly when the crop is
byte-aligned. Core 1 expands two indices at a time using a shared 256-entry
RGB222 lookup table. The scratch buffer holds a single expanded scanline.
The menu draws on that line before the existing RP2350 SIO TMDS encoder
processes it. Both paths use the same palette and brown correction.

## Field detection and alignment

A fourth PIO0 state machine counts from the falling edge of VSYNC until
HSYNC is high. Core 0 tags each DMA capture with its starting phase. After
four alternating transitions it writes the two phases into even and odd
rows and shows the combined image at 1×. Two consecutive repeats return
to ordinary line doubling. A single dropped field cannot reverse the order.

In Matrix VDC 80×50 we measured phases near 0 and 8,184 clocks on a
16,380-clock line. The two captures contained 308 and 310 rows. Giving
both the same crop split character strokes. Centring each 240-row window
separately starts them at 34 and 35. The Mini reproduced these offsets
automatically after reboot. The monitor showed stable, correctly formed
characters with this alignment.

OSD and USB console controls allow overriding automatic weaving when
checking an unfamiliar timing. In the on-screen menu under **Picture**,
**Weave** selects `off` / `auto` / `swap` and **Weave offset** adjusts the
half-line field from −4 to 4. Default C128 per-timing framing is pre-seeded
for PAL (`15.63 kHz`: `bp 188, vpos 0`) and NTSC (`15.75 kHz`: `bp 180,
vpos -6`), and can be overridden or saved in a profile slot.

| Command | Effect |
|---|---|
| `weave` | Report lock, phase delays in clocks, heights, counters and crop origins |
| `weave off` | Show one field at a time for comparison |
| `weave auto` | Reacquire phase and automatically centre both fields |
| `weave swap` | Exchange even and odd output rows |
| `weave auto -1` | Adjust the half-line field by −1 source row relative to automatic centring. Both auto and swap take offsets from −4 to 4 |
| `weave dump` | Pause capture and print the displayed framebuffer between `@@RGBI` and `@@END`, one hex digit per pixel, excluding the OSD |

This combines fields from different instants. Fast motion can show combing.
The existing `capture` command still reads just one field.

## Build and host checks

From the repository root with the Pico SDK configured, run:

```sh
sh tests/rgbi4/run.sh
for packed in OFF ON; do
    dir=build/c128-$packed
    cmake -S . -B "$dir" -G Ninja -DCMAKE_BUILD_TYPE=Release -DTTL_BOARD=pizero \
        -DTTL_C128_PACKED="$packed" -DTTL_VIDEO_PROFILE=ON
    cmake --build "$dir" --target ttl2dvi
done
```

The host test links the actual view renderer to synthetic capture and display
buffers. It checks every palette pair, scaling, clipping, horizontal offsets,
1× and 2× sampling and all 480 packed rows. It cannot measure RP2350 timing.

## On-board comparison

Both builds output `apps/ttl2dvi/ttl2dvi.uf2` under their build directories.
Use the same C128 settings and scene for both. Select `source 2` if needed.
Read `status` twice at least 30 seconds apart per scene. Repeat with the
menu visible. Save the input timing, line range and CORE1 output together.

At the stock C128 clock, 812 total output pixels × 10 clocks gives **8,120
cycles per output line**, or 31.72 µs at 256 MHz. Input HSYNC is not the
display deadline. Profiling uses core 1 SysTick without an interrupt.

| CORE1 field | Meaning |
|---|---|
| bpp, rows | Storage depth and maximum display rows, not captured field height |
| budget | Available core clocks per output line, including horizontal blanking |
| avg, palette | Latest frame's mean cycles per active line and the subset spent expanding indices |
| peak, over | Worst measured line and count above budget since boot |
| missed | Cumulative active lines for which the DMA IRQ found no encoded buffer |
| frames | Completed encoder passes since boot |

Timing starts after acquiring a free buffer and ends after queuing the
encoded line. It includes row selection, palette expansion, OSD, encoding
and any interrupt time in that interval. Queue waits for a free buffer and
profiling bookkeeping are excluded. Compare changes in counters. A queued
line can absorb a slow iteration, so check actual misses as well as peaks.

| Scene | Check |
|---|---|
| BASIC and Colour menu | Compare text, all 16 colours, borders, OSD and scanlines |
| Matrix Code rain | Watch scrolling and compare missed lines under sustained motion |
| VDCMania | Record timing changes, lock recovery and framing across scenes |
| Busted Boulders (640 × 480) | Record field heights and timing now. Check all 480 distinct rows and field order after weaving is implemented |

With field weaving enabled, look for sustained headroom and no increase
in missed lines in either build. A USB raw capture shows the input samples,
so also inspect the physical HDMI output for display-side errors.

## Matrix VDC 80×50 measurements before weaving

On the Mini through-hole board with stock 0.2.4, the tester reported a
steady 80×25 picture and flicker in 80×50. Both profiled 0.3.1 builds
retained source 2, 256 MHz sysclk, 16 MHz sampling, BP 180, phase 10 and
vertical scale 2. In 80×50, both stayed locked near 15.63 kHz and 50 Hz,
with 308–310 lines per capture. The tester saw the same picture and colours
on the packed build.

Each row covers four snapshots about ten seconds apart. Averages are the
range of the sampled frame means in cycles per output line. Peaks and
missed lines are cumulative since boot through the end of each run.

| Storage | Live OSD | Average | Palette | Peak | Over budget | Missed |
|---|---|---:|---:|---:|---:|---:|
| 8-bit | Off | 4,300–4,301 | 0 | 5,699 | 0 | 0 |
| 8-bit | On | 4,332–4,333 | 0 | 5,900 | 0 | 0 |
| 4-bit | Off | 6,175 | 1,851 | 7,268 | 0 | 0 |
| 4-bit | On | 6,196 | 1,851 | 7,455 | 0 | 0 |

The packed path completed 1,814 encoder passes in each measurement window.
The worst observed line left 665 cycles (2.60 µs) of the 8,120-cycle budget.
This supports testing field detection and weaving on core 0 while keeping
core 1 unchanged. Repeat the timing checks with weaving enabled because the
two cores will contend for memory differently.

## Matrix VDC live switching with automatic weaving

The Mini passed the 80×50 → 80×25 → 80×50 test without a reboot. The
tester confirmed a stable picture in both modes. In 80×25, only the
line-aligned phase advanced and weaving disengaged. On return to 80×50,
both phase counters advanced and the crops returned to 34/35 with no
manual adjustment. The height range briefly included 412 lines during
the change. Locked fields returned to 308/310.

At 4,580 output frames the profiled build reported 6,177 cycles per line
for the sampled frame, a peak of 7,341 out of 8,120, zero over-budget
lines and zero DMA misses. This test covers Matrix text modes. It does
not establish full-height 640 × 480 graphics compatibility.

## VDC Maniac 640 × 480 colour IFLI

The flower image locked at 15.752 kHz horizontal and roughly 59.2 fields/s.
Both phase counters advanced, with delays of 0 and 8,054 clocks and heights
of 262 and 264. Automatic weaving selected crop origins 11 and 12. The
262-line raw field contained picture data on rows 18 through 257 inclusive.
The default output had 14 black rows at the top and lost 14 at the bottom.

For this scene, the temporary USB command `vpos -7` moved the field origins
to 18 and 19. All 480 output rows contained picture data and the framebuffer
contained all 16 RGBI codes. All 466 overlapping rows matched the previous
capture pixel for pixel. No settings were saved. Use `vpos 0` to restore
the original position for this timing.

Core 1 reported 6,177 cycles per line for the sampled frame, with a
since-boot peak of 7,349 out of 8,120 and zero missed lines. This checks
the framebuffer and timing. Monitor flicker requires visual confirmation.

## VDC Maniac 640 × 576 colour IFLI input

The Mini detected interlace at 15.63 kHz and about 49.6 fields/s. The two
phases measured 0 and 8,182–8,184 clocks. Raw fields contained 311 and 313
rows, with 288 active rows each starting at zero-based rows 19 and 20.
The 640 × 480 display started at rows 35 and 36. It omitted 32 picture
rows above and 64 below. The tester saw no flicker on the monitor with
this cropped 480p output. The earlier 640 × 480 flower was also steady
and correctly framed at `vpos -7`.

For the 576-line image, `bp 172` recovered eight left columns that were
missing at `bp 180`. The 632 overlapping columns matched exactly in both
fields. A host reconstruction from rows 19–306 and 20–307 contained all
576 rows and all 16 RGBI codes. Rows 32–511 matched the Mini's displayed
framebuffer byte for byte. The DMA miss counter remained zero.

This verifies input capture only. A 640 × 576 packed framebuffer needs
184,320 bytes and fits the existing allocation.

A selectable `640x576@50` mode (`mode 1`, 25.6 MHz pixel clock, 820 × 625
total, 31.22 kHz / 49.95 Hz) was added alongside the default `640x480@60`
(`mode 0`). On the Mini, Core 1 ran 35,888 frames (~12 minutes) at 576 rows
with 6,176 average cycles/line, a peak of 7,324 out of 8,200, zero
over-budget lines and zero DMA misses (`crop=11/12`). The EIZO FlexScan
L885 briefly displayed the image and then reported a signal error at 49.9 Hz
because its DVI digital input only accepts 59–61 Hz (49–86 Hz is analog VGA
only). `640x480@60` remains the default mode (`mode 0`), while `640x576@50`
stays available as `mode 1` for 50 Hz-capable HDMI/DVI displays.

## Additional VDC Maniac scenes (480p output)

- **640 × 576 IFLI (second image)**: Locked at 15.63 kHz / 49.5 Hz with
  automatic weaving (`crop=35/36`). `bp 172` removed an 8-pixel black bar on
  the right, giving full `x=0..639` and `y=0..479` across all 16 RGBI codes.
- **480 × 252 FLI (non-interlaced)**: Locked at 15.75 kHz / 53.38 Hz with
  weaving disengaged (`active=0`). Raw captures were 292 lines (active rows
  25–276, 252 lines), with occasional VSYNC-to-VSYNC spikes (`281..313`
  lines). Because the progressive path re-centres each grab via
  `(src_h - 240) / 2`, those spikes caused visible vertical bouncing.
- **640 × 400 FLI (non-interlaced)**: Locked at 15.63 kHz / 50.07 Hz, 309
  lines, `weave active=0`, clean output.
- **720 × 700 mono (interlaced)**: Locked at 15.63 kHz / 41.72 Hz with
  automatic weaving (`phase=0/8182`, `height=371/372`, `crop=65/66`), no
  flicker.
- **800 × 600 mono (interlaced)**: Locked at 15.63 kHz / 48.00 Hz with
  automatic weaving (`phase=0/8182`, `height=322/323`, `crop=41/41`), clean
  output.
- **Plasma and remaining effects**: Confirmed clean.

## Busted Boulders (640 × 480 interlaced)

Busted Boulders (CLASS 2026 Alpha) locked at 15.75 kHz and 59.53–59.98 Hz
with automatic weaving (`phase=0/8054`, `height=259/262`, `crop=9/11`).
Visual inspection and framebuffer dumps confirmed sharp interlaced text,
walls, bricks, and paddle with correct field order and no split strokes.
Temporary `bp 168` and `vpos -8` centred the playfield with both walls, top
HUD, and bottom paddle inside 640 × 480; probing `bp 168` also confirmed
that the leftmost ~6–8 px cutoff on the left wall and first life paddle is
present in the C128 VDC's own RGBI output (columns `0..11` read as `0`
before the active edge).

Across 121,288 cumulative frames through all VDC Maniac scenes and Busted
Boulders, Core 1 reported 6,177 average cycles/line, a peak of 7,339 out of
8,120, zero over-budget lines, and zero DMA misses.
