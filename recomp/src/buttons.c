/* buttons.cpp - screen buttons and menu item lists, rewritten from the recompiled code (in progress).
 *
 * A screen's button list holds 50 buttons of 0x1F8 bytes; the fields used here sit at the end of
 * each button. */
#include "guest.h"

#define BUTTONS 50
#define BUTTON(list, i) ((list) + (uint32_t)(i) * 0x1F8)
#define BTN_FRAME 0x374         /* uint16: animation frame of the highlight */
#define BTN_KIND 0x37A          /* uint16: 0 = inactive */
#define BTN_GROUP 0x37C         /* uint8: 0 = not part of a radio group */
#define BTN_FLAGS 0x380         /* bit 0: highlighted */

/* Remove the highlight from active buttons outside any group. */
void buttons_unhighlight(gptr list) {
    ICOUNT(563);
    for (int16_t i = 0; i < BUTTONS; i++) {
        gptr b = BUTTON(list, i);
        if ((U8(b + BTN_FLAGS) & 1) && U16(b + BTN_KIND) && !U8(b + BTN_GROUP)) U8(b + BTN_FLAGS) &= 0xFE;
    }
}

/* Highlight (from the first frame) every kind-1 button outside any group. */
void buttons_highlight(gptr list) {
    ICOUNT(520);
    for (int16_t i = 0; i < BUTTONS; i++) {
        gptr b = BUTTON(list, i);
        if (!(U8(b + BTN_FLAGS) & 1) && U16(b + BTN_KIND) && !U8(b + BTN_GROUP) && U16(b + BTN_KIND) <= 1) {
            U16(b + BTN_FRAME) = 0;
            U8(b + BTN_FLAGS) |= 1;
        }
    }
}

/* Put each of the 40 menu items in state 9. */
void menu_items_set_state(gptr m) {
    ICOUNT(453);
    for (int16_t i = 0; i < 40; i++) {
        gptr item = U32(m + 4 + 4 * (uint32_t)i);
        if (item) U16(item + 0x10) = 9;
    }
}

/* Save a rectangle (x0 <= x < x1, y0 <= y < y1) of the frame buffer into the 320x200 buffer at
   o + 0x14, at the same position. */
void backdrop_save_rect(gptr o, int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    ICOUNT(18);
    int16_t x0 = (int16_t)x0_arg, x1 = (int16_t)x1_arg, y1 = (int16_t)y1_arg;
    if (!U32(o + 0x14)) return;
    for (int16_t y = (int16_t)y0_arg; y < y1; y++) {
        ICOUNT(28 + (x1 - x0) / 4);
        uint32_t at = (uint32_t)(int32_t)y * 320 + (uint32_t)(int32_t)x0;
        gmemcpy(U32(o + 0x14) + at, U32(g_frame_buffer) + at, (uint32_t)((int32_t)x1 - x0));
    }
}

#define BTN_START_FRAME 0x354   /* uint16 */
#define BTN_STYLE 0x368         /* bit 6: can be started */

/* With option bit 0x80, start button `index` (20 or 21: the two players' bars) at its start
   frame less |amount|, unless it is grouped or already running. */
static void button_start(int index, int32_t amount) {
    if (amount < 0) amount = -amount;
    if (!(U8(g_options) & 0x80)) return;
    gptr b = BUTTON(U32(g_buttons), index);
    if (!(U8(b + BTN_STYLE) & 0x40) || U8(b + BTN_GROUP) || (U8(b + BTN_FLAGS) & 1)) return;
    U8(b + BTN_FLAGS) |= 1;
    U16(b + BTN_FRAME) = (uint16_t)(U16(b + BTN_START_FRAME) - amount);
}
void button20_start(int32_t amount) { ICOUNT(18); button_start(20, amount); }
void button21_start(int32_t amount) { ICOUNT(18); button_start(21, amount); }

/* Copy a button's rectangle (int16 x0, x1, y0, y1 at +4) to the screen, both ends inclusive,
   unless option bit 0x10 of g_options_hi is set. */
void button_present(gptr b) {
    ICOUNT(18);
    if (U8(g_options_hi) & 0x10) return;
    screen_copy_rect(g_screen, I16(b + 4), I16(b + 8), I16(b + 6) + 1, I16(b + 0x0A) + 1);
}

