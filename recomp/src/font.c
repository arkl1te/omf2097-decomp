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
    int32_t char_width = U8(g_text_size), width = 0;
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

/* ---- text with a style --------------------------------------------------------------------
   Help texts change their own style with tags in braces. The style: */
enum { STYLE_LARGE = 8, STYLE_SMALL = 6 };      /* g_text_size: the font used */

/* Draw text at (x, y) in the current style: font, colour and, with shadows on, a copy to the right
   and one below in half the colour's brightness. */
void text_draw_styled(gptr font, gptr text, int32_t x_arg, int32_t y_arg) {
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg;
    void (*draw)(gptr, gptr, int32_t, int32_t, uint32_t, uint32_t) =
        U8(g_text_size) == STYLE_LARGE ? font_draw_text8 : U8(g_text_size) == STYLE_SMALL ? font_draw_text : NULL;
    ICOUNT(31);
    if (U8(g_text_shadow)) {
        ICOUNT(64);
        gptr rgb = g_robot_palette + U8(g_text_color) * 3u;
        uint32_t shade = palette_find_nearest(g_screen, 1, 0xFF, U8(rgb) / 2, U8(rgb + 1) / 2, U8(rgb + 2) / 2) & 0xFF;
        if (!draw) return;
        draw(font, text, x + 1, y, shade, 0xFF);
        draw(font, text, x, y + 1, shade, 0xFF);
    }
    if (draw) draw(font, text, x, y, U8(g_text_color), 0xFF);
}

/* Set the style from the tag at `s` ("{COLOR:RED}", "{SIZE 6}"...) and return the tag's length.
   The number is looked for after the last space before the closing brace, even if that space lies
   before the tag, as in the original. */
int16_t text_apply_tag(gptr s) {
    static const struct { gptr name; uint8_t r, g, b; } colors[] = {
        { 0x80920 /* "COLOR:BLUE" */, 0, 0, 0x40 },         { 0x8092B /* "COLOR:GREEN" */, 0, 0x40, 0 },
        { 0x80937 /* "COLOR:RED" */, 0x40, 0, 0 },          { 0x80941 /* "COLOR:PURPLE" */, 0x40, 0, 0x40 },
        { 0x8094E /* "COLOR:ORANGE" */, 0x40, 0x20, 0 },    { 0x8095B /* "COLOR:YELLOW" */, 0x40, 0x40, 0 },
        { 0x80968 /* "COLOR:WHITE" */, 0x40, 0x40, 0x40 },  { 0x80974 /* "COLOR:GREY" */, 0x28, 0x28, 0x28 },
    };
    ICOUNT(130);
    gptr tag = s + 1, at = stack_alloc(4);               /* int16 position, for tag_number */
    int16_t end = 0;
    while (U8(s + end) != '}') end++, ICOUNT(6);
    I16(at) = end;
    while (U8(s + I16(at)) != ' ') I16(at)--, ICOUNT(6);
    I16(at)++;
    int16_t value = (int16_t)tag_number(s + I16(at), at);
    stack_free(4);

#define TAG(name) (str_begins_with(tag, name) & 0xFFFF)
    if (TAG(0x808F0 /* "SIZE" */)) U8(g_text_size) = U8(g_text_spacing) = (uint8_t)value;
    if (TAG(0x808F5 /* "COLOR" */)) U8(g_text_color) = (uint8_t)value;
    if (TAG(0x808FB /* "SHADOWS ON" */)) U8(g_text_shadow) = 1;
    if (TAG(0x80906 /* "SHADOWS OFF" */)) U8(g_text_shadow) = 0;
    if (TAG(0x80912 /* "COLOR:DEFAULT" */)) U8(g_text_color) = U8(g_text_default_color);
    for (uint32_t i = 0; i < sizeof colors / sizeof *colors; i++)
        if (TAG(colors[i].name))
            U8(g_text_color) = (uint8_t)palette_find_nearest(g_screen, 1, 0xFF, colors[i].r, colors[i].g, colors[i].b);
    if (TAG(0x8097F /* "CENTER OFF" */)) U8(U32(g_font) + FONT_FLAGS) &= 0x7F;
    else if (TAG(0x8098A /* "CENTER ON" */)) U8(U32(g_font) + FONT_FLAGS) |= 0x80;
    else if (TAG(0x80994 /* "CENTER" */)) U16(g_text_center) = (uint16_t)value;
    if (TAG(0x8099B /* "VMOVE" */)) U16(g_text_offset_y) += (uint16_t)value;
    if (TAG(0x809A1 /* "SPACING" */)) U8(g_text_spacing) = (uint8_t)value;
    if (TAG(0x809A9 /* "MARGIN" */)) {
        U16(g_text_margin) = (uint16_t)value;
        U16(g_text_width) = (uint16_t)(U16(g_text_page_width) - 2 * value);
    }
    if (TAG(0x809B0 /* "WIDTH" */)) U16(g_text_width) = (uint16_t)value;
#undef TAG
    return (int16_t)(end + 1);
}

