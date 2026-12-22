/* Drawing primitives and palette handling on the screen object, rewritten from the recompiled
 * code. The back buffer is 320 bytes per row; coordinates are unsigned. */
#include <stdlib.h>

#include "guest.h"
#include "runtime.h"
#include "structs.h"

#define PIXELS(screen) U32((screen) + SCREEN_PIXELS)
#define PIXEL_AT(screen, x, y) ((screen) ? PIXELS(screen) + (x) + (y) * SCREEN_PITCH : 0)

/* Colour at (x, y), or 0xFF outside the screen. */
uint8_t screen_get_pixel(gptr screen, uint32_t x, uint32_t y) {
    if (x >= (uint32_t)(int32_t)I16(screen + SCREEN_WIDTH) || y >= (uint32_t)(int32_t)I16(screen + SCREEN_HEIGHT))
        return 0xFF;
    return U8(PIXELS(screen) + x + y * SCREEN_PITCH);
}

/* No clipping. */
void screen_put_pixel(gptr screen, uint32_t x, uint32_t y, uint32_t color) {
    ICOUNT(9);
    U8(PIXELS(screen) + x + y * SCREEN_PITCH) = (uint8_t)color;
}

/* Pass the pixels of [x0, x1) x [y0, y1) through colour translation table `table`. */
void screen_remap_rect(gptr screen, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t table) {
    gptr map = screen + SCREEN_REMAP + ((table & 0xFF) << 8);
    int32_t width = (int32_t)(x1 - x0);
    ICOUNT(28);
    for (uint32_t y = y0; y < y1; y++) {
        ICOUNT(13 + 11 * (width > 0 ? width : 0));
        for (int32_t i = 0; i < width; i++) {
            gptr p = PIXELS(screen) + y * SCREEN_PITCH + x0 + (uint32_t)i;
            U8(p) = U8(map + U8(p));
        }
    }
}

/* Fill [x0, x1) x [y0, y1). */
void screen_fill_rect(gptr screen, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color) {
    if (y0 >= y1) return;
    for (uint32_t row = y0 * SCREEN_PITCH; row < y1 * SCREEN_PITCH; row += SCREEN_PITCH)
        memset(mem + PIXELS(screen) + x0 + row, (uint8_t)color, x1 - x0);
}

/* A vertical (x0 == x1: y0..y1, end excluded) or horizontal (y0 == y1: x0..x1, end included)
   line. */
void screen_line(gptr screen, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color) {
    ICOUNT(18);
    if (x0 == x1) {
        if (y0 > y1) { uint32_t t = y0; y0 = y1; y1 = t; }
        for (uint32_t y = y0; y < y1; y++) {
            ICOUNT(9);
            screen_put_pixel(screen, x0, y, color & 0xFF);
        }
    }
    if (y0 == y1) {
        if (x0 > x1) { uint32_t t = x0; x0 = x1; x1 = t; }
        ICOUNT(55 + (x1 - x0) / 2);
        memset(mem + PIXELS(screen) + x0 + y0 * SCREEN_PITCH, (uint8_t)color, x1 - x0 + 1);
    }
}

void screen_rect(gptr screen, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color) {
    screen_line(screen, x0, y0, x1, y0, color);
    screen_line(screen, x0, y1, x1, y1, color);
    screen_line(screen, x0, y0, x0, y1, color);
    screen_line(screen, x1, y0, x1, y1, color);
}

/* Program `count` VGA palette entries from `first` with 6-bit RGB triples at `rgb`. With the
   vertical-sync option it first waits for the retrace (for at most two timer ticks). */
void set_palette_range(gptr screen, uint32_t first_arg, uint32_t count_arg, gptr rgb) {
    (void)screen;
    uint8_t first = (uint8_t)first_arg, count = (uint8_t)count_arg;
    if (U8(g_video_options) & 8) {
        U16(g_retrace_wait_start) = U16(g_timer_ticks);
        while (!(io_in8(0x3DA) & 8) && (int32_t)U16(g_timer_ticks) - (int32_t)U16(g_retrace_wait_start) <= 2) {}
    }
    if ((uint32_t)first + count > 256) count = (uint8_t)(count - (uint8_t)(count + first));
    io_out8(0x3C8, first);
    for (int32_t i = 0; i < count; i++) {
        io_out8(0x3C9, U8(rgb++));
        io_out8(0x3C9, U8(rgb++));
        io_out8(0x3C9, U8(rgb++));
    }
}

