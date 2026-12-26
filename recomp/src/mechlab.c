/* mechlab.cpp - the mech lab, where a pilot buys, trains and enters tournaments, rewritten from the recompiled code.
 *
 * This file has the panel at the bottom of the lab, prices, photos and the pilots' files; lab.c has the menus,
 * labdraw.c the rest of the screen and rivals.c the rivals in a tournament. */
#include <stdlib.h>

#include "lab.h"
#include "mouse.h"

/* The highest levels are in g_robot_limits + 3..8. */
const struct upgrade upgrades[UPGRADES] = {
    [ARM_SPEED] = {PILOT_UPGRADES, 10, 2, 5, 1, 6, 0x1D4},      [ARM_POWER] = {PILOT_UPGRADES, 0, 2, 4, 1, 4, 0x1D6},
    [LEG_SPEED] = {PILOT_UPGRADES + 2, 0, 2, 6, 2, 7, 0x1D8},   [LEG_POWER] = {PILOT_UPGRADES, 5, 2, 3, 2, 5, 0x1DA},
    [ARMOR] = {PILOT_UPGRADES + 2, 5, 5, 7, 0, 8, 0x1D0},       [STUN_RESISTANCE] = {PILOT_UPGRADES + 2, 10, 3, 8, 0, 9, 0x1D2},
};

/* RENAME and DELETE are in the middle of the panel, one above the other. */
const struct manage_entry manage_entries[MANAGE_ENTRIES + 1] = {
    [MANAGE_RENAME] = {LOAD, -103, -15}, [MANAGE_DELETE] = {DELETE, -103, -2}, [MANAGE_DONE] = {QUIT, 0, 0},
};

/* The word for a part of the robot, such as FLAIL for its arms; the upgrades of its limbs have one. */
static gptr part_word(uint32_t part) { return lang_string(U8(g_robot_limits + part) + 0x26F); }
gptr upgrade_part(int u) { return part_word(upgrades[u].part); }

/* Show the mech lab screen: the bottom area while a dialog is open, otherwise the frame plus
   whichever areas were marked as changed. */
void mechlab_present(void) {
    TEST_POINT(0x3BDBC);
    ICOUNT(28);
    if (U8(g_mechlab_busy) || U8(g_mechlab_busy + 1)) {
        screen_copy_rect(g_screen, 0x0A, 0x90, 0x136, 0xC8);
        if (U8(g_mechlab_redraw_info)) {
            screen_copy_rect(g_screen, 0x1E, 0x84, 0x122, 0x90);
            U8(g_mechlab_redraw_info) = 0;
        }
        return;
    }
    frame_present();
    if (U8(g_mechlab_redraw_info)) {
        screen_copy_rect(g_screen, 0x1E, 0x84, 0x122, 0x90);
        U8(g_mechlab_redraw_info) = 0;
        screen_copy_rect(g_screen, 0xB4, 0x90, 0x140, 0xC3);
    }
    if (U8(g_mechlab_redraw_bottom)) {
        screen_copy_rect(g_screen, 0, 0x81, 0x140, 0xC8);
        U8(g_mechlab_redraw_bottom) = 0;
    }
    if (U8(g_mechlab_redraw_top)) {
        screen_copy_rect(g_screen, 0, 0, 0x140, 0x81);
        U8(g_mechlab_redraw_top) = 0;
    }
}

/* Show the robot `model` turning, from the frame that the one before had got to. Without one before, it starts at
   `frame`. */
void lab_select_robot(int32_t model, uint16_t frame) {
    ICOUNT(189);
    for (int16_t i = 0; i < 11; i++) {
        gptr b = BUTTON(U32(g_buttons), ROBOTS + i);
        if (U8(b + BTN_FLAGS) & 1) frame = U16(b + BTN_FRAME);
        U8(b + BTN_FLAGS) &= 0xFE;
    }
    if (!U8(g_mechlab_busy) && !U8(g_mechlab_busy + 1) && !U8(g_mechlab_busy + 2)) {
        gptr b = BUTTON(U32(g_buttons), ROBOTS + (int16_t)model);
        U16(b + BTN_FRAME) = frame;
        U8(b + BTN_FLAGS) |= 1;
    }
    U8(g_mechlab_button) = (uint8_t)model;
}

/* In the original the frame is what the caller has in SI. */
void mechlab_select_button(int32_t index) { lab_select_robot(index, (uint16_t)ESI); }

/* Free a pilot's rivals, photo and the ten attached buffers. */
void robot_free(gptr robot) {
    ICOUNT(81);
    if (U32(robot + PILOT_RIVALS) && U16(robot + PILOT_RIVAL_COUNT)) call_guest(w_free, U32(robot + PILOT_RIVALS), 0, 0, 0);
    U32(robot + PILOT_RIVALS) = 0;
    sprite_delete(robot + PILOT_PHOTO);
    for (uint32_t k = 0; k < 10; k++) {
        gptr slot = robot + 4 * k + 0x70;
        if (U32(slot)) call_guest(w_free, U32(slot), 0, 0, 0);
        U32(slot) = 0;
    }
}

/* Free everything a robot holds and zero it. */
gptr robot_clear(gptr robot) {
    ICOUNT(140);
    robot_free(robot);
    memset(mem + robot, 0, 0x1AC);
    return sprite_slot_clear(robot + PILOT_PHOTO) - 0x114;
}

/* Is there a file for this robot? */
uint32_t robot_has_file(uint32_t model) {
    ICOUNT(12);
    return (U32(g_robots_with_file) >> (model & 31)) & 1;
}

/* Can this robot be bought? */
uint32_t robot_is_sold(uint32_t model) {
    ICOUNT(12);
    return (U32(g_robots_sold) >> (model & 31)) & 1;
}

/* Empty a photo slot. */
void photo_slot_clear(gptr slot) {
    U32(slot) = 0;
    U8(slot + 0x94) = 0;
}

/* Read a robot (scrambled, 0x1AC bytes) and its ten attached blocks from file `fd`. */
void robot_load(gptr robot, uint32_t fd) {
    ICOUNT(100);
    robot_free(robot);
    call_guest(w_read, fd, robot, 0x1AC, 0);
    str_descramble(robot, 0x1AC);
    memset(mem + robot + 0x70, 0, 0x28);
    for (uint32_t k = 0; k < 10; k++) read_block(robot + 0x70 + 4 * k, fd);
    U32(robot + PILOT_RIVALS) = 0;
    U32(robot + PILOT_PHOTO) = 0;
}