/* Draw a line of text with tags. The pieces between tags follow each other only in centred
   text; otherwise each starts at the left margin again. */
void text_draw_tagged(gptr font, gptr text, int32_t x, int32_t y, uint32_t unused1, uint32_t unused2) {
    (void)unused1, (void)unused2;
    ICOUNT(44);
    int32_t len = (int32_t)strlen(gstr(text)), advance = 0, i = 0;
    uint32_t n = 0;
    if (font_centred(font)) x = I16(g_text_center) - (int16_t)text_width(text, 0) / 2;
    else x += I16(g_text_margin);
    for (;;) {
        ICOUNT(17);
        int32_t at_x = x + advance, at_y = y + U16(g_text_offset_y);
        bool end = i >= len;
        if (!end && U8(text + (uint32_t)i) != '{') {
            U8(g_text_piece + n++) = U8(text + (uint32_t)i++);
            continue;
        }
        if (n) {
            ICOUNT(10);
            U8(g_text_piece + n) = 0;
            text_draw_styled(font, g_text_piece, at_x, at_y);
            if (end) return;
            if (font_centred(font)) advance += U8(g_text_size) * (int32_t)strlen(gstr(g_text_piece));
            n = 0;
        }
        if (end) return;
        ICOUNT(9);
        i += text_apply_tag(text + (uint32_t)i);
        if (font_centred(font)) ICOUNT(13), x = I16(g_text_center) - (int16_t)text_width(text, 0) / 2;
    }
}

/* Find where to break the text's first line so that it is at most `width_arg` pixels wide: before
   or after a space or a tag, or at a newline. Returns the line's length and sets *next to the
   rest; -1 at the end of the text. A line of one letter before a newline counts as unbreakable
   and gets `width` - 1 characters, as in the original. */
int16_t text_line_break_pixels(gptr text, gptr next, int32_t width_arg) {
    int32_t width = (int16_t)width_arg, i = 0, length = 0;
    ICOUNT(35);
    for (bool done = false; !done; i++) {
        uint8_t previous = U8(text + (uint32_t)i - 1), c = U8(text + (uint32_t)i);
        ICOUNT(23);
        if ((previous == ' ' && c != ' ') || previous == '}' || U8(text + (uint32_t)i + 1) == '{') {
            if (length && (int16_t)text_width(text, (int16_t)i) > width) done = true;
            if (!done) length = i;
        }
        if (c && c != '\n') continue;
        if ((int16_t)text_width(text, (int16_t)i) > width) done = true;
        else if (!c) length = i ? i : -1, done = true;
        else length = i == 1 ? 0 : i, done = true;
    }
    U32(next) = text + (uint32_t)length;
    if (U8(U32(next)) == '\n') U32(next) = text + (uint32_t)length + 1;
    if (U8(text) == '\n') return 0;
    if (length) return (int16_t)length;
    U32(next) = text + (uint32_t)(width - 1);
    return (int16_t)(width - 1);
}

/* Draw message `id` as a page of help: up to `lines` lines of text with tags from (x, y) on, in
   `color`, `page_width` pixels wide. Message 0 draws the text in ESI, as in the original. */