static int32_t clamp63(int32_t v) { return v < 0 ? 0 : v > 63 ? 63 : v; }

/* Show palette entries [first, first + count) at `level`/63 of their brightness. */
void palette_set_brightness(gptr screen, uint32_t level_arg, uint32_t first_arg, uint32_t count_arg) {
    uint8_t first = (uint8_t)first_arg, count = (uint8_t)count_arg;
    int8_t level = (int8_t)level_arg;
    gmemcpy(screen + SCREEN_PALETTE_SHOWN, screen + SCREEN_PALETTE, 0x300);
    if (level > 63) level = 63;
    if (level != 63)
        for (uint32_t i = first; i < (uint32_t)first + count; i++) {
            gptr src = screen + SCREEN_PALETTE + 3 * i, dst = screen + SCREEN_PALETTE_SHOWN + 3 * i;
            for (int c = 0; c < 3; c++) U8(dst + c) = (uint8_t)clamp63((int32_t)(U8(src + c) * level) / 63);
        }
    set_palette_range(screen, first, count, screen + SCREEN_PALETTE_SHOWN + 3 * first);
}

/* The whole palette at `level`/64 brightness (the level, clamped to 63, is kept in the screen
   object; the computation uses it unclamped, as the original does). */
void palette_set_level(gptr screen, uint32_t level_arg) {
    int8_t level = (int8_t)level_arg;
    ICOUNT(235);
    gmemcpy(screen + SCREEN_PALETTE_SHOWN, screen + SCREEN_PALETTE, 0x300);
    U8(screen + SCREEN_LEVEL) = (uint8_t)level;
    if (U8(screen + SCREEN_LEVEL) >= 63) U8(screen + SCREEN_LEVEL) = 63;
    if (level != 63) {
        ICOUNT(8192);
        for (int i = 0; i < 0x300; i++)
            U8(screen + SCREEN_PALETTE_SHOWN + i) = (uint8_t)clamp63((int32_t)(U8(screen + SCREEN_PALETTE + i) * level) >> 6);
    }
    palette_set_all(screen, screen + SCREEN_PALETTE_SHOWN);
}

/* Fade the palette to black in steps of 6. */
void palette_fade_out(gptr screen) {
    int32_t level = 0x40;
    do {
        palette_set_level(screen, (uint32_t)(int8_t)level);
        level -= 6;
    } while (level > 0);
    palette_set_level(screen, 0);
}

/* Copy [x0, x1) x [y0, y1) (corners in either order, clipped to the clip rectangle) from the
   back buffer to the second buffer. */
void screen_copy_rect(gptr screen, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    if (x0 > x1) { int32_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int32_t t = y0; y0 = y1; y1 = t; }
    int32_t cx0 = I16(screen + SCREEN_CLIP_X0), cy0 = I16(screen + SCREEN_CLIP_Y0);
    int32_t cx1 = I16(screen + SCREEN_CLIP_X1), cy1 = I16(screen + SCREEN_CLIP_Y1);
    if (x0 >= cx1 || y0 >= cy1 || x1 < cx0 || y1 < cy0) return;
    if (x0 < cx0) x0 = cx0;
    if (y0 < cy0) y0 = cy0;
    if (x1 >= cx1) x1 = cx1;
    if (y1 >= cy1) y1 = cy1;
    uint32_t offset = (uint32_t)y0 * SCREEN_PITCH + (uint32_t)x0;
    gptr src = PIXELS(screen) + offset, dst = U32(screen + SCREEN_PIXELS2) + offset;
    ICOUNT(60 + (y1 - y0) * (18 + (x1 - x0) / 4));
    for (int32_t row = 0; row < y1 - y0; row++, src += SCREEN_PITCH, dst += SCREEN_PITCH)
        gmemcpy(dst, src, (uint32_t)(x1 - x0));
}

/* Full-frame (320 x 200) copies between the screen and an object's saved frame (at +0x14). */
void frame_restore(gptr obj) {
    if (U32(obj + 0x14)) gmemcpy(U32(g_frame_buffer), U32(obj + 0x14), 64000);
}