/* A box filled with a 5-pixel grid (colour 0xAB) and a two-colour frame (0xA2 / 0xA4). */
void draw_grid_box(int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    ICOUNT(50);
    int16_t x0 = (int16_t)x0_arg, y0 = (int16_t)y0_arg, x1 = (int16_t)x1_arg, y1 = (int16_t)y1_arg;
    for (int16_t x = x0; x < x1; x += 5) ICOUNT(13), screen_line(g_screen, x, y0, x, y1, 0xAB);
    for (int16_t y = y0; y < y1; y += 5) ICOUNT(11), screen_line(g_screen, x0, y, x1, y, 0xAB);
    screen_rect(g_screen, x0 + 1, y0 + 1, x1, y1, 0xA2);
    screen_rect(g_screen, x0, y0, x1 - 1, y1 - 1, 0xA4);
}

/* Destroy a menu item: free its text (+0x0C) unless its type (bits 4..7 of +0x12) is 5 or 6,
   which don't own it, and its saved background (+0). */
gptr menu_item_destroy(gptr item) {
    ICOUNT(25);
    uint32_t type = (U16(item + 0x12) >> 4) & 0xF;
    if (type != 5 && type != 6 && U32(item + 0x0C)) {
        call_guest(w_free, U32(item + 0x0C), 0, 0, 0);
        U32(item + 0x0C) = 0;
    }
    if (U32(item)) call_guest(w_operator_delete, saved_rect_restore(U32(item)), 0, 0, 0);
    U32(item) = 0;
    return item;
}

/* ---- menu item lists: the selected index (int16), then 40 item pointers ---------------------- */

#define MENU_ITEMS 40
#define MENU_ITEM(m, i) ((m) + 4 + 4 * (uint32_t)(int32_t)(i))   /* address of the pointer */

/* A menu item (0x18 bytes). */
enum {
    ITEM_SAVED = 0x00,          /* gptr: saved background, see saved_rect_create */
    ITEM_X0 = 0x04,             /* int16 */
    ITEM_X1 = 0x06,
    ITEM_Y0 = 0x08,
    ITEM_Y1 = 0x0A,
    ITEM_TEXT = 0x0C,           /* gptr */
    ITEM_STATE = 0x10,          /* uint16: 8 = selected, 9 = not */
    ITEM_FLAGS = 0x12,          /* uint16: bit 0 selectable, bit 1 tinted, bit 2 redraw, bits 4..7 type */
    ITEM_HOTKEY = 0x14,         /* byte: position (from 1) of the letter shown highlighted, 0 = none */
};