/* Write a photo slot: whether it can be browsed to (+0x94), two flag bits of +0x96, 0x90 bytes with the three
   colours of the robot and, when it has one, its sprite. */
void photo_slot_write(gptr slot, int32_t fd_arg) {
    ICOUNT(49);
    uint32_t fd = (uint32_t)(int16_t)fd_arg;
    gptr tmp = stack_alloc(8);
    U32(tmp) = 0;
    U8(tmp + 4) = 0;
    call_guest(w_write, fd, slot + 0x94, 1, 0);
    U32(tmp) = (U16(slot + 0x96) >> 10) & 3;
    call_guest(w_write, fd, tmp, 2, 0);
    call_guest(w_write, fd, slot + 4, 0x90, 0);
    if (U32(slot)) U8(tmp + 4) = 1;
    call_guest(w_write, fd, tmp + 4, 1, 0);
    if (U8(tmp + 4)) record_write(U32(slot), (int32_t)fd);
    stack_free(8);
}

/* Load a pilot's robot colours: the pilot's palette (by the high byte of +0x1A) becomes the
   colour gradients, and robot palette entries 0..47 (48..95 for the second robot) get the
   gradients chosen for its three colour slots (+0x2C; 16 and up: the pilot's own colours at
   +0x118). Entry 0 stays black. */
void pilot_apply_colors(gptr pilot, uint32_t second_arg) {
    ICOUNT(540);
    uint32_t first = (uint16_t)second_arg ? 0x30 : 0;
    U8(g_replay_flags) |= 0x20;
    gmemcpy(g_color_gradients, g_pilot_palettes + (uint32_t)I8(pilot + PILOT_MODEL) * 0x300, 0x300);
    memset(mem + g_robot_palette + first * 3, 0, 0x90);
    for (uint32_t i = 0; i < 3; i++) {
        uint8_t c = U8(pilot + PILOT_COLORS + i);
        gptr src = c <= 15 ? g_color_gradients + c * 0x30u : pilot + 0x118 + i * 0x30;
        gmemcpy(g_robot_palette + (i * 16 + first) * 3, src, 0x30);
    }
    memset(mem + g_robot_palette, 0, 3);
    set_palette_range(g_screen, first, 0x30, g_robot_palette + first * 3);
}

/* Reset a robot record to an empty one: no rivals, no blocks, and the stats bitfields
   cleared (their unused high bits are kept). */
gptr robot_reset(gptr r) {
    ICOUNT(436);
    photo_slot_clear(r + PILOT_PHOTO);
    U8(r + 0xBD) &= 0xE1;
    U8(r + 0x9B) &= 0xC7;
    U8(r + 0x98) = 0;
    memset(mem + r + 0xA6, 0, 0x0B);
    memset(mem + r + 0x04, 0, 0x11);
    U32(r) = 1;
    memset(mem + r + 0x3C, 0, 0x1F);
    memset(mem + r + 0x5B, 0, 0x0D);
    memset(mem + r + 0x70, 0, 0x28);
    U16(r + 0xF4) = 0;
    U32(r + PILOT_MONEY) = 0;
    U8(r + PILOT_TOURNAMENT_FILE) = 0;
    U16(r + 0xE8) = 0;
    U16(r + 0xEA) = 0;
    U16(r + 0xEC) = 0;
    U16(r + PILOT_RIVAL_COUNT) = 0;
    U32(r + PILOT_OFFERS) = 0;
    U32(r + PILOT_RIVALS) = 0;
    U8(r + 0xB4) = 0;
    static const struct { uint16_t off, keep; } fields[] = {
        {0xBE, 0xF800}, {0xC0, 0xC000}, {0xC2, 0xC000}, {0x9E, 0xF800}, {0x1A, 0x0000},
        {0x16, 0x0000}, {0x9C, 0xC000}, {0x18, 0x0000}, {0x1C, 0x8000}, {0x1E, 0x8000},
        {0x9A, 0xF800}, {0x20, 0xC000}, {0xA0, 0xF000}, {0xA2, 0xFE00}, {0xA4, 0xF000},
        {0xBA, 0xC000}, {0xBC, 0xFE00}, {0xB6, 0xFC00}, {0xB8, 0xF000},
    };
    for (unsigned k = 0; k < sizeof fields / sizeof fields[0]; k++) U16(r + fields[k].off) &= fields[k].keep;
    U8(r + 0x22) &= 0x80;
    U8(r + 0xB2) &= 0xFD;
    return r;
}

/* Show palette entries [first, first + count) moved `level`/63 of the way from the robot
   palette towards entry `target` (level 63: unchanged), via g_palette_faded. */
void palette_fade_toward(uint32_t level_arg, uint32_t target_arg, uint32_t first_arg, uint32_t count_arg) {
    ICOUNT(236);
    int32_t level = (int8_t)level_arg;
    uint8_t target = (uint8_t)target_arg, first = (uint8_t)first_arg, count = (uint8_t)count_arg;
    gmemcpy(g_palette_faded, g_robot_palette, 0x300);
    if (level != 63)
        for (int16_t i = first; i < first + count; i++) {
            ICOUNT(85);
            for (uint32_t c = 0; c < 3; c++) {
                int32_t cur = U8(g_robot_palette + (uint32_t)i * 3 + c), ref = U8(g_robot_palette + target * 3u + c);
                int16_t v = (int16_t)(cur - (int16_t)((cur - ref) * level / 63));
                U8(g_palette_faded + (uint32_t)i * 3 + c) = (uint8_t)(v < 0 ? 0 : v > 63 ? 63 : v);
            }
        }
    wait_retrace();
    set_palette_range(g_screen, first, count, g_palette_faded + first * 3u);
}

/* For each colour 0..127, the colour 128..255 nearest to it in the robot palette (sum of the
   component differences) goes into g_blend_table. As in the original, a better match must beat
   the green and blue difference of the last one found. */