void frame_save(gptr obj) {
    if (U32(obj + 0x14)) gmemcpy(U32(obj + 0x14), U32(g_frame_buffer), 64000);
}

/* Wait for the vertical retrace to begin (for at most two timer ticks). */
void wait_retrace(void) {
    U16(g_retrace_wait_start) = U16(g_timer_ticks);
    while (!(io_in8(0x3DA) & 8) && (int32_t)U16(g_timer_ticks) - (int32_t)U16(g_retrace_wait_start) <= 2) {}
}

/* Program all 256 palette entries after waiting for the retrace (at most two timer ticks). */
void palette_set_all(gptr screen, gptr rgb) {
    ICOUNT(4630);
    (void)screen;
    U16(g_retrace_wait_start) = U16(g_timer_ticks);
    while (!(io_in8(0x3DA) & 8) && (int32_t)U16(g_timer_ticks) - (int32_t)U16(g_retrace_wait_start) <= 2) {}
    io_out8(0x3C8, 0);
    for (uint32_t i = 0; i < 0x300; i++) io_out8(0x3C9, U8(rgb + i));
}

/* Fade the palette in from black in steps of 6. */
void palette_fade_in(gptr screen) {
    for (int32_t level = 0; level < 64; level += 6) palette_set_level(screen, (uint32_t)(int8_t)level);
    palette_set_level(screen, 0x40);
}

/* A raised box: the area darkened through remap table 0, light top and left edges, dark bottom
   and right edges (colours from the screen object). */
void draw_bevel_box(int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    int32_t x0 = (int16_t)x0_arg, y0 = (int16_t)y0_arg, x1 = (int16_t)x1_arg, y1 = (int16_t)y1_arg;
    gptr s = g_screen;
    screen_remap_rect(s, (uint32_t)x0, (uint32_t)y0, (uint32_t)(x1 + 1), (uint32_t)(y1 + 1), 0);
    screen_line(s, (uint32_t)x0, (uint32_t)y0, (uint32_t)x1, (uint32_t)y0, U8(s + SCREEN_COLOR_LIGHT));
    screen_line(s, (uint32_t)x0, (uint32_t)y0, (uint32_t)x0, (uint32_t)y1, U8(s + SCREEN_COLOR_LIGHT));
    screen_line(s, (uint32_t)x0, (uint32_t)y1, (uint32_t)x1, (uint32_t)y1, U8(s + SCREEN_COLOR_DARK));
    screen_line(s, (uint32_t)x1, (uint32_t)y0, (uint32_t)x1, (uint32_t)y1, U8(s + SCREEN_COLOR_DARK));
}

/* The palette entry in [first, last) closest to (r, g, b) (sum of absolute differences), or 0. */
uint32_t palette_find_nearest(gptr screen, uint32_t first, uint32_t last, int32_t r_arg, int32_t g_arg, int32_t b_arg) {
    int32_t r = (int16_t)r_arg, g = (int16_t)g_arg, b = (int16_t)b_arg;
    int16_t best_distance = 1000;
    uint32_t best = 0;
    for (uint32_t i = first; (int16_t)i < (int16_t)last; i++) {
        gptr p = screen + SCREEN_PALETTE + 3 * (uint32_t)(int16_t)i;
        int32_t d = abs(r - U8(p)) + abs(g - U8(p + 1)) + abs(b - U8(p + 2));
        if (d < best_distance) {
            best = i;
            best_distance = (int16_t)d;
        }
    }
    return best;
}

/* ---- dirty cells and frame presentation --------------------------------------------------
   The screen is tracked in cells of 32 x 1 pixels, 10 per row (g_dirty_cells, 200 x 10). A
   marked cell counts down the frames it still has to be copied to the display; 2 covers both
   display buffers. g_cell_src / g_cell_dst hold each cell's source and destination address. */

/* Mark the cells covering columns [x0, x1] and rows [y0, y1) (clamped to the screen).
   All arguments on the stack, in this order. */
