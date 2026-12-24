/* intro.cpp, continued - a line in which the player types a text, such as a name for the high scores, rewritten from the
 * recompiled code. */
#include "guest.h"
#include "mouse.h"
#include "shared.h"

enum { GLYPH = 6 };                                     /* letters are 6 x 6 pixels, see font.c */
enum { FONT_FIRST_COLOR = 0x00, FONT_LAST_COLOR = 0x01, FONT_TARGET = 0x18, FONT_GLYPHS = 0x704 };
enum { CLICK_1 = 0xC8, CLICK_2 = 0xC9, MOUSE_X = 0x416, MOUSE_Y = 0x418 };     /* the original has no mouse, but this was meant for one */

struct typing {
    gptr font, line;                                    /* `line` is padded with spaces */
    int32_t x, y, size;                                 /* `size` in letters */
    uint32_t color, background;
    int32_t cursor;                                     /* where the next letter goes, from 0 */
    bool insert;
    bool selected;                                      /* the whole text is highlighted, the next letter replaces it */
    int32_t pulse, pulse_step;                          /* colour of the cursor, between two of the font */
};

static void line_draw(struct typing *t) {
    ICOUNT(18);
    str_pad(t->font, t->line, t->size);
    font_draw_text(t->font, t->line, t->x, t->y, t->color, t->background);
}

/* Put the letter's pixels, six bits in a row, into a picture of the letter's size. */
static void glyph_put(uint8_t *picture, gptr font, uint32_t letter, uint32_t color) {
    ICOUNT(6 * 40);
    for (uint32_t row = 0; row < GLYPH; row++)
        for (uint32_t column = 0; column < GLYPH; column++)
            if (U8(font + FONT_GLYPHS + letter * GLYPH + row) >> (GLYPH - 1 - column) & 1) picture[row * GLYPH + column] = (uint8_t)color;
}

/* Where the text ends, without the spaces that follow it. */
static int32_t text_end(struct typing *t) {
    int32_t end = t->size;
    while (end > 0 && U8(t->line + (uint32_t)end - 1) == ' ') end--;
    return end;
}

/* Draw the letter at `place` with `mark` in `mark_color` behind it. */
enum { SPACE = ' ', LINE = '_' - SPACE, BLOCK = 0x7F - SPACE };
static void letter_mark(struct typing *t, int32_t place, uint32_t mark, uint32_t mark_color) {
    enum { TRANSPARENT = 0xFF };
    uint8_t letter = U8(t->line + (uint32_t)place), picture[GLYPH * GLYPH];
    ICOUNT(90);
    if (letter >= 'a' && letter <= 'z') letter -= 'a' - 'A';
    gptr target = U32(g_frame_buffer) + (uint32_t)((t->y - 1) * 320 + t->x + place * GLYPH);
    memset(picture, (int)t->background, sizeof picture);
    if (t->background == TRANSPARENT)
        for (uint32_t row = 0; row < GLYPH; row++) ICOUNT(19), memcpy(picture + row * GLYPH, mem + target + row * 320, GLYPH);
    glyph_put(picture, t->font, mark, mark_color);
    glyph_put(picture, t->font, (uint32_t)letter - SPACE, t->color);
    for (uint32_t row = 0; row < GLYPH; row++) ICOUNT(24), memcpy(mem + target + row * 320, picture + row * GLYPH, GLYPH);
}

/* Draw the cursor and the letter on it: a line under it while letters are inserted, else a block behind it. A highlighted text
   has blocks behind all its letters instead. */
static void cursor_draw(struct typing *t) {
    if (!t->selected) {
        letter_mark(t, t->cursor, t->insert ? LINE : BLOCK, (uint32_t)t->pulse);
        return;
    }
    uint32_t highlight = U8(t->font + FONT_FIRST_COLOR) + 3u;       /* dark, so that the letters stand out */
    for (int32_t i = 0, end = text_end(t); i < end; i++) letter_mark(t, i, BLOCK, highlight);
}

static void cursor_pulse(struct typing *t) {
    ICOUNT(18);
    if (t->pulse <= U8(t->font + FONT_FIRST_COLOR) || t->pulse >= U8(t->font + FONT_LAST_COLOR)) t->pulse_step = -t->pulse_step;
    t->pulse = (int16_t)(t->pulse + t->pulse_step);
}

/* A key while the text is highlighted: a letter replaces it, Backspace and Delete remove it, and the arrows go to its start or
   end. Returns whether `edit` still has to do something with the key. */
static bool edit_selected(struct typing *t, uint32_t key) {
    bool letter = key >= ' ' && key <= 0x7F;
    if (letter || key == KEY_BACKSPACE || key == KEY_DELETE) {
        U8(t->line) = 0;
        str_pad(t->font, t->line, t->size);
        t->cursor = 0;
    } else if (key == KEY_LEFT) {
        t->cursor = 0;
    } else if (key != KEY_RIGHT) {
        return true;                                    /* still highlighted; the cursor is at the end already */
    }
    t->selected = false;
    return letter;
}

