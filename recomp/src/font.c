/* The fonts, rewritten from the recompiled code.
 *
 * A font object holds the target surface (FONT_PIXELS, 320 bytes per row) and the glyphs from
 * character 0x20 on. The small 6x6 font has 6 bytes per character, one per row, bit 0x20 the
 * leftmost of 6 columns, and is drawn in upper case. The 8x8 font has 8 bytes per character,
 * bit 0x80 the leftmost column. */
#include "guest.h"

enum { FONT_PIXELS = 0x18, FONT_GLYPHS = 0x704, GLYPH_SIZE = 6, MAX_TEXT = 51, FONT8_GLYPHS = 0x24, MAX_TEXT8 = 40 };

static uint8_t glyph_row(gptr font, uint8_t c, int32_t row) {
    return U8(font + FONT_GLYPHS + (uint32_t)(c - 0x20) * GLYPH_SIZE + (uint32_t)row);
}

/* Draw `text` with its top-left at (x, y - 1) in `color`; `background` (0xFF = none) fills the
   text's box first. The box drawn is left in g_text_box. */
void font_draw_text(gptr font, gptr text, int32_t x, int32_t y, uint32_t color_arg, uint32_t background_arg) {
    uint8_t color = (uint8_t)color_arg, background = (uint8_t)background_arg;
    int32_t top = y - 1;
    int32_t len = (int32_t)strlen(gstr(text));
    if (len >= MAX_TEXT) len = MAX_TEXT;
    gptr buf = stack_alloc(MAX_TEXT + 1);            /* upper-cased copy */
    gmemcpy(buf, text, (uint32_t)len);
    U8(buf + len) = 0;
    str_upper(buf);
    gptr pixels = U32(font + FONT_PIXELS);
    ICOUNT(58 + 2 * len);

    if (background != 0xFF) {
        ICOUNT(11 + 6 * (30 + len * 2));
        for (uint32_t row = (uint32_t)top * 320; row != (uint32_t)top * 320 + 6 * 320; row += 320)
            memset(mem + pixels + (uint32_t)x + row, background, (uint32_t)len * 6);
    }

    if (x > 0 && top > 0 && x + len * 6 < 320 && top + 6 < 200) {
        ICOUNT(31 + 20 * GLYPH_SIZE);
        for (int32_t r = 0; r < GLYPH_SIZE; r++) {                 /* entirely on screen */
            gptr p = pixels + (((uint32_t)(top + r) * 320 + (uint32_t)x) & 0xFFFF);
            for (int32_t i = 0; i < len; i++, p += 6) {
                uint8_t bits = glyph_row(font, U8(buf + i), r);
                ICOUNT(32 + 2 * __builtin_popcount(bits & 0x3F));
                for (int k = 0; k < 6; k++)
                    if (bits & (0x20 >> k)) U8(p + k) = color;
            }
        }
    } else {
        ICOUNT(32 + 32 * GLYPH_SIZE);
        for (int32_t r = 0; r < GLYPH_SIZE; r++) {                 /* clip rows and columns */
            int32_t row = top + r;
            if (row < 0 || row >= 200 || !len) continue;
            gptr p = pixels + (((uint32_t)row * 320 + (uint32_t)x) & 0xFFFF);
            for (int32_t i = 0; i < len; i++, p += 6) {
                uint8_t bits = glyph_row(font, U8(buf + i), r);
                ICOUNT(44 + 6 * __builtin_popcount(bits & 0x3F));
                for (int k = 0; k < 6; k++)
                    if ((bits & (0x20 >> k)) && (uint32_t)(x + 6 * i + k) < 320) U8(p + k) = color;
            }
        }
    }
    stack_free(MAX_TEXT + 1);
    U32(g_text_box) = (uint32_t)x;
    U32(g_text_box + 8) = (uint32_t)top;
    U32(g_text_box + 4) = (uint32_t)(x + len * 6);
    U32(g_text_box + 12) = (uint32_t)(top + 6);
}

/* Draw `text` (up to 40 characters) in the 8x8 font with its top-left at (x, y) in the frame
   buffer, in `color`. `background` (0xFF = none) first fills the text's box in the font's own
   surface. Rows are clipped to 0..319 (not 199) and columns not at all, as in the original.
   Unless the text lies entirely left of the screen, g_text_box gets the position after it. */
void font_draw_text8(gptr font, gptr text, int32_t x, int32_t y, uint32_t color_arg, uint32_t background_arg) {
    uint8_t color = (uint8_t)color_arg, background = (uint8_t)background_arg;
    int32_t len = (int32_t)strlen(gstr(text));
    if (len >= MAX_TEXT8) len = MAX_TEXT8;
    ICOUNT(26 + len);
    if (x >= 320) return;
    ICOUNT(50 + len);
    if (background != 0xFF)
        for (int32_t r = 0; r < 8; r++)
            ICOUNT(42 + len), memset(mem + U32(font + FONT_PIXELS) + (uint32_t)x + (uint32_t)(y + r) * 320, background, (uint32_t)len * 8);
    for (int32_t r = 0; r < 8; r++) {
        ICOUNT(20);
        if (y + r < 0 || y + r >= 320) continue;
        gptr p = U32(g_frame_buffer) + (uint32_t)(y + r) * 320 + (uint32_t)x;
        ICOUNT(7);
        for (int32_t i = 0; i < len; i++, p += 8) {
            uint8_t bits = U8(font + FONT8_GLYPHS + (uint32_t)(U8(text + i) - 0x20) * 8 + (uint32_t)r);
            ICOUNT(49 + 2 * __builtin_popcount(bits));
            U8(g_glyph_bits) = bits;
            for (int k = 0; k < 8; k++)
                if (bits & (1 << k)) U8(p + 7 - k) = color;
        }
    }
    int32_t width = len * 8;
    if (x + width >= 320) width = 320 - x - 1;
    if (x < 0) width += x;
    if (-width > x) return;
    U32(g_text_box) = (uint32_t)x + (uint32_t)strlen(gstr(text)) * 8;
    U32(g_text_box + 8) = (uint32_t)(y + 8);
}

/* Width in pixels of `text` (its first `len` characters, or all when 0). "{SIZE n}" changes the
   character width from there on; other {tags} take no space. */
int32_t text_width(gptr text, int32_t len_arg) {
    int32_t len = (int16_t)len_arg ? (int16_t)len_arg : (int32_t)strlen(gstr(text));
    int32_t char_width = U8(0x87259), width = 0;
    gptr at = stack_alloc(4);                           /* int16 position, for tag_number */
    I16(at) = 0;
    ICOUNT(31);
    for (; I16(at) < len; I16(at)++) {
        ICOUNT(8);
        if (U8(text + I16(at)) != '{') {
            width += char_width;
            continue;
        }
        I16(at)++;
        if (str_begins_with(text + I16(at), 0x809B6 /* "SIZE" */) & 0xFFFF) {
            I16(at) += 5;
            char_width = (int16_t)tag_number(text + I16(at), at);
        }
        while (U8(text + I16(at)) != '}' && I16(at) < len) I16(at)++;
    }
    stack_free(4);
    return width;
}