void dirty_mark(int32_t y1, int32_t x1, int32_t y0, int32_t x0) {
    if (x0 < 0) x0 = 0;
    if (x1 < 0) x1 = 0;
    if (y0 < 0) y0 = 0;
    if (y1 < 0) y1 = 0;
    if (x0 >= 320) x0 = 319;
    if (x1 >= 320) x1 = 319;
    if (y0 > 200) y0 = 200;
    if (y1 > 200) y1 = 200;
    uint8_t first = (uint8_t)(x0 >> 5), end = (uint8_t)((x1 >> 5) + 1);
    ICOUNT(35);
    if (y1 > y0) ICOUNT((y1 - y0) * (8 + 9 * (end - first)));
    for (uint32_t row = (uint32_t)y0 * 10; row < (uint32_t)y1 * 10; row += 10)
        for (uint32_t c = first; c < end; c++) U8(g_dirty_cells + row + c) = 2;
}

/* The same with the corners in any order. */
void dirty_mark_rect(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    if (x0 > x1) { int32_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int32_t t = y0; y0 = y1; y1 = t; }
    dirty_mark(y1, x1, y0, x0);
}

/* Show the frame: palette changes, the timed message box if one is up, then every dirty cell. */
void frame_present(void) {
    call_guest(palette_present, g_screen, EDX, EBX, ECX);
    if (U32(g_message_duration)) {
        uint32_t ends = U32(g_message_duration) + U32(g_message_start);
        if (ends < (uint32_t)get_ticks() || (uint32_t)get_ticks() < U32(g_message_start)) U32(g_message_duration) = 0;
        call_guest(draw_message_box, g_message_box, EDX, EBX, ECX);
    }
    ICOUNT(17 + 6 * 2000);
    for (uint32_t i = 0; i < 2000; i++) {
        if (!U8(g_dirty_cells + i)) continue;
        ICOUNT(34);
        gmemcpy(U32(g_cell_dst + 4 * i), U32(g_cell_src + 4 * i), 32);
        U8(g_dirty_cells + i)--;
    }
}

/* Mark the whole screen and show it. */
void screen_present_all(void) {
    dirty_mark_rect(0, 0, 0x140, 0xC8);
    frame_present();
}

/* Grey level of each palette entry (average of R, G and B), kept at screen + SCREEN_LUMINANCE. */
void palette_build_luminance(gptr screen) {
    for (int16_t i = 0; i < 0x100; i++) {
        gptr p = screen + SCREEN_PALETTE + 3 * (uint32_t)i;
        U8(screen + SCREEN_LUMINANCE + (uint32_t)i) = (uint8_t)(((int32_t)U8(p) + U8(p + 1) + U8(p + 2)) / 3);
    }
}

/* Text with a two-pixel shadow (colour 0xA2) under it, in colour 0xA7. */
void draw_text_shadowed(gptr text, int32_t x_arg, int32_t y_arg, uint32_t unused1, uint32_t unused2) {
    (void)unused1, (void)unused2;
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg;
    gptr font = U32(g_font);
    font_draw_text(font, text, x, y + 1, 0xA2, 0xFF);
    font_draw_text(font, text, x + 1, y, 0xA2, 0xFF);
    font_draw_text(font, text, x, y, 0xA7, 0xFF);
}

/* Reset a menu-item block: no selection, items cleared. */
gptr menu_items_reset(gptr m) {
    U16(m) = 0xFFFF;
    memset(mem + m + 4, 0, 0xA0);
    return m;
}

/* Free the back buffer unless it is the second buffer itself. */
void screen_free_pixels(gptr screen) {
    gptr p = U32(screen + SCREEN_PIXELS);
    if (p && p != U32(screen + SCREEN_PIXELS2)) call_guest(w_free, p, 0, 0, 0);
    U32(screen + SCREEN_PIXELS) = 0;
}

/* Mark no screen cell as changed. */
void dirty_cells_clear(void) {
    memset(mem + g_dirty_cells, 0, 0x7D1);
}

/* Walks the palette without doing anything (the body was compiled out). */
gptr palette_noop(gptr screen) { return screen; }

/* Replace each byte by its entry in the colour table g_remap_table. */
void remap_bytes(gptr buf, uint32_t unused, uint32_t count) {
    (void)unused;
    gptr table = U32(g_remap_table);
    ICOUNT(14 + 8 * count);
    for (uint32_t i = 0; i < count; i++) U8(buf + i) = U8(table + U8(buf + i));
}