void blend_table_build(void) {
    ICOUNT(682342);
    for (int16_t i = 0; i < 128; i++) {
        int32_t best = 1000;
        for (int16_t j = 128; j < 256; j++) {
            gptr a = g_robot_palette + (uint32_t)i * 3, b = g_robot_palette + (uint32_t)j * 3;
            int32_t dg = abs(U8(a + 1) - U8(b + 1)) + abs(U8(a + 2) - U8(b + 2));
            if (abs(U8(a) - U8(b)) + dg >= best) continue;
            best = (int16_t)dg;
            U8(g_blend_table + (uint32_t)i) = (uint8_t)j;
        }
    }
}

/* Work out which of the 16 mech lab menu entries (g_mechlab_enabled) are available on the
   current screen (g_mechlab_screen), from the pilot's money and the robot's levels. */
void mechlab_update_enabled(void) {
    ICOUNT(94);
    gptr e = g_mechlab_enabled, p = U32(g_pilot1);
    int16_t screen = I16(g_mechlab_screen);
    int32_t money = I32(p + PILOT_MONEY);
    memset(mem + e, 0, 16);
    if (screen == SCREEN_DIFFICULTY) ICOUNT(26), memset(mem + e, 1, 16);
    if (screen == SCREEN_MANAGE) memset(mem + e, 1, 16);
    if (screen == SCREEN_MAIN) {
        ICOUNT(50);
        memset(mem + e, 1, 16);
        if (U8(g_pilot_missing)) {
            U8(e + 1) = U8(e + 8) = U8(e + 3) = U8(e + 4) = U8(e + 10) = U8(e + 2) = 0;
        } else {
            if (U8(p + PILOT_RANK) == 1) U8(e + 1) = 0;
            if (!U8(p + PILOT_TOURNAMENT_FILE))         /* in no tournament */
                U8(e + 1) = U8(e + 8) = U8(e + 4) = U8(e + 2) = U8(e + 3) = 0;
        }
    }
    if (screen == SCREEN_TRAINING) {                     /* the next level of each ability */
        for (int a = 0; a < ABILITIES; a++)
            if (training_price(ability(p, a)) <= money && ability(p, a) < HIGHEST_ABILITY) U8(e + 1 + (uint32_t)a) = 1;
        U8(e + 4) = 1;
        ICOUNT(49);
    }
    if (screen == SCREEN_SCROLL) {
        ICOUNT(28);
        memset(mem + e, 1, 16);
        if (U8(g_lab_cant_select)) U8(e + 1) = 0;
    }
    if (screen != SCREEN_ROBOT) return;
    ICOUNT(U8(g_lab_buying) ? 75 : 20);
    for (int u = 0; u < UPGRADES; u++) {
        bool can = U8(g_lab_buying) ? upgrade_cost(u) <= money && upgrade_level(p, u) < upgrade_limit(u) : upgrade_level(p, u);
        if (can) U8(e + upgrades[u].entry) = 1;
    }
    if (U32(p + PILOT_OFFERS)) U8(e + 10) = 1;
    if (paint_has_button() && paint_offers(p)) U8(e + PAINT) = 1;
    U8(e + 11) = 1;
}

/* ---- fades between the mech lab's screens -------------------------------------------------
   Colours 0x40..0x61 are the bottom panel's. */

/* Fade the bottom panel out, to colour 0xA8. */
void mechlab_panel_fade_out(void) {
    ICOUNT(16 + 16 * 15);
    for (int32_t level = 0; level < 64; level += 4) {
        U16(g_lab_cursor_stays) = 1;
        paint_fade_photos(level);
        lab_frame(0);
        mechlab_present();
        palette_fade_toward((uint32_t)level, 0xA8, 0x40, 0x22);
    }
    paint_photos_gone();
}

/* Fade the bottom panel back in. */
void mechlab_panel_fade_in(void) {
    ICOUNT(15 + 16 * 15);
    for (int32_t level = 64; level > 0; level -= 4) {
        palette_fade_toward((uint32_t)level, 0xA8, 0x40, 0x22);
        paint_fade_photos(level);
        lab_frame(0);
        mechlab_present();
    }
    mouse_drop();                                        /* clicks meant for the panel that was there before */
}

/* Fade the whole screen to black. */
void mechlab_fade_out(void) {
    ICOUNT(19 + 17 * 15);
    for (int32_t level = 0; level <= 64; level += 4) {
        U16(g_lab_cursor_stays) = 1;
        lab_frame(0);
        mechlab_present();
        palette_fade_toward((uint32_t)level, 0, 0, 0xFF);
    }
}

/* ---- the panel at the bottom of the screen ------------------------------------------------ */

/* Play the "pressed" animation of button `index`, showing the frame of `letter` (0 = 'A'). */
void mechlab_press_button(int32_t index, uint32_t letter) {
    ICOUNT(45);
    gptr script = stack_alloc(12), button = BUTTON(U32(g_buttons), (int16_t)index);
    gstrcpy(script, 0x80CB5 /* "A5" */);
    U8(script) = (uint8_t)(letter + 'A');
    anim_set_script(button + BTN_X, script);
    U8(button + BTN_FLAGS) |= 1;
    U16(button + BTN_FRAME) = 0;
    U16(g_lab_label_frames) = 6;
    stack_free(12);
}

/* Shade the menu entries 1..count that can't be chosen; their pictures are in button `button`. */
void mechlab_draw_disabled(int32_t button, int32_t count) {
    ICOUNT(18);
    U16(g_draw_flags) = 0;
    for (int16_t i = 0; i < (int16_t)count; i++) {
        ICOUNT(6);
        if (U8(g_mechlab_enabled + 1 + (uint32_t)i)) continue;
        ICOUNT(16);
        sprite_draw_with(LAB_SPRITE((int16_t)button, i), 0, 0, 0x48F94 /* disabled_shade */, 0);
    }
}

/* Centre message `id` on x, `width` characters wide. */
static void draw_label(int32_t x, int32_t y, int32_t id, uint32_t width, uint32_t lines) {
    gptr text = lang_string(id);
    text_draw_wrapped(U32(g_font), x, y, text, 0x46, 0xFF, width, lines, 6, 0);
}

/* The same for a text of our own. */
static void draw_own_label(int32_t x, int32_t y, const char *text) {
    strcpy(gstr(g_text_buffer), text);
    text_draw_wrapped(U32(g_font), x, y, g_text_buffer, 0x46, 0xFF, 12, 2, 6, 0);
}