void text_draw_page(gptr font, int32_t id, int32_t x, int32_t y, uint32_t color, uint32_t piece_color,
                    uint32_t page_width, uint32_t lines) {
    ICOUNT(45);
    int16_t line_y = 0;
    U16(g_text_page_width) = (uint16_t)page_width;
    U16(g_text_center) = 0xA1;
    U16(g_text_margin) = 12;
    U8(g_text_color) = U8(g_text_default_color) = (uint8_t)color;
    U16(g_text_width) = (uint16_t)(page_width - 24);
    U8(font + FONT_FLAGS) |= 0x80;
    U8(g_text_size) = U8(g_text_spacing) = STYLE_LARGE;
    U16(g_text_offset_y) = 0;
    gptr text = (uint16_t)id ? lang_string((int16_t)id) : ESI, next = stack_alloc(4);
    for (int16_t line = 0; line < (int16_t)lines; line++, text = U32(next)) {
        int16_t length = text_line_break_pixels(text, next, I16(g_text_width));
        ICOUNT(16);
        if (length == -1) {
            ICOUNT(32);
            gstrcpy(g_message_buffer, 0x809C0);          /* "" */
            text_draw_tagged(font, g_message_buffer, (int16_t)x, line_y + (int16_t)y, piece_color, piece_color);
            line = 2000;                                 /* the last one */
            continue;
        }
        ICOUNT(76);
        int32_t copy = (int16_t)strlen(gstr(text));
        gmemcpy(g_message_buffer, text, (uint32_t)(copy <= 0x4B0 ? copy : 0x4B0));
        U8(g_message_buffer + (uint32_t)(int32_t)length) = 0;
        str_remove_newlines(g_message_buffer, length);
        if ((int16_t)str_visible_length(g_message_buffer) > length) U8(g_message_buffer + (uint32_t)(int32_t)length) = 0;
        str_pad(font, g_message_buffer, length);
        str_trim_right(g_message_buffer);
        text_draw_tagged(font, g_message_buffer, (int16_t)x, line_y + (int16_t)y, piece_color, piece_color);
        line_y += U8(g_text_spacing);
    }
    stack_free(4);
}

/* Draw at most `lines` lines of `text` at (x, y), wrapped to `page_width` pixels, in large letters. */
void text_draw_lines(gptr font, gptr text, int32_t x, int32_t y, uint32_t color, uint32_t piece_color,
                     uint32_t page_width, uint32_t lines) {
    ICOUNT(60);
    int32_t line_y = 0;
    U16(g_text_page_width) = (uint16_t)page_width;
    U8(g_text_size) = U8(g_text_spacing) = STYLE_LARGE;
    U16(g_text_offset_y) = 0;
    U16(g_text_width) = (uint16_t)(page_width - 24);
    U8(g_text_shadow) = 0;
    U8(g_text_default_color) = U8(g_text_color) = (uint8_t)color;
    U16(g_text_margin) = 12;
    U16(g_text_center) = 0xA1;
    U8(font + FONT_FLAGS) |= 0x80;
    gptr next = stack_alloc(4), s = g_message_buffer;
    for (int32_t line = 0; line < (int16_t)lines; line++, text = U32(next)) {
        ICOUNT(18);
        int32_t length = (int16_t)text_line_break_pixels(text, next, I16(g_text_width));
        if (length == -1) {                              /* the end */
            ICOUNT(35);
            gstrcpy(s, 0x809BB /* "" */);
            text_draw_tagged(font, s, (int16_t)x, (int16_t)y + line_y, (uint8_t)piece_color, (uint8_t)piece_color);
            break;
        }
        ICOUNT(75 + 5 * length);
        gmemcpy(s, text, (uint32_t)length + 1);
        str_remove_newlines(s, length);
        uint32_t copied = (uint32_t)strlen(gstr(s));
        for (; (int32_t)copied < length; copied++) U8(s + copied) = ' ';
        U8(s + (uint32_t)length) = 0;
        str_trim_right(s);
        text_draw_tagged(font, s, (int16_t)x, (int16_t)y + line_y, (uint8_t)piece_color, (uint8_t)piece_color);
        line_y += U8(g_text_spacing);
    }
    stack_free(4);
}

/* ---- text drawn with the shading tables ---------------------------------------------------- */

/* Working variables of text_draw_shaded, kept as the original leaves them. */
#define SHADE_TABLES 0x8C67Bu
enum { SHADED_BITS = 0x836FE, SHADED_ROW_PIXELS = 0x83704, SHADED_ROW = 0x8370A, SHADED_LENGTH = 0x8370E,
       SHADED_START = 0x83710, SHADED_COLUMN = 0x83712, SHADED_TEXT = 0x83714 };

/* Draw text in the small font at (x, y), changing each pixel by shading table `shade_arg` instead
   of replacing it. Text that is not entirely on the screen is drawn in the plain colour
   `shade_arg`, as in the original. `background` (0xFF = none) fills the text's box first. */