/* Colour tables at g_blend_table: a 256-entry map, followed by 256 x 256 blends. */
void colors_map(gptr buf, int32_t count) {
    for (int16_t i = 0; i < count; i++) U8(buf + i) = U8(g_blend_table + U8(buf + i));
}

/* dst[i] = blend of dst[i] with src[i] (the table row is one off, as in the original). */
void colors_blend(gptr dst, gptr src, int32_t count) {
    for (int16_t i = 0; i < count; i++)
        U8(dst + i) = U8(g_blend_table + ((uint32_t)U8(src + i) << 8) + U8(dst + i));
}

/* The same with src read backwards (a mirrored sprite). */
void colors_blend_reversed(gptr dst, gptr src, int32_t count) {
    for (int32_t i = 0; i < count; i++)
        U8(dst + i) = U8(g_blend_table + 0x100 + ((uint32_t)U8(src + count - 1 - i) << 8) + U8(dst + i));
}

/* Release a screen's keyboard handler and back buffer. */
gptr screen_release(gptr screen) {
    gptr kb = U32(screen + 0x0C);
    if (kb) call_guest(w_operator_delete, keyboard_uninstall(kb), 0, 0, 0);
    screen_free_pixels(screen);
    return screen;
}

/* Copy `count` bytes; below level 255 only those whose position in a dither pattern (the
   destination address stepping by 0x6B, low byte) is at most `level`. */
void copy_dithered(uint32_t level_arg, uint32_t count, gptr src, gptr dst) {
    uint8_t level = (uint8_t)level_arg;
    uint32_t pattern = dst;
    ICOUNT(12 + (level == 0xFF ? 8 : 15) * count);
    for (uint32_t k = 0; k < count; k++, pattern += 0x6B)
        if (level == 0xFF || (pattern & 0xFF) <= level) U8(dst + k) = U8(src + k);
}

/* remap_bytes, dithered by `level` like copy_dithered. Leaves the dither position (low word)
   and the count in g_dither_pos / g_dither_count. */
void remap_dithered(gptr buf, uint32_t count, uint32_t level_arg) {
    uint8_t level = (uint8_t)level_arg;
    gptr table = U32(g_remap_table);
    uint32_t k = 0, pattern = buf;
    if (level == 0xFF) {
        for (; k < count; k++) U8(buf + k) = U8(table + U8(buf + k));
    } else {
        for (; k < count; k++, pattern += 0x6B)
            if ((pattern & 0xFF) <= level) U8(buf + k) = U8(table + U8(buf + k));
        U16(g_dither_pos) = (uint16_t)pattern;
    }
    U32(g_dither_count) = k;
}

/* copy_dithered with src read backwards. */
void copy_dithered_reversed(uint32_t level_arg, uint32_t count, gptr src, gptr dst) {
    uint8_t level = (uint8_t)level_arg;
    uint32_t pattern = dst;
    for (uint32_t k = 0; k < count; k++, pattern += 0x6B)
        if (level == 0xFF || (pattern & 0xFF) <= level) U8(dst + k) = U8(src + count - 1 - k);
}

/* A shadow pixel: colours below 0x80 are a shade (high nibble) and strength (low nibble)
   mixed with the darkened colour underneath; others are copied. */
static uint8_t shade(uint8_t c, uint8_t under) {
    if (c & 0x80) return c;
    return (uint8_t)((U8(g_shade_table + under) >> 3) + (c & 0xF0) + ((c & 0x0F) >> 1));
}

/* Draw `count` shadow pixels from src over dst, dithered by `level`. */
void shade_dithered(uint32_t level_arg, uint32_t count, gptr src, gptr dst) {
    uint8_t level = (uint8_t)level_arg;
    uint32_t pattern = dst;
    for (uint32_t k = 0; k < count; k++, pattern += 0x6B)
        if ((pattern & 0xFF) <= level) U8(dst + k) = shade(U8(src + k), U8(dst + k));
}