/* Change the line, or where the cursor is, as `key` says. */
static void edit(struct typing *t, uint32_t key) {
    if (t->selected && !edit_selected(t, key)) return;
    gptr at = t->line + (uint32_t)t->cursor;
    int32_t behind = t->size - t->cursor;               /* letters from the cursor on */
    ICOUNT(35);
    if (key >= ' ' && key <= 0x7F && behind > 0) {
        if (t->insert) ICOUNT(26), gmemcpy(at + 1, at, (uint32_t)behind);
        U8(at) = (uint8_t)key;
        t->cursor++;
    }
    if (key == KEY_BACKSPACE && t->cursor > 0) {
        ICOUNT(30);
        gmemcpy(at - 1, at, (uint32_t)behind + 1);
        t->cursor--;
    }
    if (key == KEY_DELETE) ICOUNT(30), gmemcpy(at, at + 1, (uint32_t)behind);
    if (key == KEY_INSERT) t->insert = !t->insert;
    if (key == KEY_RIGHT && t->cursor < t->size && t->cursor < (int32_t)strlen(gstr(t->line))) t->cursor++;
    if (key == KEY_LEFT && t->cursor > 0) t->cursor--;
    if (t->cursor > t->size - 1) t->cursor = t->size - 1;
}

/* A click moves the cursor, or ends typing outside the line. Returns whether it was inside. */
static bool click(struct typing *t) {
    int32_t x = I16(U32(g_controls) + MOUSE_X), y = I16(U32(g_controls) + MOUSE_Y);
    ICOUNT(24);
    if (x >= t->x + t->size * GLYPH || x <= t->x || y <= t->y || y >= t->y + GLYPH) return false;
    t->selected = false;
    t->cursor = (x - t->x) / GLYPH;
    if (!FIXED) return true;
    int32_t end = text_end(t);                          /* not behind the text, which is followed by spaces */
    if (t->cursor > end) t->cursor = end;
    return true;
}

/* Let the player type a text of up to `size` letters over `text`, until Enter, Up, Down or Escape, which leaves it as it was.
   Returns that key. `callback` draws what is behind the line for each frame; without one (0) nothing is drawn behind it.
   With `field` it works like a text field on a web page: the text is highlighted at first, and letters are inserted. */
uint32_t text_input_as(bool field, gptr font, gptr text, int32_t x, int32_t y, int32_t size, uint32_t color, uint32_t background,
                       uint32_t callback) {
    enum { LONGEST = 52 };
    gptr line = stack_alloc(LONGEST), target = U32(U32(g_font) + FONT_TARGET);
    struct typing t = {
        .font = font, .line = line, .x = (int16_t)x, .y = (int16_t)(y + 1), .size = (int16_t)size,
        .color = (uint8_t)color, .background = (uint8_t)background, .pulse = U8(font + FONT_FIRST_COLOR) + 1, .pulse_step = 1,
        .insert = field,
    };
    ICOUNT(60);
    if (!callback) U32(U32(g_font) + FONT_TARGET) = U32(g_back_buffer);
    gstrcpy(line, text);
    str_pad(font, line, t.size);
    if (field && text_end(&t)) {
        t.selected = true;
        t.cursor = text_end(&t) < t.size ? text_end(&t) : t.size - 1;
    }
    uint32_t key;
    bool ended = false;
    while (!ended) {
        ICOUNT(60);
        struct mouse mouse = mouse_take();
        key = (uint8_t)menu_input_read(U32(g_controls), 0);
        if (!key && mouse.right) key = KEY_ESCAPE;
        if (!key && mouse.left) {
            key = CLICK_1;
            I16(U32(g_controls) + MOUSE_X) = (int16_t)mouse.x;
            I16(U32(g_controls) + MOUSE_Y) = (int16_t)mouse.y;
        }
        if (callback) call_guest_at(callback, 0, 0, 0, 0);
        font_draw_text(font, line, t.x, t.y, t.color, t.background);
        cursor_draw(&t);
        delay_short();
        cursor_pulse(&t);
        frame_present();
        anim_table_new_frame(U32(g_anim_table));
        edit(&t, key);
        line_draw(&t);
        bool inside = true;
        if (key == CLICK_1 || key == CLICK_2) inside = click(&t);
        ended = !inside || key == KEY_ENTER || key == KEY_UP || key == KEY_DOWN || key == KEY_ESCAPE;
        if (!ended) screen_copy_rect(g_screen, t.x, t.y - 1, t.x + (t.size + 1) * GLYPH, t.y + GLYPH);
    }
    ICOUNT(30 + 5 * (int32_t)strlen(gstr(line)));
    if (key == KEY_ESCAPE) gstrcpy(line, text);
    else gstrcpy(text, line);
    U32(U32(g_font) + FONT_TARGET) = target;
    str_pad(font, line, t.size);
    str_pad(font, text, t.size);
    font_draw_text(font, line, t.x, t.y, t.color, t.background);
    stack_free(LONGEST);
    return key;
}

/* The same as in the original: the cursor starts on the first letter, and letters are typed over the old ones. */
uint32_t text_input(gptr font, gptr text, int32_t x, int32_t y, int32_t size, uint32_t color, uint32_t background, uint32_t callback) {
    return text_input_as(false, font, text, x, y, size, color, background, callback);
}