/* The same for a message with the word for a part of the robot in it. */
static void draw_part_label(int32_t x, int32_t y, int32_t id, uint32_t part) {
    gptr word = part_word(part);
    call_guest_cdecl(w_sprintf, 3, g_text_buffer, lang_string(id), word);
    text_draw_wrapped(U32(g_font), x, y, g_text_buffer, 0x46, 0xFF, 12, 2, 6, 0);
}

/* The texts on the buttons of the current screen's panel. */
void mechlab_draw_labels(void) {
    ICOUNT(50);
    robot_load_limits(pilot_model(U32(g_pilot1)));
    switch (I16(g_mechlab_screen)) {
    case SCREEN_MAIN:
        ICOUNT(142);
        draw_label(0x5F, 0x98, 0x1C6, 30, 2);
        draw_label(0x48, 0xA5, 0x1C4, 12, 2);
        draw_label(0x79, 0xA5, 0x1C5, 12, 2);
        draw_label(0xCD, 0x98, 0x1CC, 12, 2);
        draw_label(0xAE, 0xAB, 0x1CA, 12, 2);
        draw_label(0xD7, 0xAB, 0x1CB, 12, 2);
        draw_label(0x112, 0xA9, 0x1C7, 12, 2);
        if (FIXED) draw_own_label(0x112, 0xB9, "MANAGE");
        else draw_label(0x112, 0xB9, 0x1C8, 12, 2);
        draw_label(0x112, 0x99, 0x1C9, 12, 2);
        draw_label(0x1D, I16(g_lab_quit_y), 0x1DC, 12, 8);
        break;
    case SCREEN_ROBOT:
        ICOUNT(151);
        draw_label(0x1D, I16(g_lab_quit_y), 0x1DB, 12, 8);
        draw_part_label(0xAF, 0x96, 0x1D3, 1);
        draw_part_label(0x69, 0x96, 0x1D5, 1);
        draw_part_label(0xAF, 0xA8, 0x1D7, 2);
        draw_part_label(0x69, 0xA8, 0x1D9, 2);
        draw_label(0x3E, 0xB5, 0x1CD, 12, 2);
        draw_label(0x69, 0xBB, 0x1CF, 12, 2);
        draw_label(0xA0, 0xBB, 0x1D1, 12, 2);
        break;
    case SCREEN_MANAGE: {
        const struct manage_entry *rename = &manage_entries[MANAGE_RENAME], *delete = &manage_entries[MANAGE_DELETE];
        draw_label(0x1D, I16(g_lab_quit_y), 0x1DB, 12, 8);
        draw_own_label(0x112 + rename->dx, 0xA9 + rename->dy, "RENAME");
        draw_label(0x112 + delete->dx, 0xB9 + delete->dy, 0x1C8, 12, 2);
        break;
    }
    case SCREEN_TRAINING:
        ICOUNT(61);
        draw_label(0x1D, I16(g_lab_quit_y), 0x1DB, 12, 8);
        draw_label(0x44, 0x98, 0x1C1, 12, 2);
        draw_label(0x75, 0x98, 0x1C2, 12, 2);
        draw_label(0xA6, 0x98, 0x1C3, 12, 2);
        break;
    case SCREEN_QUESTION:
        ICOUNT(28);
        draw_label(0x72, 0xB4, 0xE6, 12, 2);
        draw_label(0xCD, 0xB4, 0xE5, 12, 2);
        break;
    case SCREEN_SCROLL:
        ICOUNT(14);
        draw_label(0xA1, 0xB4, 0xE0, 12, 2);
        break;
    case SCREEN_DIFFICULTY:
        ICOUNT(56);
        draw_label(0x35, 0xAC, 0x1BD, 20, 4);
        draw_label(0x7C, 0xAC, 0x1BE, 20, 4);
        draw_label(0xC3, 0xAC, 0x1BF, 20, 4);
        draw_label(0x10A, 0xAC, 0x1C0, 20, 4);
        break;
    }
}

/* Centre the text in g_message_buffer vertically on y + 3. */
static void draw_panel_message(int32_t y) {
    int32_t height = (int16_t)text_wrapped_height(U32(g_font), 0xA0, y, g_message_buffer, 0x46, 0xFF, 45, 8, 6, 0);
    text_draw_wrapped(U32(g_font), 0xA0, y - height / 2 - 3, g_message_buffer, 0x60, 0xFF, 45, 8, 6, 0);
}

/* The buttons of the MANAGE menu: those of the main menu, on an empty panel. */
static void draw_manage_buttons(void) {
    enum { WIDTH = 64, HEIGHT = 56 };
    static uint8_t pictures[MANAGE_ENTRIES + 1][HEIGHT][WIDTH];
    sprite_draw(LAB_SPRITE(PANELS, SCREEN_MAIN), 0, 0);
    for (int pass = 0; pass < 2; pass++) {               /* take them, then put them back elsewhere */
        for (int i = 1; i <= MANAGE_ENTRIES; i++) {
            const struct manage_entry *e = &manage_entries[i];
            gptr s = LAB_SPRITE(ENTRIES_MAIN, e->like - 1);
            int32_t width = I16(s + SPRITE_WIDTH), height = I16(s + SPRITE_HEIGHT);
            if (width > WIDTH) width = WIDTH;
            if (height > HEIGHT) height = HEIGHT;
            for (int32_t y = 0; y < height; y++) {
                gptr row = U32(g_frame_buffer) + (uint32_t)((I16(s + SPRITE_Y) + y) * 320 + I16(s + SPRITE_X));
                if (!pass) memcpy(pictures[i][y], mem + row, (size_t)width);
                else memcpy(mem + row + e->dy * 320 + e->dx, pictures[i][y], (size_t)width);
            }
        }
        if (!pass) sprite_draw(LAB_SPRITE(BACKGROUNDS, 0), 0, 0);
    }
}