/* Construct a menu item. Its text is copied, except for types 5 and 6, which keep the pointer. */
gptr menu_item_init(gptr item, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t type, gptr text, uint32_t save) {
    type &= 0xF;
    U16(item + ITEM_X0) = (uint16_t)x0;
    U16(item + ITEM_X1) = (uint16_t)x1;
    U16(item + ITEM_Y0) = (uint16_t)y0;
    U16(item + ITEM_Y1) = (uint16_t)y1;
    U32(item + ITEM_SAVED) = 0;
    U16(item + ITEM_STATE) = 9;
    U8(item + 0x14) = 0;
    U8(item + ITEM_FLAGS) = (uint8_t)(type << 4 | (U8(item + ITEM_FLAGS) & 0x0F));
    if (type != 5 && type != 6 && text) {
        U32(item + ITEM_TEXT) = mem_alloc((uint32_t)strlen(gstr(text)) + 1);
        if (!U32(item + ITEM_TEXT)) fatal_message(0xA7, 0x28, 0x80208 /* "buttons.cpp" */);
        gstrcpy(U32(item + ITEM_TEXT), text);
    } else {
        U32(item + ITEM_TEXT) = text;
    }
    U8(item + ITEM_FLAGS) |= 7;         /* only now: allocating the text can end in a fatal error */
    if ((uint8_t)save) {
        gptr r = call_guest(w_operator_new, 12, 0, 0, 0);
        if (r) r = saved_rect_create(r, (int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1);
        U32(item + ITEM_SAVED) = r;
    }
    return item;
}

static void menu_item_delete(gptr slot) {
    if (U32(slot)) call_guest(w_operator_delete, menu_item_destroy(U32(slot)), 0, 0, 0);
}

/* Destroy all items of a menu. */
gptr menu_items_free(gptr m) {
    ICOUNT(375);
    for (int i = 0; i < MENU_ITEMS; i++) {
        menu_item_delete(MENU_ITEM(m, i));
        U32(MENU_ITEM(m, i)) = 0;
    }
    return m;
}

/* Create menu item `index`, replacing the one there. */
void menu_item_add(gptr m, int32_t index, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t type, gptr text) {
    ICOUNT(45);
    gptr slot = MENU_ITEM(m, (int16_t)index);
    menu_item_delete(slot);
    gptr item = call_guest(w_operator_new, 0x18, 0, 0, 0);
    if (item) item = menu_item_init(item, x0, y0, x1, y1, (uint8_t)type, text, 0);
    U32(slot) = item;
    if (!item) fatal_message(0xA7, 0x1A6, 0x80214 /* "buttons.cpp" */);
}

/* The frame of a menu item: two edges in `light`, the others in `dark` (offsets of colours in
   the screen object). */
static void draw_frame(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t light, uint32_t dark) {
    screen_line(g_screen, (uint32_t)x0, (uint32_t)y0, (uint32_t)x1, (uint32_t)y0, U8(g_screen + light));
    screen_line(g_screen, (uint32_t)x0, (uint32_t)y0, (uint32_t)x0, (uint32_t)y1, U8(g_screen + light));
    screen_line(g_screen, (uint32_t)x0, (uint32_t)y1, (uint32_t)x1, (uint32_t)y1, U8(g_screen + dark));
    screen_line(g_screen, (uint32_t)x1, (uint32_t)y0, (uint32_t)x1, (uint32_t)y1, U8(g_screen + dark));
}

/* Draw a menu item: tinted background with a grid, frame and text. */
void menu_item_draw(gptr item) {
    enum { FONT_FLAGS = 0x16, FONT_CENTRED = 0x80, SELECTED = 8, SELECTABLE = 1, TINTED = 2,
           BUTTON_TYPE = 1, TEXT_BLOCK = 2, BUTTON_TYPE2 = 10, BIG_BOX = 0xB0, LINE_BOX = 10 };
    int32_t x0 = I16(item + ITEM_X0), y0 = I16(item + ITEM_Y0), x1 = I16(item + ITEM_X1), y1 = I16(item + ITEM_Y1);
    int32_t height = y1 - y0, half_width = (x1 - x0) / 2;
    uint8_t flags = U8(item + ITEM_FLAGS);
    bool selected = I16(item + ITEM_STATE) == SELECTED;
    uint32_t shade = selected || (flags & SELECTABLE) ? 2 : 0;
    uint32_t color = selected ? 0xFF : flags & SELECTABLE ? 0xFE : 0xFD;
    gptr font = U32(g_font), text = U32(item + ITEM_TEXT);
    ICOUNT(160);
    U16(font + FONT_FLAGS) = FONT_CENTRED;
    if ((flags & TINTED) && !selected && height > 20) {
        screen_remap_rect(g_screen, (uint32_t)x0, (uint32_t)y0, (uint32_t)x1 + 1, (uint32_t)y1 + 1, shade);
        screen_draw_grid(g_screen, (uint32_t)x0, (uint32_t)y0, (uint32_t)x1, (uint32_t)y1, 8, 0xFC);
    }
    if (height != LINE_BOX) draw_frame(x0, y0, x1, y1, selected ? 2 : 1, selected ? 3 : 4);
    if (height == BIG_BOX) {                    /* a strip at the bottom with a field at its right end */
        uint32_t light = U8(g_screen + 1), dark = U8(g_screen + 4), left = (uint32_t)x0, right = (uint32_t)x1, end = (uint32_t)y1;
        screen_line(g_screen, left, end - 0x13, right, end - 0x13, dark);
        screen_line(g_screen, left, end - 0x12, right, end - 0x12, light);
        screen_line(g_screen, right - 0x36, end - 0x12, right - 0x36, end + 1, light);
        screen_line(g_screen, right - 0x37, end - 0x13, right - 0x37, end, dark);
    }
    uint32_t type = (U16(item + ITEM_FLAGS) >> 4) & 0xF;
    if (type == BUTTON_TYPE || type == BUTTON_TYPE2) {
        int32_t y = y0 + 1 + (height - 8) / 2;
        if (text) font_draw_text8(font, text, x0 + half_width - 4 * (int32_t)strlen(gstr(text)), y, color, 0xFF);
        uint32_t hotkey = U8(item + ITEM_HOTKEY);
        if (hotkey && (U8(item + ITEM_FLAGS) & SELECTABLE)) {
            gptr letter = stack_alloc(4);
            U16(letter) = U8(text + hotkey - 1);
            font_draw_text8(U32(g_font), letter, x0 + half_width + (int32_t)hotkey, y, 0xEA, 0xFF);
            stack_free(4);
        }
    } else if (type == TEXT_BLOCK && text) {
        U16(font + FONT_FLAGS) |= FONT_CENTRED;
        text_draw_wrapped8(font, x0 + half_width, y0 + 4, text, color, shade, (uint8_t)((x1 - x0) / 8), 10, 0);
    }
}

/* Move a menu's selection to item `index` and redraw both items. */
void menu_select(gptr m, int32_t index) {
    ICOUNT(50);
    int16_t old = I16(m), new = (int16_t)index;
    U8(U32(MENU_ITEM(m, old)) + ITEM_FLAGS) = (U8(U32(MENU_ITEM(m, old)) + ITEM_FLAGS) & 0xFD) | 4;
    U16(m) = (uint16_t)new;
    gptr first = U32(MENU_ITEM(m, 0));
    if (first && !(U8(g_options_hi) & 0x10)) U8(first + ITEM_FLAGS) |= 4;
    gptr item = U32(MENU_ITEM(m, new));
    if (new != -1) U16(item + ITEM_STATE) = 8;
    if (old != -1 && old != new) U16(U32(MENU_ITEM(m, old)) + ITEM_STATE) = 9;
    U8(item + ITEM_FLAGS) |= 4;
    if (new != -1) menu_item_draw(item);
    if (old != -1 && old != new && U32(MENU_ITEM(m, old))) menu_item_draw(U32(MENU_ITEM(m, old)));
}

static bool selectable(gptr m, int16_t i) {
    gptr item = U32(MENU_ITEM(m, i));
    return item && (U8(item + ITEM_FLAGS) & 1);
}

/* Select the next selectable item, wrapping around. */
void menu_select_next(gptr m) {
    ICOUNT(24);
    int16_t i = I16(m) + 1;
    menu_items_set_state(m);
    while (!selectable(m, i)) {
        ICOUNT(11);
        if (++i >= MENU_ITEMS) i = 0;
    }
    menu_select(m, i);
}

/* Select the previous selectable item, wrapping around. */
void menu_select_previous(gptr m) {
    ICOUNT(24);
    int16_t i = I16(m) - 1;
    menu_items_set_state(m);
    if (i < 0) i = MENU_ITEMS - 1;
    while (!selectable(m, i)) {
        ICOUNT(11);
        if (--i < 0) i = MENU_ITEMS - 1;
    }
    menu_select(m, i);
}

/* Draw all items of a menu, the current one as selected. */
void menu_draw(gptr m) {
    ICOUNT(331);
    for (int16_t i = 0; i < MENU_ITEMS; i++) {
        gptr item = U32(MENU_ITEM(m, i));
        if (!item) continue;
        if (i == I16(m)) U16(item + ITEM_STATE) = 8;
        ICOUNT(6);
        menu_item_draw(item);
    }
}

/* ---- screens: animated buttons --------------------------------------------------------------- */

/* Give every button that has one its alternative animation script `n`. */
void buttons_use_script(gptr list, uint32_t n) {
    ICOUNT(422);
    for (int16_t i = 0; i < BUTTONS; i++) {
        gptr b = BUTTON(list, i), script = U32(b + 0x32C + 4 * (uint32_t)(uint8_t)n);
        if ((U8(b + BTN_STYLE) & 0x40) && script && strlen(gstr(script)) > 2) anim_set_script(b + 0x18C, script);
    }
}

/* Draw button `index` at its current frame into the frame buffer and the saved background. */
void backdrop_draw_button(gptr o, uint32_t index) {
    ICOUNT(30);
    frame_restore(o);
    gptr b = BUTTON(o, (uint8_t)index);
    if (U8(b + BTN_STYLE) & 0x40) {
        anim_run_script(b + 0x18C, I16(b + BTN_FRAME));
        U16(g_draw_flags) = 0;
        sprite_draw(b + 0x198 + (U8(b + BTN_STYLE) & 0x1Fu) * 16, 0, 0);
    }
    frame_save(o);
}

/* Draw a sprite into the frame buffer and the saved background, and show it. */
void backdrop_draw_sprite(gptr o, int32_t x, int32_t y, gptr sprite) {
    ICOUNT(25);
    frame_restore(o);
    sprite_draw(sprite, (int16_t)x, (int16_t)y);
    frame_save(o);
    sprite_present(sprite, (int16_t)x, (int16_t)y);
}