/* The same with src read backwards. */
void shade_dithered_reversed(uint32_t level_arg, uint32_t count, gptr src, gptr dst) {
    uint8_t level = (uint8_t)level_arg;
    uint32_t pattern = dst;
    for (uint32_t k = 0; k < count; k++, pattern += 0x6B)
        if ((pattern & 0xFF) <= level) U8(dst + k) = shade(U8(src + count - 1 - k), U8(dst + k));
}

/* Allocate the 320x200 back buffer if needed and reset the screen's drawing state: full-screen
   clip, the font drawing into it, and the 2000 8-pixel cells of the dirty-rectangle tracker. */
void screen_init_buffers(gptr screen) {
    if (!U32(screen + SCREEN_PIXELS)) U32(screen + SCREEN_PIXELS) = mem_alloc(320 * 200);
    if (!U32(screen + SCREEN_PIXELS)) fatal_message(0xA7, 0x218, 0x80DDE /* "miscover.cpp" */);
    if (U32(g_font)) U32(U32(g_font) + 0x18) = U32(screen + SCREEN_PIXELS);
    U8(screen + 0x231F) = 0;
    U16(screen + 0x2320) = 0xFFFF;
    U16(screen + 0x2324) = 0xFFFF;
    U16(screen + 0x2322) = 320;
    U16(screen + 0x2326) = 200;
    U16(screen + SCREEN_WIDTH) = 320;
    U16(screen + SCREEN_HEIGHT) = 200;
    U16(screen + SCREEN_CLIP_X1) = 320;
    U16(screen + SCREEN_CLIP_Y1) = 200;
    U16(screen + SCREEN_CLIP_X0) = 0;
    U16(screen + SCREEN_CLIP_Y0) = 0;
    for (uint32_t k = 0; k < 4; k++) U32(screen + 0x2948 + 4 * k) = 0;
    U32(screen + 0x2930) = U32(screen + SCREEN_PIXELS);
    for (uint32_t i = 0; i < 2000; i++) {
        U8(g_dirty_cells + i) = 0;
        U32(g_cell_dst + 4 * i) = U32(screen + SCREEN_PIXELS2) + 32 * i;
        U32(g_cell_src + 4 * i) = U32(screen + SCREEN_PIXELS) + 32 * i;
    }
}

/* Hardware scroll: show video page `page` (0..3, 80 bytes apart) shifted by x pixels (-16..15),
   setting the CRTC start address now and the pixel panning at the next retrace. */
void screen_set_scroll(uint32_t unused, int32_t x_arg, int32_t page_arg) {
    (void)unused;
    int32_t page = (int16_t)page_arg, x = (int16_t)(x_arg + 16);
    if (page < 0) page = 0;
    if ((int16_t)page > 3) page = 3;
    if (x >= 32) x = 31;
    if (x < 0) x = 0;
    uint32_t start = ((uint32_t)x >> 2) + (uint32_t)(int16_t)page * 80;
    io_out16(0x3D4, (uint16_t)((start & 0xFF00) | 0x0C));
    io_out16(0x3D4, (uint16_t)((start << 8) | 0x0D));
    U16(g_retrace_wait_start) = U16(g_timer_ticks);
    while (!(io_in8(0x3DA) & 8) && (int32_t)U16(g_timer_ticks) - (int32_t)U16(g_retrace_wait_start) <= 2) {}
    io_out8(0x3C0, 0x33);
    io_out8(0x3C0, (uint8_t)((x & 3) << 1));
}

/* Blend the non-zero pixels of src onto dst through the table at g_blend_ptr
   (row = src pixel, column = dst pixel), dithered by `level` like copy_dithered. */
void blend_dithered(uint32_t level_arg, uint32_t count, gptr src, gptr dst) {
    uint8_t level = (uint8_t)level_arg;
    uint32_t pattern = dst;
    ICOUNT(15);
    for (uint32_t k = 0; k < count; k++, pattern += 0x6B) {
        ICOUNT(level == 0xFF ? 7 : 13);
        if (level != 0xFF && (pattern & 0xFF) > level) continue;
        if (U8(src + k)) ICOUNT(11), U8(dst + k) = U8(U32(g_blend_ptr) + U8(dst + k) + ((uint32_t)U8(src + k) << 8));
    }
}