/* Draw the panel of the current screen: its background, the disabled entries, the texts. */
void mechlab_draw_panel(void) {
    ICOUNT(54);
    int16_t screen = I16(g_mechlab_screen);
    frame_restore(U32(g_buttons));
    sprite_draw(LAB_SPRITE(BACKGROUNDS, 0), 0, 0);
    mechlab_update_enabled();
    switch (screen) {
    case SCREEN_MAIN:
        ICOUNT(9);
        sprite_draw(LAB_SPRITE(PANELS, screen), 0, 0);
        mechlab_draw_disabled(ENTRIES_MAIN, 10);
        mechlab_draw_labels();
        break;
    case SCREEN_QUESTION:
        ICOUNT(37);
        sprite_draw(LAB_SPRITE(PANELS, screen), 0, 0);
        mechlab_draw_labels();
        draw_panel_message(0xA4);
        break;
    case SCREEN_SCROLL:
        ICOUNT(46);
        sprite_draw(LAB_SPRITE(PANELS, screen), 0, 0);
        mechlab_draw_disabled(ENTRIES_SCROLL, 3);
        mechlab_draw_labels();
        draw_panel_message(0xA4);
        break;
    case SCREEN_DIFFICULTY:
        ICOUNT(45);
        sprite_draw(LAB_SPRITE(PANELS, screen), 0, 0);
        mechlab_draw_disabled(ENTRIES_DIFFICULTY, 4);
        mechlab_draw_labels();
        draw_panel_message(0xA0);
        break;
    case SCREEN_ROBOT:
        ICOUNT(19);
        sprite_draw(LAB_SPRITE(PANELS, screen), 0, 0);
        sprite_draw(LAB_SPRITE(KITS, U8(g_robot_limits)), 0, 0);
        if (paint_has_button()) paint_draw_button();
        mechlab_draw_disabled(ENTRIES_ROBOT, 11);
        mechlab_draw_labels();
        if (paint_has_button()) paint_draw_label();
        break;
    case SCREEN_TRAINING:
        ICOUNT(9);
        sprite_draw(LAB_SPRITE(PANELS, screen), 0, 0);
        mechlab_draw_disabled(ENTRIES_TRAINING, 4);
        mechlab_draw_labels();
        break;
    case SCREEN_MANAGE:
        draw_manage_buttons();
        mechlab_draw_labels();
        break;
    case SCREEN_PAINT: paint_draw_offers(U32(g_pilot1)); break;
    case SCREEN_SWATCHES: paint_draw_swatches(); break;
    case SCREEN_TRADE: {
        int16_t x = 0;
        ICOUNT(3 + 32 * 10);
        for (int16_t i = 0; i < 32; i++) {
            if (!(U32(U32(g_pilot1) + PILOT_OFFERS) & 1u << i)) continue;
            ICOUNT(15);
            sprite_draw(LAB_SPRITE(OFFERS, i), 0xA0 - U8(g_lab_offers) * 0x1D + x, 0x93);
            x += 0x3A;
        }
        break;
    }
    }
    frame_save(U32(g_buttons));
    U8(g_mechlab_redraw_bottom) = 1;
}

/* Draw one 3-row cell of a gauge, `width` pixels wide, lighter to the left. */
static void draw_gauge_cell(int32_t x, int32_t y, int32_t width, bool lit) {
    gptr p = U32(g_frame_buffer) + (uint32_t)(x + y * 320);
    for (int32_t i = 0; i < width; i++, p++) {
        bool left = i == 0, right = i == width - 1;
        U8(p) = lit ? (left ? 0xA7 : right ? 0xA5 : 0xA6) : (left ? 0xA3 : right ? 0xA1 : 0xA2);
        U8(p + 320) = lit ? (left ? 0xA5 : right ? 0xA3 : 0xA4) : (left ? 0xA2 : right ? 0xA0 : 0xA1);
        U8(p + 640) = lit ? (left ? 0xA3 : right ? 0xA1 : 0xA2) : (left ? 0xA1 : right ? 0xA0 : 0xA1);
    }
}

/* A gauge of `max` + 1 cells of 8 pixels, the first `value` lit. */
void gauge_draw(int32_t x, int32_t y, int32_t value, int32_t max) {
    ICOUNT(12);
    for (int16_t i = 0; i <= (int16_t)max; i++) {
        bool lit = i < (int16_t)value;
        ICOUNT(lit ? 226 : 210);
        draw_gauge_cell((int16_t)x + i * 8, (int16_t)y, 8, lit);
    }
}

/* A gauge of `count` cells of 3 pixels, the first `value` + 1 lit. */
void gauge_draw_small(int32_t x, int32_t y, int32_t value, int32_t count) {
    ICOUNT(14);
    for (int16_t i = 0; i < (int16_t)count; i++) {
        bool lit = i < (int16_t)(value + 1);
        ICOUNT(lit ? 91 : 85);
        draw_gauge_cell((int16_t)x + i * 3, (int16_t)y, 3, lit);
    }
}

/* ---- prices ------------------------------------------------------------------------------- */

/* What level `level` of an upgrade costs, from 0 on, for the pilot's robot. */
int32_t upgrade_price(gptr p, int u, uint32_t level) {
    enum { BY_MODEL = 0x81FE4, BY_LEVEL = 0x82010 };
    int32_t model = pilot_model(p) < 0 ? 0 : pilot_model(p);
    return (int32_t)(U32(BY_MODEL + (uint32_t)model * 4) * U32(BY_LEVEL + level * 4) * upgrades[u].weight);
}

/* Work out what the next level of each upgrade costs in g_upgrade_costs (when selling, 70% of
   the current level's price) and the worth of a pilot's robot (+0x104): 85% of all it has.
   Prices are a factor for the robot model times one for the level. The level factors run to 9;
   level 10 reads the model number behind the table, as in the original, and is never sold. */
void pilot_update_prices(gptr p) {
    ICOUNT(133);
    gptr tables = stack_alloc(0x58), by_model = tables, by_level = tables + 0x2C;
    gmemcpy(by_model, 0x81FE4, 11 * 4);
    gmemcpy(by_level, 0x82010, 10 * 4);
    int32_t model = I8(p + PILOT_MODEL);
    U32(tables + 0x54) = (p & 0xFFFF0000) | (uint16_t)model;
    if (model < 0) ICOUNT(2), model = 0;
    uint32_t factor = U32(by_model + (uint32_t)model * 4), offset = U8(g_lab_buying);
    if (!offset) ICOUNT(65);
    for (int k = 0; k < UPGRADES; k++) {
        uint32_t cost = factor * U32(by_level + (upgrade_level(p, k) + offset) * 4) * upgrades[k].weight;
        if (!offset) cost = (uint32_t)((int32_t)(cost * 70) / 100);
        U32(g_upgrade_costs + (uint32_t)k * 4) = cost;
    }
    uint32_t worth = 0;
    ICOUNT(25 * 50);
    for (uint32_t i = 0; i < 25; i++)
        for (int k = 0; k < UPGRADES; k++) {
            if (i > upgrade_level(p, k)) continue;
            ICOUNT(11);
            worth += factor * U32(by_level + i * 4) * upgrades[k].weight;
        }
    worth += U32(g_robot_prices + (uint32_t)model * 4);
    U32(p + PILOT_ROBOT_WORTH) = (uint32_t)((int32_t)(worth * 85) / 100);
    stack_free(0x58);
}

