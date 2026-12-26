/* buttons.cpp - screen buttons and menu item lists, rewritten from the recompiled code.
 *
 * A screen's button list holds 50 buttons of 0x1F8 bytes; the fields used here sit at the end of
 * each button. */
#include <stdio.h>

#include "guest.h"
#include "mouse.h"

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

#define MENU_ITEM(m, i) ((m) + 4 + 4 * (uint32_t)(int32_t)(i))   /* address of the pointer */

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

/* ---- menus that wait for a choice ----------------------------------------------------------- */

/* Copy a menu item's rectangle of the frame buffer to the screen. */
void menu_item_present(gptr item) {
    screen_copy_rect(g_screen, I16(item + ITEM_X0), I16(item + ITEM_Y0), I16(item + ITEM_X1) + 1, I16(item + ITEM_Y1) + 1);
}

/* What menu_run returns besides keys. */
enum { MOUSE_SELECTS = 0x200, MOUSE_WHEEL_UP, MOUSE_WHEEL_DOWN };

bool menu_stays;                            /* neither the right button nor Backspace leaves the menu */
uint32_t menu_mouse_settings;               /* bit for each entry of g_menu_strings: the wheel changes it, as Left and Right do */

/* The selectable item at a place, -1 = none. */
static int16_t item_at(gptr m, const struct mouse *mouse) {
    for (int16_t i = 0; i < MENU_ITEMS; i++) {
        gptr item = U32(MENU_ITEM(m, i));
        if (selectable(m, i) && mouse_in(mouse, I16(item + ITEM_X0), I16(item + ITEM_Y0), I16(item + ITEM_X1), I16(item + ITEM_Y1))) return i;
    }
    return -1;
}

/* Moving the mouse to an item selects it, and a click chooses it. */
static uint16_t menu_mouse(gptr m, const struct mouse *mouse) {
    int16_t i = mouse->moved || mouse->left ? item_at(m, mouse) : -1;
    bool other = i >= 0 && i != I16(m);
    if (other) {
        palette_pulse(g_screen, 0);
        menu_items_set_state(m);
        menu_select(m, i);
    }
    if (mouse->left && i >= 0) return KEY_ENTER;
    if (mouse->right && !menu_stays) return KEY_ESCAPE;
    if (mouse->wheel) return mouse->wheel > 0 ? MOUSE_WHEEL_UP : MOUSE_WHEEL_DOWN;
    return other ? MOUSE_SELECTS : 0;
}

/* Has the mouse got to another item, or clicked? This leaves it for menu_mouse. */
static bool mouse_waits(gptr m) {
    struct mouse at = {.x = (int32_t)mouse_state.x, .y = (int32_t)mouse_state.y};
    int16_t i = mouse_moved() ? item_at(m, &at) : -1;
    return mouse_state.left || mouse_state.right || (i >= 0 && i != I16(m));
}

/* The time between two turns of a menu without a key, but not longer than until there is something to show. */
static void menu_wait(gptr m) {
    enum { WAIT = 30, PART = 10 };
    if (!FIXED || U8(g_net_mode) == 1) { delay_ticks(WAIT); return; }
    for (int time = 0; time < WAIT; time += PART) {
        delay_ticks(PART);
        if (mouse_waits(m)) return;
    }
}

/* Run a menu until a key is pressed and return the key. A letter shown highlighted in an item
   selects the item and counts as Enter, and so does Down on an item of type 10. `callback` (0 =
   none) runs every turn, for what goes on behind the menu. */