/* Save a rectangle of the back buffer, both ends inclusive, for saved_rect_restore. */
gptr saved_rect_create(gptr r, int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    int32_t x0 = (int16_t)x0_arg, y0 = (int16_t)y0_arg, x1 = (int16_t)x1_arg, y1 = (int16_t)y1_arg;
    int32_t width = x1 - x0 + 1, height = y1 - y0 + 1;
    I16(r) = (int16_t)x0;
    I16(r + 2) = (int16_t)x1;
    I16(r + 4) = (int16_t)y0;
    I16(r + 6) = (int16_t)y1;
    U32(r + 8) = mem_alloc((uint32_t)(width * height));
    if (!U32(r + 8)) {
        I16(r) = -1;
        set_video_mode(g_screen, 3);
        fatal_message(0xA7, 0x24A, 0x80DEB /* "miscover.cpp" */);
    }
    for (int32_t dy = 0; dy < height; dy++)
        gmemcpy(U32(r + 8) + (uint32_t)(width * dy), U32(g_back_buffer) + (uint32_t)((y0 + dy) * 320 + x0), (uint32_t)width);
    return r;
}

/* Put back a saved rectangle (int16 x0, x1, y0, y1, then the saved pixels) into the back
   buffer and free the copy. Keyboard handling is paused meanwhile. */
gptr saved_rect_restore(gptr r) {
    uint8_t keys = U8(U32(g_controls) + 0x415);
    U8(U32(g_controls) + 0x415) = 0;
    if (I16(r) != -1) {
        int32_t width = I16(r + 2) - I16(r) + 1;
        for (int16_t dy = 0; dy <= I16(r + 6) - I16(r + 4); dy++)
            gmemcpy(U32(g_back_buffer) + (uint32_t)I16(r) + (uint32_t)(dy + I16(r + 4)) * 320,
                    U32(r + 8) + (uint32_t)(width * dy), (uint32_t)width);
        if (U32(r + 8)) call_guest(w_free, U32(r + 8), 0, 0, 0);
        U32(r + 8) = 0;
    }
    U8(U32(g_controls) + 0x415) = keys;
    return r;
}

/* Copy the area a sprite was drawn to (at x, y; origin, size at +4..+0xA) to the screen,
   allowing for mirroring (g_draw_flags bit 0), flipping (bit 2) and the y scale (percent). */
void sprite_present(gptr s, int32_t x, int32_t y) {
    int32_t dx = 1, dy = 1, left;
    if (U8(g_draw_flags) & 1) {
        left = x + 1 - I16(s + 4);
        dx = -1;
    } else
        left = x + I16(s + 4);
    int32_t oy = I16(s + 6) * (int32_t)U8(g_draw_scale) / 100;
    if (U8(g_draw_flags) & 4) {
        y -= oy;
        dy = -1;
    } else
        y += oy;
    int32_t y1 = (I16(s + 0x0A) + 1) * dy + y + dy;
    int32_t x1 = I16(s + 8) * dx + left + dx;
    screen_copy_rect(g_screen, left - dx, y - dy, x1, y1);
}

/* Set up a screen object: black robot palette, default sizes and flags, no buttons, keys
   released, display start and panning reset. */
gptr screen_construct(gptr s) {
    memset(mem + g_robot_palette, 0, 0x300);
    palette_set_all(s, s + 0x1A1F);
    U32(s + SCREEN_PIXELS2) = 0xA0290;
    U32(s + 0x2970) = 0x3F800000;               /* 1.0f */
    U8(s + 0x51E) = 0;
    U16(s + 0x2936) = 0;
    U16(s + 0x2934) = 0;
    U32(g_buttons) = 0;
    U8(s + 0x16) = (U8(s + 0x16) & 0xF8) | 4;
    U32(g_min_free_memory) = 50000000;
    U16(s + 0x51C) = 0;
    U8(s + 0x2974) &= 0xFE;
    for (uint32_t i = 0; i < 256; i++) U32(s + 0x11C + 4 * i) = 0;
    U32(s + 0x0C) = 0;
    memset(mem + g_key_down, 0, 0xFF);
    U16(s + 0x18) = 0;
    U32(s + 0x2964) = 0;
    U8(s + 0x296A) = 0xFF;
    U8(s + 0x2968) = 100;
    U8(s + 0x2969) = 100;
    U16(s + SCREEN_WIDTH) = 320;
    U16(s + SCREEN_HEIGHT) = 200;
    U16(s + 0x293A) = 0xFFFF;
    io_out16(0x3D4, 0x000C);
    io_out16(0x3D4, 0x000D);
    wait_retrace();
    io_out8(0x3C0, 0x33);
    io_out8(0x3C0, 0);
    U32(s + SCREEN_PIXELS) = 0;
    U32(s + 0x2930) = 0;
    return s;
}

