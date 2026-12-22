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
            gmemset(pixels + (uint32_t)x + row, background, (uint32_t)len * 6);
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
            ICOUNT(42 + len), gmemset(U32(font + FONT_PIXELS) + (uint32_t)x + (uint32_t)(y + r) * 320, background, (uint32_t)len * 8);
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
        ICOUNT(10);
        if (U8(text + I16(at)) != '{') {
            width += char_width;
            continue;
        }
        ICOUNT(15);
        I16(at)++;
        if (str_begins_with(text + I16(at), 0x809B6 /* "SIZE" */) & 0xFFFF) {
            I16(at) += 5;
            char_width = (int16_t)tag_number(text + I16(at), at);
        }
        while (U8(text + I16(at)) != '}' && I16(at) < len) I16(at)++, ICOUNT(8);
    }
    stack_free(4);
    return width;
}

/* ---- text over several lines --------------------------------------------------------------
   text_line_break splits the text at `width` characters. In fonts with flag 0x80 of +0x16 set
   the lines are centred on x. */
enum { FONT_FLAGS = 0x16, LINE_MAX = 90 };

static bool font_centred(gptr font) { return U8(font + FONT_FLAGS) & 0x80; }

/* Fill s with spaces up to `width` characters and end it there. */
static void line_pad(gptr s, int32_t width) {
    for (int32_t n = (int32_t)strlen(gstr(s)); n < width; n++) U8(s + (uint32_t)n) = ' ';
    U8(s + (uint32_t)width) = 0;
}

/* Draw text in the small font on at most `lines` lines, 6 rows apart (`line_height` if centred).
   When the text ends early, one more line of blanks follows it. */
void text_draw_wrapped(gptr font, int32_t x_arg, int32_t y_arg, gptr text, uint32_t color, uint32_t background,
                       uint32_t width_arg, uint32_t lines_arg, uint32_t line_height, uint32_t unused) {
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg, width = (uint8_t)width_arg, lines = (uint8_t)lines_arg;
    (void)unused;
    gptr buf = stack_alloc(260), next = stack_alloc(4);
    ICOUNT(15);
    for (int32_t line = 0; line < lines; line++, text = U32(next)) {
        int32_t len = (int16_t)text_line_break(font, text, next, (uint32_t)width);
        ICOUNT(130 + 3 * width);
        memset(mem + buf, 0, 260);
        if (len == -1) {
            line_pad(buf, width);
            font_draw_text(font, buf, x, y + line * 6, (uint8_t)color, (uint8_t)background);
            break;
        }
        uint32_t size = (uint32_t)strlen(gstr(text)) + 1;
        gmemcpy(buf, text, size > LINE_MAX ? LINE_MAX : size);
        if ((int32_t)strlen(gstr(buf)) > len) {
            if (line == lines - 1) {            /* the rest doesn't fit: cut it at the width */
                len = width - 2;
                U8(buf + (uint32_t)width - 1) = 0;
            } else {
                U8(buf + (uint32_t)len) = 0;
            }
        }
        line_pad(buf, width);
        if (font_centred(font)) {
            line_pad(buf, len);
            str_remove_newlines(buf, len);
            font_draw_text(font, buf, x - 3 * (int32_t)strlen(gstr(buf)), y + line * (uint8_t)line_height,
                           (uint8_t)color, (uint8_t)background);
        } else {
            font_draw_text(font, buf, x, y + line * 6, (uint8_t)color, (uint8_t)background);
        }
    }
    stack_free(4);
    stack_free(260);
}

/* The height text_draw_wrapped's lines take with the same arguments. */
int32_t text_wrapped_height(gptr font, int32_t x, int32_t y, gptr text, uint32_t color, uint32_t background,
                            uint32_t width, uint32_t lines, uint32_t line_height, uint32_t unused) {
    (void)x, (void)y, (void)color, (void)background, (void)unused;
    gptr next = stack_alloc(4);
    int32_t height = 0;
    ICOUNT(16);
    for (int32_t line = 0; line < (uint8_t)lines; line++, text = U32(next)) {
        ICOUNT(130 + 3 * (uint8_t)width + (int32_t)strlen(gstr(text)));
        bool last = (int16_t)text_line_break(font, text, next, (uint8_t)width) == -1;
        if (!last || U8(text)) height += (uint8_t)line_height;
        if (last) break;
    }
    stack_free(4);
    return height;
}

/* text_draw_wrapped in the 8x8 font, without a background. `lines` is also the distance between
   the lines, so callers pass 8. A last line that doesn't fit is cut in the text itself too. */
void text_draw_wrapped8(gptr font, int32_t x_arg, int32_t y_arg, gptr text, uint32_t color, uint32_t unused,
                        uint32_t width_arg, uint32_t lines_arg, uint32_t unused2) {
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg, width = (uint8_t)width_arg, lines = (uint8_t)lines_arg;
    (void)unused, (void)unused2;
    gptr buf = stack_alloc(260), next = stack_alloc(4);
    ICOUNT(16);
    for (int32_t line = 0; line < lines; line++, text = U32(next)) {
        int32_t len = (int16_t)text_line_break(font, text, next, (uint32_t)width);
        bool last = len == -1;
        ICOUNT(110 + 3 * width + (int32_t)strlen(gstr(text)));
        memset(mem + buf, 0, 260);
        if (!last) {
            uint32_t size = (uint32_t)strlen(gstr(text)) + 1;
            gmemcpy(buf, text, size > LINE_MAX ? LINE_MAX : size);
            str_remove_newlines(buf, LINE_MAX - 1);
            if ((int32_t)strlen(gstr(buf)) > len) {
                if (line == lines - 1) U8(text + (uint32_t)width - 1) = U8(buf + (uint32_t)width - 1) = 0;
                else U8(buf + (uint32_t)len) = 0;
            }
        }
        str_pad(font, buf, width);
        if (!last) str_trim_right(buf);
        int32_t left = font_centred(font) ? x - 4 * (int32_t)strlen(gstr(buf)) : x;
        font_draw_text8(font, buf, left, y + line * lines, (uint8_t)color, 0xFF);
        if (last) break;
    }
    stack_free(4);
    stack_free(260);
}