uint16_t menu_run(gptr m, uint32_t callback) {
    ICOUNT(27);
    uint16_t result = 0;
    bool redraw = true, changed = false;
    gptr box = U32(MENU_ITEM(m, 0));
    if (box && !(U8(g_options_hi) & 0x10)) U8(box + ITEM_FLAGS) |= 4;
    while (!result) {
        ICOUNT(50);
        palette_pulse(g_screen, 0xFF);
        if (redraw || callback) {
            if (callback) call_guest_at(callback, 0, 0, 0, 0);
            ICOUNT(400);
            for (int16_t i = 0; i < MENU_ITEMS; i++) {
                gptr item = U32(MENU_ITEM(m, i));
                if (!item) continue;
                ICOUNT(6);
                if (i == I16(m)) U16(item + ITEM_STATE) = 8;
                menu_item_draw(item);
            }
            redraw = false;
        }
        struct mouse mouse = mouse_take();
        uint16_t key = menu_input_read(U32(g_controls), 0xFF);
        if (!key) key = menu_mouse(m, &mouse);
        if (!key) menu_wait(m);
        if (key) {
            changed = true;
            ICOUNT(400);
            if (key == KEY_ENTER) {
                palette_pulse(g_screen, 0);
                palette_pulse(g_screen, 0);
                redraw = true;
                result = key;
            }
            if (key == KEY_DOWN && (U16(U32(MENU_ITEM(m, I16(m))) + ITEM_FLAGS) >> 4 & 0xF) == 10) {
                palette_pulse(g_screen, 0);
                redraw = true;
                result = KEY_ENTER;
            }
            int16_t letter = (int16_t)(key >= 'a' && key <= 'z' ? key - 0x20 : key);
            for (int16_t i = 0; i < MENU_ITEMS; i++) {
                gptr item = U32(MENU_ITEM(m, i));
                if (!item || !U8(item + ITEM_HOTKEY)) continue;
                ICOUNT(18);
                if (I8(U32(item + ITEM_TEXT) + U8(item + ITEM_HOTKEY) - 1) != letter) continue;
                U16(m) = (uint16_t)i;
                if (!result) result = KEY_ENTER;
            }
            if (!result) result = key;
        }
        box = U32(MENU_ITEM(m, 0));
        if (U8(g_options_hi) & 0x10) {
            menu_item_present(box);
        } else {
            frame_present();
            if ((box && U8(box + ITEM_FLAGS) & 4) || changed) {
                menu_item_present(box);
                U8(box + ITEM_FLAGS) &= 0xFB;
                changed = false;
            }
        }
        anim_table_new_frame(U32(g_anim_table));
    }
    return result;
}

#define MENU_UNCHOSEN 100
#define MENU_FRAME U16(0x84824)             /* set to 14 by every key */

/* A pop-up menu in the box (x0, y0)-(x1, y1), entries `line_height` apart: those of
   g_menu_strings that end in 'a' (which isn't shown). *choice is the number of the selected
   one; Escape puts the old number back. Returns the key that closed the menu: Enter, Escape, Left,
   Right or F1. */