/* Take away the robots (bits of +0xFC) a pilot can't afford any more with the money and the worth
   of the current robot, as long as any are on offer. */
void pilot_drop_unaffordable(gptr p) {
    int32_t total = (int32_t)(U32(p + PILOT_MONEY) + U32(p + PILOT_ROBOT_WORTH));
    ICOUNT(20);
    if (!U8(g_lab_offers)) return;
    ICOUNT(7 + 32 * 6);
    pilot_update_prices(p);
    for (uint32_t i = 0; i < 32; i++) {
        if (total >= I32(g_robot_prices + i * 4)) continue;
        ICOUNT(6);
        if (!(U32(p + PILOT_OFFERS) & 1u << i)) continue;
        ICOUNT(7);
        U32(p + PILOT_OFFERS) ^= 1u << i;
        U8(g_lab_offers)--;
    }
}

/* ---- pilots' photos (PHOTOS.DAT) ----------------------------------------------------------
   The file holds the number of photos (16 bits), and from 0xC8 on the position of each. A photo
   is a part slot: its sprite, 0x90 bytes, the byte +0x94, and in the low 10 bits of +0x96 its
   number. */
#define PHOTO_NUMBER 0x96
#define PHOTO_SELECTABLE 0x94   /* byte: nonzero for the photos that can be browsed to */
#define PHOTO_FILE I16(g_photo_fd) /* handle, 0 or -1 when closed */
#define PHOTO_CACHE(i) (g_photo_cache + (uint32_t)(i) * 0x98)
#define PHOTOS_CACHED 5

/* Read a part slot written by photo_slot_write, replacing its sprite if the file has one. */
void photo_slot_read(gptr slot, int32_t fd_arg) {
    ICOUNT(42);
    uint32_t fd = (uint32_t)(int16_t)fd_arg;
    gptr tmp = stack_alloc(8);
    call_guest(w_read, fd, slot + 0x94, 1, 0);
    call_guest(w_read, fd, tmp, 2, 0);
    U16(slot + 0x96) = (uint16_t)((U16(slot + 0x96) & 0xF3FF) | (U8(tmp) & 3) << 10);
    call_guest(w_read, fd, slot + 4, 0x90, 0);
    call_guest(w_read, fd, tmp + 4, 1, 0);
    if (U8(tmp + 4)) {
        ICOUNT(19);
        if (U32(slot)) call_guest(w_operator_delete, sprite_free(U32(slot)), 0, 0, 0);
        gptr sprite = call_guest(w_operator_new, 0x10, 0, 0, 0);
        if (sprite) sprite = sprite_init(sprite);
        U32(slot) = sprite;
        if (!sprite) fatal_message(0xA7, 0x15A7, 0x80D97 /* "mechlab.cpp" */);
        record_read(U32(slot), (int32_t)fd);
    }
    stack_free(8);
}

/* Open the photo file unless it is open; `name`, `line` and `file` are for the error. */
static void photos_open(gptr name, uint32_t line, gptr file) {
    ICOUNT(6);
    if (PHOTO_FILE != 0 && PHOTO_FILE != -1) return;
    ICOUNT(13);
    U16(g_photo_fd) = (uint16_t)call_guest_cdecl(w_sopen, 2, g_photo_file, 0x200);
    if (PHOTO_FILE == -1) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), name);
        fatal_error(g_message_buffer, line, file);
    }
    call_guest(w_read, (uint32_t)PHOTO_FILE, g_photos, 2, 0);
}

/* Load photo `number` into a slot. */
static void photo_load(gptr slot, int32_t number) {
    gptr at = stack_alloc(4);
    sprite_delete(slot);
    call_guest(w_lseek, (uint32_t)PHOTO_FILE, 0xC8 + (uint32_t)number * 4, 0, 0);
    call_guest(w_read, (uint32_t)PHOTO_FILE, at, 4, 0);
    call_guest(w_lseek, (uint32_t)PHOTO_FILE, U32(at), 0, 0);
    photo_slot_read(slot, PHOTO_FILE);
    stack_free(4);
}

/* Reload the photo of a pilot's part slot by its number. */
void pilot_load_photo(gptr slot) {
    ICOUNT(31);
    photos_open(0x80D34 /* "PHOTOS.DAT" */, 0x1020, 0x80D3F /* "mechlab.cpp" */);
    photo_load(slot, U16(slot + PHOTO_NUMBER) & 0x3FF);
}

/* Draw photo `number` at (x, y), from a cache of the last five; the current one is left in
   g_photo. With `step` 1 (forward) or another value (back), look from there for the next photo that
   can be browsed to. Returns the number of the one shown. A number of -1 empties the cache and
   closes the file; all arguments 0 only empties it. */