/* Grid lines in colour `color`, `spacing` apart (offset by half of it), inside the box
   x0 < x < x1, y0 < y < y1 of the back buffer. The vertical lines' start offset wraps at 64K,
   as in the original. */
void screen_draw_grid(gptr s, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t spacing, uint32_t color) {
    uint32_t half = spacing >> 1, rows = y1 - y0 - 1;
    ICOUNT(40);
    for (uint32_t x = x0 + 1 + half; x < x1; x += spacing) {
        gptr p = U32(s + SCREEN_PIXELS) + (uint16_t)((y0 + 1) * 320 + x);
        ICOUNT(13 + 6 * rows);
        for (uint32_t k = 0; k < rows; k++, p += 320) U8(p) = (uint8_t)color;
    }
    for (uint32_t y = y0 + 1 + half; y < y1; y += spacing) {
        ICOUNT(36 + (x1 - x0) / 2);
        memset(mem + U32(s + SCREEN_PIXELS) + y * 320 + x0 + 1, (uint8_t)color, x1 - (x0 + 1));
    }
}

/* Compute palette entries [first, first + count) at `level`/63 brightness (above 63: 63) into
   the shown palette, without programming the VGA. */
void palette_compute_brightness(gptr screen, uint32_t level_arg, uint32_t first_arg, uint32_t count_arg) {
    int8_t level = (int8_t)level_arg;
    uint8_t first = (uint8_t)first_arg, count = (uint8_t)count_arg;
    gmemcpy(screen + SCREEN_PALETTE_SHOWN, screen + SCREEN_PALETTE, 0x300);
    if (level > 63) level = 63;
    if (level == 63) return;
    for (int16_t i = first; i < first + count; i++)
        for (uint32_t c = 0; c < 3; c++) {
            int16_t v = (int16_t)(U8(screen + SCREEN_PALETTE + (uint32_t)i * 3 + c) * level / 63);
            U8(screen + SCREEN_PALETTE_SHOWN + (uint32_t)i * 3 + c) = (uint8_t)(v < 0 ? 0 : v > 63 ? 63 : v);
        }
}

/* Replace colour 0xD0 by `color` in the frame buffer rectangle x0..x1-1, y0..y1-1 (offsets wrap
   at 64 KB). For colours 0xF6 and 0xF7 while flash flag 0 or 1 is set, and 0xF8 while either is,
   wait for the vertical retrace first. */
void frame_replace_color(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t color) {
    int32_t c = (int16_t)color;
    uint16_t width = (uint16_t)(x1 - x0);
    uint8_t f0 = U8(g_flash_wait), f1 = U8(g_flash_wait + 1);
    if ((f0 && c == 0xF6) || (f1 && c == 0xF7) || ((f0 || f1) && c == 0xF8))
        while (!(io_in8(0x3DA) & 8)) IRQ_POLL();
    uint32_t offset = (uint32_t)y0 * 320;
    ICOUNT(28);
    for (int32_t y = y0; (int32_t)(uint16_t)y < (int16_t)y1; y++, offset += 320) {
        ICOUNT(15 + 12 * width);
        for (uint16_t k = 0; k < width; k++) {
            gptr p = U32(g_frame_buffer) + (uint16_t)((uint32_t)x0 + offset + k);
            if (U8(p) == 0xD0) U8(p) = (uint8_t)color, ICOUNT(3);
        }
    }
}

/* BIOS: set the video mode. */
void set_video_mode(gptr screen, uint32_t mode) {
    (void)screen;
    gptr regs = stack_alloc(0x1C);
    U32(regs) = mode;
    call_guest(w_int386, 0x10, regs, regs, 0);
    stack_free(0x1C);
}