int32_t menu_popup(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t line_height, uint32_t unused, gptr choice,
                   gptr title, uint32_t callback) {
    (void)unused;
    ICOUNT(210);
    gptr m = stack_alloc(MENU_SIZE), text = stack_alloc(0x34);
    gptr labels[30];
    uint8_t numbers[30];
    int16_t count = 0;
    uint16_t before = U16(choice);
    menu_items_reset(m);
    U16(m) = MENU_UNCHOSEN;
    for (int16_t i = 0;; i++) {
        gptr s = g_menu_strings + (uint32_t)i * MENU_TEXTS;
        uint32_t len = (uint32_t)strlen(gstr(s));
        ICOUNT(35 + len / 2);
        if (!len) break;
        if (U8(s + len - 1) != 'a') continue;
        labels[count] = s;
        numbers[count] = (uint8_t)i;
        if (i == I32(choice)) U16(m) = (uint16_t)(count + 1);
        count++;
    }
    if (U16(m) == MENU_UNCHOSEN) U16(m) = 1;

    menu_item_add(m, 0, (int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1, 2, title);
    U8(U32(MENU_ITEM(m, 0)) + ITEM_FLAGS) &= 0xFE;       /* the box can't be selected */
    if (U8(g_net_mode) == 2 && strlen(gstr(title)) < 2) {
        gptr s = g_menu_strings + 5 * MENU_TEXTS;
        ICOUNT(18);
        if (U8(s + (uint32_t)strlen(gstr(s)) - 2) != 'a') y0 += 5;
    }
    int32_t top = y0 + 5;
    if (title && strlen(gstr(title)) > 3) top += y1 - y0 - 9 - line_height * count;     /* below the title */
    for (int16_t i = 0; i < count; i++, top += line_height) {
        ICOUNT(100);
        gstrcpy(text, labels[i]);
        U8(text + (uint32_t)strlen(gstr(text)) - 1) = 0;
        menu_item_add(m, i + 1, (int16_t)(x0 + 5), (int16_t)top, (int16_t)(x1 - 5), (int16_t)(top + 10), 1, text);
        U8(U32(MENU_ITEM(m, i + 1)) + ITEM_FLAGS) &= 0xFD;
    }

    if (!(U8(U32(MENU_ITEM(m, I16(m))) + ITEM_FLAGS) & 1)) menu_select_next(m);
    menu_select(m, I16(m));
    int32_t key;
    for (bool open = true; open;) {
        ICOUNT(50);
        if (I16(m) && choice) U32(choice) = numbers[I16(m) - 1];
        U8(U32(MENU_ITEM(m, I16(m))) + ITEM_FLAGS) |= 4;
        key = (int16_t)menu_run(m, callback);
        if (I16(m) && choice) U32(choice) = numbers[I16(m) - 1];     /* the mouse can have selected another one */
        if (key == MOUSE_WHEEL_UP || key == MOUSE_WHEEL_DOWN) {
            if (!I16(m) || !(menu_mouse_settings >> numbers[I16(m) - 1] & 1)) continue;
            key = key == MOUSE_WHEEL_UP ? KEY_RIGHT : KEY_LEFT;
        }
        if (key == KEY_ENTER && I16(m) - 1 < count) break;
        switch (key) {
        case MOUSE_SELECTS:
            MENU_FRAME = 14;
            screen_play_menu_sound(U32(g_buttons), 0xA0, 1);
            break;
        case KEY_UP: case KEY_DOWN:
            palette_pulse(g_screen, 0);
            (key == KEY_UP ? menu_select_previous : menu_select_next)(m);
            MENU_FRAME = 14;
            screen_play_menu_sound(U32(g_buttons), 0xA0, 1);
            break;
        case KEY_ESCAPE:
            MENU_FRAME = 14;
            U32(choice) = (uint32_t)(int32_t)(int16_t)before;
            open = false;
            break;
        case KEY_LEFT: case KEY_RIGHT:
            palette_pulse(g_screen, 0);
            MENU_FRAME = 14;
            open = false;
            break;
        case KEY_F1:
            open = false;
            break;
        }
    }
    wait_key_release(U32(g_controls));
    menu_items_free(m);
    stack_free(0x34);
    stack_free(MENU_SIZE);
    return key;
}

/* A menu in the box of the main menu with any number of entries, of which some are seen at a time, and DONE below them. Not part of the
   original, but it looks like menu_popup. `chosen` is the selected entry, before and afterwards. False after Escape or DONE. */
bool menu_list(const char *title, const char (*labels)[MENU_LABEL], int32_t count, int32_t *chosen, uint32_t callback) {
    enum { LINE = 11, TITLE_LINE = 10, MARGIN = 4, TITLE = 64 };
    gptr m = stack_alloc(MENU_SIZE), text = stack_alloc(TITLE);
    int32_t x0 = I16(g_menu_x), y0 = I16(g_menu_y), x1 = x0 + I16(g_menu_width), y1 = y0 + I16(g_menu_height);
    int32_t title_lines = (int32_t)strlen(title) < (x1 - x0) / 8 ? 1 : 2;           /* see menu_item_draw */
    int32_t room = y1 - y0 - 2 * MARGIN - TITLE_LINE * title_lines, seen = room / LINE - 1;
    if (seen >= count) seen = count;
    else seen = (room - TITLE_LINE) / LINE - 1;             /* which of them are seen is below the title */
    int32_t at = *chosen < 0 || *chosen >= count ? 0 : *chosen, top = at - seen / 2, key = 0;
    bool shown = false;
    while (key != KEY_ENTER && key != KEY_ESCAPE) {         /* `at` = count is DONE */
        if (at < count && top > at) top = at;
        if (at < count && top < at - seen + 1) top = at - seen + 1;
        if (top > count - seen) top = count - seen;
        if (top < 0) top = 0;
        if (count > seen) snprintf(gstr(text), TITLE, "%s\n%i-%i OF %i", title, top + 1, top + seen, count);
        else snprintf(gstr(text), TITLE, "%s", title);
        menu_items_reset(m);
        menu_item_add(m, 0, x0, y0, x1, y1, 2, text);
        U8(U32(MENU_ITEM(m, 0)) + ITEM_FLAGS) &= 0xFE;                  /* the box can't be selected */
        for (int32_t i = 0; i <= seen; i++) {
            int32_t y = y1 - MARGIN - LINE * (seen + 1 - i);
            snprintf(gstr(text), TITLE, "%s", i < seen ? labels[top + i] : "DONE");
            menu_item_add(m, i + 1, x0 + 5, y, x1 - 5, y + 10, 1, text);
            U8(U32(MENU_ITEM(m, i + 1)) + ITEM_FLAGS) &= 0xFD;
        }
        U16(m) = 1;
        menu_select(m, at < count ? at - top + 1 : seen + 1);
        U8(U32(MENU_ITEM(m, I16(m))) + ITEM_FLAGS) |= 4;
        if (!shown) {                                       /* at once: menu_run waits first, and what was there before would go too early */
            call_guest_at(callback, 0, 0, 0, 0);
            for (int32_t i = 0; i <= seen + 1; i++) menu_item_draw(U32(MENU_ITEM(m, i)));
            wait_retrace();                                 /* else it can be seen half copied */
            screen_present_all();
            anim_table_new_frame(U32(g_anim_table));
            shown = true;
        }
        key = (int16_t)menu_run(m, callback);
        int32_t line = I16(m) - 1, now = line < 0 ? at : line < seen ? top + line : count;     /* the mouse can have selected another one */
        if (key == KEY_UP) now = now ? now - 1 : count;
        if (key == KEY_DOWN) now = now < count ? now + 1 : 0;
        if (key == KEY_PAGE_UP || key == KEY_PAGE_DOWN) {
            now += key == KEY_PAGE_UP ? -seen : seen;
            now = now < 0 ? 0 : now > count ? count : now;
        }
        if (key == KEY_HOME) now = 0;
        if (key == KEY_END) now = count;
        if ((key == MOUSE_WHEEL_UP || key == MOUSE_WHEEL_DOWN) && count > seen) {       /* the list moves below the mouse */
            int32_t by = key == MOUSE_WHEEL_UP ? -1 : 1;
            if (top + by >= 0 && top + by <= count - seen) top += by, now += now < count ? by : 0;
        }
        if (now != at) {
            palette_pulse(g_screen, 0);
            screen_play_menu_sound(U32(g_buttons), 0xA0, 1);
        }
        MENU_FRAME = 14;
        at = now;
        menu_items_free(m);
    }
    wait_key_release(U32(g_controls));
    stack_free(TITLE);
    stack_free(MENU_SIZE);
    if (key == KEY_ESCAPE || at == count) return false;
    *chosen = at;
    return true;
}

/* Ask a question with the answers Yes (left) and No in the box (x0, y0)-(x1, y1); `answer` is
   the one selected first (1 = Yes, 0 = No, -1 = neither). With `save` the box saves what is behind
   it. Returns the answer. The keys Y and N answer directly. */
int32_t yes_no_box(int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg, gptr text, int32_t answer, uint32_t save,
                   uint32_t callback) {
    ICOUNT(97);
    int32_t x0 = (int16_t)x0_arg, y0 = (int16_t)y0_arg, x1 = (int16_t)x1_arg, y1 = (int16_t)y1_arg;
    gptr box = stack_alloc(0x18), m = stack_alloc(MENU_SIZE);
    menu_item_init(box, x0, y0, x1, y1, 2, text, (uint8_t)save);
    menu_items_reset(m);
    U8(box + ITEM_FLAGS) = (U8(box + ITEM_FLAGS) | 2) & 0xFE;
    menu_item_draw(box);

    menu_item_add(m, 0, x0, y0, x1, y1, 2, text);
    U8(U32(MENU_ITEM(m, 0)) + ITEM_FLAGS) &= 0xFE;
    int32_t middle = x0 + (x1 - x0) / 2, top = (int16_t)(y1 - 17), bottom = (int16_t)(y1 - 6);
    enum { NO = 1, YES = 2 };
    menu_item_add(m, YES, (int16_t)(middle - 40), top, (int16_t)(middle - 5), bottom, 1, lang_string(0xE6));
    menu_item_add(m, NO, (int16_t)(middle + 5), top, (int16_t)(middle + 40), bottom, 1, lang_string(0xE5));
    wait_key_release(U32(g_controls));
    if ((int16_t)answer != -1) U16(m) = (uint16_t)(answer + 1);
    menu_items_set_state(m);
    menu_draw(m);

    int32_t result = -1;
    while (result < 0) {
        int16_t key = (int16_t)menu_run(m, callback);
        ICOUNT(20);
        if (key == KEY_ENTER && I16(m) == YES) result = 1;
        else if (key == KEY_ENTER && I16(m) == NO) result = 0;
        else if (key == KEY_LEFT || key == KEY_RIGHT) {
            palette_pulse(g_screen, 0);
            int16_t i = I16(m);
            menu_items_set_state(m);
            do {
                ICOUNT(13);
                if (++i >= MENU_ITEMS) i = 0;
            } while (!selectable(m, i));
            menu_select(m, i);
        } else if (key == 'y' || key == 'Y') result = 1;
        else if (key == 'n' || key == 'N') result = 0;
    }
    menu_items_free(m);
    menu_item_destroy(box);
    stack_free(MENU_SIZE);
    stack_free(0x18);
    return result;
}

/* Show `text` in a box from (x0, y0), at least as high as to y1 and enlarged to fit, and wait for a
   key. In a network game with 0x905ED clear the text is shown as a message instead. */
void text_box_show(gptr text, int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    int32_t x0 = (int16_t)x0_arg, x1 = (int16_t)x1_arg;
    int16_t y0 = (int16_t)y0_arg, y1 = (int16_t)y1_arg;
    ICOUNT(26);
    if (U8(g_net_mode) == 1 && !U8(0x905ED)) {
        message_show(text, 0);
        U8(g_message_hidden) = 1;
        return;
    }
    ICOUNT(105);
    gptr font = U32(g_font);
    int32_t middle = x0 + (x1 - x0) / 2;
    uint32_t width = (uint8_t)((x1 - x0) / 8);
    int32_t height = text_wrapped_height(font, middle, y0 + 4, text, 0xFD, 0, width, 20, 10, 0);
    while ((int16_t)height + 7 > y1 - y0) y0--, y1++, ICOUNT(10);
    wait_key_release(U32(g_controls));
    menu_input_read(U32(g_controls), 1);
    U32(U32(g_controls) + 4) = 0;
    int32_t bottom = (int16_t)(y0 + height + 7);
    draw_bevel_box(x0, y0, x1, bottom);
    U8(font + 0x16) |= 0x80;                             /* centred */
    text_draw_wrapped8(font, (int16_t)middle, (int16_t)(y0 + 5), text, 0xFD, 0, width, 10, 0);
    screen_copy_rect(g_screen, x0, y0, x1 + 1, bottom + 1);
    while (!menu_input_read(U32(g_controls), 1)) ICOUNT(5);
    wait_key_release(U32(g_controls));
    U32(U32(g_controls) + 4) = 0;
}

/* Pause the fight ("GAME PAUSED", message 0xD4) until a key is pressed or a robot has bit 0 of +0x34
   set. Returns the key, 0 without one. */
uint16_t fight_pause(void) {
    ICOUNT(50);
    gptr box = stack_alloc(0x18);
    uint16_t key = 0;
    menu_item_init(box, 0x5A, 0x46, 0xE6, 0x74, 2, lang_string(0xD4), 0);
    U8(box + ITEM_FLAGS) = (U8(box + ITEM_FLAGS) & 0xFC) | 2;
    menu_item_draw(box);
    screen_present_all();
    delay_ticks(500);
    menu_input_read(U32(g_controls), 100);
    while (!key && !(U8(U32(g_player1) + 0x34) & 1) && !(U8(U32(g_player2) + 0x34) & 1)) {
        ICOUNT(16);
        delay_ticks(50);
        key = menu_input_read(U32(g_controls), 100);
    }
    fight_frame_draw();
    screen_present_all();
    anim_table_new_frame(U32(g_anim_table));
    menu_item_destroy(box);
    stack_free(0x18);
    return key;
}

/* Called for both robots when a fight, the intro or the credits end; the function it calls is empty. */
void players_leave(void) {
    ICOUNT(7);
    if (!U8(g_sound_ready)) return;
    if (U32(g_player1)) empty_function3();
    if (U32(g_player2)) empty_function3();
}