int16_t photo_draw(int32_t x_arg, int32_t y_arg, int32_t number_arg, uint32_t step_arg) {
    int16_t x = (int16_t)x_arg, y = (int16_t)y_arg, number = (int16_t)number_arg;
    uint8_t step = (uint8_t)step_arg;
    ICOUNT(19);
    if (!(U8(0x90A9A) & 1)) {                            /* first call: construct the cache */
        ICOUNT(9);
        U8(0x90A9A) |= 1;
        call_guest(w_array_construct, PHOTO_CACHE(0), PHOTOS_CACHED, 0x49260, 0);
        call_guest(w_register_destructor, 0x81DF0, 0, 0, 0);
    }
    if (number == -1 || (!x && !y && !number && !step)) {
        ICOUNT(79);
        for (uint32_t i = 0; i < PHOTOS_CACHED; i++) sprite_delete(PHOTO_CACHE(i));
        if (number != -1) return 0;
        if (PHOTO_FILE) call_guest(w_close, (uint32_t)PHOTO_FILE, 0, 0, 0);
        U16(g_photo_fd) = 0xFFFF;
        return 0;
    }
    photos_open(0x80D1D /* "PHOTOS.DAT" */, 0xFDF, 0x80D28 /* "mechlab.cpp" */);

    ICOUNT(41);
    int16_t i = 0;
    while (i < PHOTOS_CACHED) {
        ICOUNT(17);
        if ((U16(PHOTO_CACHE(i) + PHOTO_NUMBER) & 0x3FF) == number && U32(PHOTO_CACHE(i))) break;
        i++;
    }
    bool cached = i < PHOTOS_CACHED;
    if (!cached) i = I16(g_photo_next);
    gptr slot = PHOTO_CACHE(i);
    for (;; cached = false) {
        if (!cached) {
            ICOUNT(38);
            photo_load(slot, number);
            U16(slot + PHOTO_NUMBER) = (uint16_t)((U16(slot + PHOTO_NUMBER) & 0xFC00) | (number & 0x3FF));
        }
        if (!step || U8(slot + PHOTO_SELECTABLE)) break;
        ICOUNT(18);
        number += step == 1 ? 1 : -1;
        if (number >= I16(g_photos)) number = 0;
        if (number < 0) number = (int16_t)(U16(g_photos) - 1);
    }
    if (++I16(g_photo_next) >= PHOTOS_CACHED) U16(g_photo_next) = 0;
    if (U32(slot)) sprite_draw(U32(slot), x, y);
    U32(g_photo) = slot;
    return number;
}

/* Draw the sprite of a part slot, if it has one. */
void photo_slot_draw(gptr slot, int32_t x, int32_t y) {
    ICOUNT(10);
    if (U32(slot)) sprite_draw(U32(slot), (int16_t)x, (int16_t)y);
}

/* ---- pilot files ---------------------------------------------------------------------------- */

#define PILOT_SIZE 0x1AC
#define RIVAL_SIZE 0x44
#define PATH_SIZE 0xA0          /* the game's folder (at most 127 characters) and the file name */

static uint32_t rivals_size(gptr p) { return (uint32_t)(I16(p + PILOT_RIVAL_COUNT) * RIVAL_SIZE); }

/* The path of file `name` in the game's folder. */
static void data_path(gptr path, gptr name) {
    gstrcpy(path, g_data_path);
    gstrcpy(path + (uint32_t)strlen(gstr(path)), name);
    ICOUNT(40 + 5 * (int32_t)strlen(gstr(path)));
}

/* Load the parts of pilot `p` from its file, whose record has been read; `line` and `file` are for
   the error when there is no memory. */
static void pilot_load_rivals(gptr p, uint32_t fd, int32_t line, gptr file) {
    ICOUNT(45);
    uint32_t size = rivals_size(p);
    U32(p + PILOT_RIVALS) = mem_alloc(size);
    if (!U32(p + PILOT_RIVALS)) fatal_message(0xA7, line, file);
    call_guest(w_read, fd, U32(p + PILOT_RIVALS), size, 0);
    str_descramble(U32(p + PILOT_RIVALS), size);
}

/* The photo at the end of a pilot's file. Behind it are the colours bought (paint.c). */
static void pilot_read_photo(gptr p, uint32_t fd) {
    U32(p + PILOT_PHOTO) = 0;
    photo_slot_read(p + PILOT_PHOTO, (int32_t)fd);
}

/* Free the parts, buffers and photo of pilot `p` and read its record, parts and photo. */
static void pilot_read(gptr p, uint32_t fd, int32_t line, gptr file) {
    if (U32(p + PILOT_RIVALS)) call_guest(w_free, U32(p + PILOT_RIVALS), 0, 0, 0);
    U32(p + PILOT_RIVALS) = 0;
    sprite_delete(p + PILOT_PHOTO);
    robot_load(p, fd);
    pilot_load_rivals(p, fd, line, file);
    pilot_rank_rivals(p);
    pilot_read_photo(p, fd);
    if (FIXED && p == U32(g_pilot1)) paint_read(p, (int32_t)fd);
    call_guest(w_close, fd, 0, 0, 0);
}

/* From now on photos come from the file the pilot's record names. */
static void photos_use(gptr p) {
    ICOUNT(20);
    gstrcpy(g_photo_file, p + PILOT_PHOTO_FILE);
    photo_draw(0, 0, -1, 0);
}

/* What to call a pilot comes with the photo. */
void pilot_take_pronouns(gptr p) {
    ICOUNT(13);
    U16(p + PILOT_RANKING) = (uint16_t)((U16(p + PILOT_RANKING) & 0xF9FF) | (U16(p + PILOT_PHOTO_NUMBER) >> 10 & 3) << 9);
}

/* Load the pilot saved in file `name` of the game's folder: the record, its ten buffers, parts
   and photo. Returns 0, or -1 if the file can't be opened. */
int32_t pilot_load(gptr p, gptr name) {
    gptr path = stack_alloc(PATH_SIZE);
    data_path(path, name);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
    stack_free(PATH_SIZE);
    if (fd == -1) return -1;
    ICOUNT(20);
    pilot_read(p, (uint32_t)fd, 0xF3F, 0x80D05 /* "mechlab.cpp" */);
    if (!U8(g_pilot_keep_photos)) {
        photos_use(p);
        U8(g_pilot_keep_photos) = 0;
    }
    return 0;
}

/* The same for the pilot called `name`, noting in g_pilot_missing whether there is a file. */
int32_t pilot_load_named(gptr p, gptr name) {
    ICOUNT(45);
    gptr path = stack_alloc(PATH_SIZE);
    data_path(path, pilot_filename(p, name));
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
    stack_free(PATH_SIZE);
    U8(g_pilot_missing) = fd == -1;
    if (fd == -1) return -1;
    pilot_read(p, (uint32_t)fd, 0xF16, 0x80CF9 /* "mechlab.cpp" */);
    pilot_take_pronouns(p);
    photos_use(p);
    return 0;
}