void text_draw_shaded(gptr font, gptr text, int32_t x, int32_t y, uint32_t shade_arg, uint32_t background_arg) {
    uint8_t shade = (uint8_t)shade_arg, background = (uint8_t)background_arg;
    gstrcpy(SHADED_TEXT, text);
    str_upper(SHADED_TEXT);
    int32_t len = (int16_t)strlen(gstr(SHADED_TEXT));
    if (len >= MAX_TEXT) len = MAX_TEXT;
    ICOUNT(65 + 5 * len);
    U16(SHADED_LENGTH) = (uint16_t)len;
    if (background != 0xFF) {
        ICOUNT(5 + 6 * 17);
        for (int32_t r = 0; r < GLYPH_SIZE; r++)
            gmemset(U32(font + FONT_PIXELS) + (uint32_t)x + (uint32_t)(r + y) * 320, background, (uint32_t)len * 6);
        U16(SHADED_COLUMN) = GLYPH_SIZE;
    }
    bool inside = x > 0 && y > 0 && x + len * 6 < 320 && y + 6 < 200;
    int32_t start = inside ? I16(SHADED_START) : 0;      /* never set: 0 */
    for (int32_t r = 0; r < GLYPH_SIZE; r++) {
        ICOUNT(18);
        if (!inside && (y + r < 0 || y + r >= 200)) continue;
        gptr row = U32(font + FONT_PIXELS) + (((uint32_t)(y + r) * 320 + (uint32_t)x) & 0xFFFF);
        U32(SHADED_ROW_PIXELS) = row;
        for (int32_t i = 0; i < len; i++) {
            uint8_t bits = U8(font + FONT_GLYPHS + (uint32_t)(I8(SHADED_TEXT + (uint32_t)i) + start - 0x20) * GLYPH_SIZE + (uint32_t)r);
            U8(SHADED_BITS) = bits;
            ICOUNT((inside ? 35 : 32) + (inside ? 13 : 15) * __builtin_popcount(bits & 0x3F));
            for (int32_t k = 0; k < 6; k++) {
                gptr p = row + (uint32_t)(i * 6 + k);
                if (!(bits & (0x20 >> k))) continue;
                if (inside) U8(p) = U8(SHADE_TABLES + shade * 256u + U8(p));
                else if ((uint32_t)(x + i * 6 + k) < 320) U8(p) = shade;
            }
        }
        U16(SHADED_COLUMN) = (uint16_t)len;
    }
    U16(SHADED_ROW) = GLYPH_SIZE;
    U32(g_text_box) = (uint32_t)x;
    U32(g_text_box + 8) = (uint32_t)y;
    U32(g_text_box + 4) = (uint32_t)(x + len * 6);
    U32(g_text_box + 12) = (uint32_t)(y + 6);
}

/* Draw text with an outline: shading table 4 below and to the right, table 1 above and to the
   left. */
void text_draw_outlined(gptr text, int32_t x_arg, int32_t y_arg, uint32_t unused1, uint32_t unused2) {
    (void)unused1, (void)unused2;
    ICOUNT(55);
    int32_t x = (int16_t)x_arg, above = (int16_t)(y_arg - 1);
    gptr font = U32(g_font);
    text_draw_shaded(font, text, x, above + 1, 4, 0xFF);
    text_draw_shaded(font, text, x + 1, above, 4, 0xFF);
    text_draw_shaded(font, text, x - 1, above, 1, 0xFF);
    text_draw_shaded(font, text, x, above - 1, 1, 0xFF);
    font_draw_text(font, text, x, (int16_t)(above + 1), 0xD1, 0xFF);
}

/* Draw a message in a box in the middle of the screen, as high as the text needs. */
void draw_message_box(gptr text) {
    ICOUNT(100);
    gptr font = U32(g_font);
    int32_t height = (int16_t)text_wrapped_height(font, 0xA0, 0xAE, text, 0xFD, 0, 40, 20, 6, 0);
    int32_t y0 = 0xAA, y1 = 0xB4;
    while (height + 6 > y1 - y0) y0--, y1++, ICOUNT(8);
    for (y1 = y0 + height + 7; y1 > 200; y1--) y0--, ICOUNT(4);
    draw_bevel_box(0x28, y0, 0x118, y1);
    U8(font + FONT_FLAGS) |= 0x80;
    text_draw_wrapped(font, 0xA3, (int16_t)(y0 + 5), text, 0xFD, 0xFF, 40, 10, 6, 0);
    dirty_mark_rect(0x28, y0, 0x118, y1 + 1);
}