/* Bring the parts and photo of pilot `p` back to what its file holds. The record stays as it is. */
void pilot_restore_rivals(gptr p) {
    ICOUNT(75);
    gptr path = stack_alloc(PATH_SIZE), saved = stack_alloc(PILOT_SIZE);
    robot_reset(saved);
    data_path(path, pilot_filename(p, p + 4));
    robot_free(p);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
    if (fd != -1) {
        robot_load(saved, (uint32_t)fd);                 /* only to get past the record */
        pilot_load_rivals(p, (uint32_t)fd, 0xF6C, 0x80D11 /* "mechlab.cpp" */);
        pilot_read_photo(p, (uint32_t)fd);
        call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    }
    robot_clear(saved);
    stack_free(PILOT_SIZE);
    stack_free(PATH_SIZE);
}

/* Write a robot record (scrambled) and its ten buffers, as robot_load reads them. */
void robot_save(gptr robot, uint32_t fd) {
    ICOUNT(80);
    str_scramble(robot, PILOT_SIZE);
    call_guest(w_write, fd, robot, PILOT_SIZE, 0);
    str_descramble(robot, PILOT_SIZE);
    for (uint32_t k = 0; k < 10; k++) write_string(U32(robot + 0x70 + 4 * k), fd);
}

/* Save a pilot in its file, NAME.CHR in the game's folder, and note its name in the settings as the
   last one used. If the file can't be made there is a message, unless the pilot had none before
   either. */
void pilot_save(gptr p) {
    ICOUNT(10);
    if (!U32(p + PILOT_RIVALS)) return;
    ICOUNT(130);
    gptr path = stack_alloc(PATH_SIZE);
    U32(p) = 1;
    data_path(path, pilot_filename(p, p + 4));
    gstrcpy(g_last_pilot, p + 4);
    str_upper(path);
    uint32_t fd = (uint32_t)(int16_t)call_guest_cdecl(w_sopen, 3, path, 0x221, 0x180);
    call_guest(w_lseek, fd, 0, 0, 0);
    if (fd == 0xFFFFFFFF && !U8(g_pilot_missing) && U8(p + 4)) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0x9D), path);
        text_box_show(g_message_buffer, 0x28, 0x3C, 0x118, 0x64);
    }
    robot_save(p, fd);
    uint32_t size = rivals_size(p);
    str_scramble(U32(p + PILOT_RIVALS), size);
    call_guest(w_write, fd, U32(p + PILOT_RIVALS), size, 0);
    str_descramble(U32(p + PILOT_RIVALS), size);
    if (U32(p + PILOT_PHOTO)) photo_slot_write(p + PILOT_PHOTO, (int32_t)fd);
    if (FIXED && U32(p + PILOT_PHOTO) && p == U32(g_pilot1)) paint_write(p, (int32_t)fd);
    call_guest(w_close, fd, 0, 0, 0);
    stack_free(PATH_SIZE);
}

/* ---- robots for sale ---------------------------------------------------------------------------- */

/* Choose up to five random robots to offer a pilot (bits of +0xFC, their number in g_lab_offers), out of
   those the money and the worth of the present robot are enough for, without its own model. */
void pilot_make_offers(gptr p) {
    enum { OFFERS = 5 };
    ICOUNT(45 + 32 * 6);
    int32_t money = (int32_t)(U32(p + PILOT_MONEY) + U32(p + PILOT_ROBOT_WORTH));
    U32(p + PILOT_OFFERS) = 0;
    U8(g_lab_offers) = 0;
    pilot_update_prices(p);
    uint32_t possible = 0;
    int32_t count = 0;
    for (uint32_t i = 0; i < 32; i++) {
        if (money < I32(g_robot_prices + i * 4)) continue;
        ICOUNT(3);
        if (!robot_is_sold(i) || (int32_t)i == I16(p + 0x1A) >> 8) continue;
        ICOUNT(12);
        possible ^= 1u << i;
        count++;
    }
    for (int32_t left = count < OFFERS ? count : OFFERS; left;) {
        ICOUNT(11);
        uint32_t i = random_below(32);
        if (!((uint32_t)(int32_t)(int16_t)possible & 1u << i)) continue;     /* 16 bits, as in the original */
        ICOUNT(12);
        U32(p + PILOT_OFFERS) |= 1u << i;
        U8(g_lab_offers)++;
        possible ^= 1u << i;
        left--;
    }
}

/* ---- the mech lab as a whole -------------------------------------------------------------------- */

/* Set up the mech lab: both robots and an empty arena with the lab's screen. */
void mechlab_start(void) {
    wait_let_go();
    loading_begin();
    ICOUNT(75);
    if (U32(g_player1)) call_guest(w_operator_delete, har_free(U32(g_player1)), 0, 0, 0);
    if (U32(g_player2)) call_guest(w_operator_delete, har_free(U32(g_player2)), 0, 0, 0);
    for (uint32_t second = 0; second < 2; second++) {
        gptr har = call_guest(w_operator_new, 0xA294, 0, 0, 0);
        U32(second ? g_player2 : g_player1) = har ? har_init(har, second) : 0;
    }
    if (!U32(g_player1) || !U32(g_player2)) fatal_message(0xA7, 0x307, 0x80C98 /* "mechlab.cpp" */);
    U32(U32(g_player1) + 0x48) = 30;
    arena_start(0, 0);
    U8(U32(g_controls) + 0x415) = 0;
    palette_set_brightness(g_screen, 0, 0, 0xFF);
    backdrop_load(0x80CA4 /* "mechlab.bk" */);
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    draw_list_draw(U32(g_anim_table), 0);
    frame_restore(U32(g_buttons));
    anim_table_new_frame(U32(g_anim_table));
    U8(U32(g_controls) + 0x414) = 0;
    U32(g_fight_wait) = 0;
    lab_show_pilot(U32(g_pilot1));
    mechlab_draw_panel();
    palette_build_luminance(g_screen);
    bios_keys_drop();
    loading_end();
}

/* ---- C++ constructors and destructors --------------------------------------------------------------- */

void lab_robot_init(void) {
    ICOUNT(9);
    call_guest(w_register_static, 0x81DE4, 0, 0, 0);
    robot_reset(g_lab_robot);
    U32(0x81DEC) = 1;
}
void lab_robot_exit(void) {}
void photo_cache_exit(gptr cache) { call_guest(w_array_destroy, cache, 5, 0x49260, 0); }
void photo_array_exit(gptr array) { call_guest(w_array_destroy, array, 300, 0x397F0, 0); }
