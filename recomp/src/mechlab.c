/* mechlab.cpp - the robot customisation screens, rewritten from the recompiled code (in progress). */
#include <stdlib.h>

#include "guest.h"

#define ROBOT_PRICES 0x81D2C    /* int32 per model */

/* Show the mech lab screen: the bottom area while a dialog is open, otherwise the frame plus
   whichever areas were marked as changed. */
void mechlab_present(void) {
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

/* Highlight menu button `index` of the mech lab (buttons 15..25 of the screen's button list),
   moving the highlight frame from the previously highlighted one. With nothing highlighted
   before, the frame comes from SI as it was on entry - kept from the original. */
void mechlab_select_button(int32_t index) {
    ICOUNT(189);
    gptr buttons = U32(g_buttons);
    uint16_t frame = (uint16_t)ESI;
    for (int16_t i = 0; i < 11; i++) {
        gptr b = buttons + (uint32_t)(i + 15) * 0x1F8;
        if (U8(b + 0x380) & 1) frame = U16(b + 0x374);
        U8(b + 0x380) &= 0xFE;
    }
    if (!U8(g_mechlab_busy) && !U8(g_mechlab_busy + 1) && !U8(g_mechlab_busy + 2)) {
        gptr b = buttons + (uint32_t)((int16_t)index + 15) * 0x1F8;
        U16(b + 0x374) = frame;
        U8(b + 0x380) |= 1;
    }
    U8(g_mechlab_button) = (uint8_t)index;
}

/* Number a robot's parts 1, 2, ... skipping the robot's own number. */
void robot_number_parts(gptr robot) {
    U8(robot + 0x9B) &= 0xF9;
    U8(robot + 0xB2) &= 0xFE;
    if (!U32(robot + 0x110)) return;
    ICOUNT(23);
    uint32_t number = 1;
    if (I16(robot + 0xF6) <= 0) return;
    for (int16_t i = 0;; i++) {
        ICOUNT(21);
        gptr part = U32(robot + 0x110) + (uint32_t)i * 0x44;
        if ((int32_t)(int16_t)number == (int32_t)(U16(robot + 0x1A) & 0xFF)) number++;
        U8(part + 0x16) = 0;
        U16(part + 0x16) |= (uint16_t)(number & 0xFF);
        number++;
        if ((int16_t)(i + 1) >= I16(robot + 0xF6)) return;
    }
}

/* Free a robot's parts, sprite and the ten attached buffers. */
void robot_free(gptr robot) {
    ICOUNT(81);
    if (U32(robot + 0x110) && U16(robot + 0xF6)) call_guest(w_free, U32(robot + 0x110), 0, 0, 0);
    U32(robot + 0x110) = 0;
    sprite_delete(robot + 0x114);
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
    return sprite_slot_clear(robot + 0x114) - 0x114;
}

/* Is mech lab flag `bit` set? */
uint32_t mechlab_flag(uint32_t bit) {
    ICOUNT(12);
    return (U32(g_mechlab_flags) >> (bit & 31)) & 1;
}

/* Worth of a pilot's training and robot upgrades plus a fiftieth of their money. The bit fields
   at +0x18..+0x1F hold the trained values. */
uint32_t pilot_value(gptr p) {
    ICOUNT(72);
    uint32_t w18 = U16(p + 0x18), w1a = U16(p + 0x1A), w1c = U16(p + 0x1C), w1e = U16(p + 0x1E);
    uint32_t v = 2 * ((w1c >> 7) & 0x7F) + 2 * (w1e & 0x7F) + 2 * (w1c & 0x7F);
    v += 8 * ((w18 >> 10) & 0x1F) + 8 * (w1a & 0x1F) + 8 * (w18 & 0x1F) + 8 * ((w18 >> 5) & 0x1F);
    v += 14 * ((w1a >> 5) & 0x1F) + 10 * ((w1a >> 10) & 0x1F);
    return U32(p + 0x20) / 50 + v;
}

/* pilot_value plus half of the two 16-bit values at +0x26 and +0x28. */
uint32_t pilot_value_total(gptr p) {
    ICOUNT(89);
    uint32_t w18 = U16(p + 0x18), w1a = U16(p + 0x1A), w1c = U16(p + 0x1C), w1e = U16(p + 0x1E);
    uint32_t v = 2 * ((w1c >> 7) & 0x7F) + 2 * (w1e & 0x7F) + 2 * (w1c & 0x7F);
    v += 8 * ((w18 >> 10) & 0x1F) + 8 * (w1a & 0x1F) + 8 * (w18 & 0x1F) + 8 * ((w18 >> 5) & 0x1F);
    v += 14 * ((w1a >> 5) & 0x1F) + 10 * ((w1a >> 10) & 0x1F);
    v += (uint32_t)(I16(p + 0x26) / 2) + (uint32_t)(I16(p + 0x28) / 2);
    return U32(p + 0x20) / 50 + v;
}

/* Is mech lab flag `bit` of the second flag word set? */
uint32_t mechlab_flag2(uint32_t bit) {
    ICOUNT(12);
    return (U32(g_mechlab_flags2) >> (bit & 31)) & 1;
}

/* Empty a part slot. */
void part_slot_clear(gptr slot) {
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
    U32(robot + 0x110) = 0;
    U32(robot + 0x114) = 0;
}

/* Write a part slot: its type byte (+0x94), two flag bits of +0x96, the 0x90-byte part data
   and, when it has one, its attached record. */
void part_slot_write(gptr slot, int32_t fd_arg) {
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
    gmemcpy(g_color_gradients, g_pilot_palettes + (uint32_t)I8(pilot + 0x1B) * 0x300, 0x300);
    memset(mem + g_robot_palette + first * 3, 0, 0x90);
    for (uint32_t i = 0; i < 3; i++) {
        uint8_t c = U8(pilot + 0x2C + i);
        gptr src = c <= 15 ? g_color_gradients + c * 0x30u : pilot + 0x118 + i * 0x30;
        gmemcpy(g_robot_palette + (i * 16 + first) * 3, src, 0x30);
    }
    memset(mem + g_robot_palette, 0, 3);
    set_palette_range(g_screen, first, 0x30, g_robot_palette + first * 3);
}

/* Reset a robot record to an empty one: no parts, no blocks, and the stats bitfields
   cleared (their unused high bits are kept). */
gptr robot_reset(gptr r) {
    ICOUNT(436);
    part_slot_clear(r + 0x114);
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
    U32(r + 0x28) = 0;
    U8(r + 0x2F) = 0;
    U16(r + 0xE8) = 0;
    U16(r + 0xEA) = 0;
    U16(r + 0xEC) = 0;
    U16(r + 0xF6) = 0;
    U32(r + 0xFC) = 0;
    U32(r + 0x110) = 0;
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

/* Fill a robot record from a pilot template (name at +0, stats bitfields at +0x16..+0x1E,
   colours at +0x30): name, stats, colours, money (+0x20) and two flags of +0x36. */
void robot_set_from_template(gptr t, gptr r) {
    ICOUNT(151 + 5 * strlen(gstr(t)));
    gstrcpy(r + 4, t);
    U16(r + 0xB2) = (U16(r + 0xB2) & 0xFFFD) | ((U16(t + 0x36) >> 2 & 1) << 1);
    U16(r + 0x1AA) = (U16(r + 0x1AA) & 0xFC00) | U8(t + 0x24);
    U16(r + 0x1C) = (U16(r + 0x1C) & 0x8000) | (U16(t + 0x18) & 0x7FFF);
    U16(r + 0x1E) = (U16(r + 0x1E) & 0x8000) | (U16(t + 0x1A) & 0x7FFF);
    U16(r + 0x22) = (U16(r + 0x22) & 0xFF80) | (U16(t + 0x1E) & 0x7F);
    U16(r + 0x20) = (U16(r + 0x20) & 0xC000) | (U16(t + 0x1C) & 0x3FFF);
    U16(r + 0x24) = U16(t + 0x26);
    U16(r + 0x26) = U16(t + 0x28);
    U32(r + 0x28) = U32(t + 0x2C);
    U16(r + 0x1A) = U16(t + 0x16);
    U16(r + 0x16) = U16(t + 0x12);
    U16(r + 0x18) = U16(t + 0x14);
    U8(r + 0x2C) = U8(t + 0x30);
    U8(r + 0x2D) = U8(t + 0x31);
    U8(r + 0x2E) = U8(t + 0x32);
    U16(r + 0x9E) = (U16(r + 0x9E) & 0xFEFF) | ((U16(t + 0x36) >> 1 & 1) << 8);
    U32(r + 0x100) = U32(t + 0x20);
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

/* A part's price: the price table entry (in tens of credits) for part `level`. */
static int32_t training_price(uint32_t level) { return U16(g_training_prices + 2 * level) * 10; }

/* Work out which of the 16 mech lab menu entries (g_mechlab_enabled) are available on the
   current screen (g_mechlab_screen), from the pilot's money and the robot's levels. */
void mechlab_update_enabled(void) {
    ICOUNT(94);
    gptr e = g_mechlab_enabled, p = U32(g_pilot1);
    int16_t screen = I16(g_mechlab_screen);
    int32_t money = I32(p + 0x28);
    memset(mem + e, 0, 16);
    if (screen == 6) ICOUNT(26), memset(mem + e, 1, 16);
    if (screen == 2) {                                   /* main menu */
        ICOUNT(50);
        memset(mem + e, 1, 16);
        if (U8(g_pilot_missing)) {
            U8(e + 1) = U8(e + 8) = U8(e + 3) = U8(e + 4) = U8(e + 10) = U8(e + 2) = 0;
        } else {
            if (U8(p + 0x1A) == 1) U8(e + 1) = 0;
            if (!U8(p + 0x2F))                           /* no robot name: nothing to change */
                U8(e + 1) = U8(e + 8) = U8(e + 4) = U8(e + 2) = U8(e + 3) = 0;
        }
    }
    if (screen == 1) {                                   /* training: the next level of each ability */
        uint32_t power = (U16(p + 0x20) >> 7) & 0x7F, agility = U8(p + 0x20) & 0x7F, endurance = U8(p + 0x22) & 0x7F;
        if (training_price(power) <= money && power < 24) U8(e + 1) = 1;
        if (training_price(agility) <= money && agility < 24) U8(e + 2) = 1;
        if (training_price(endurance) <= money && endurance < 24) U8(e + 3) = 1;
        U8(e + 4) = 1;
        ICOUNT(49);
    }
    if (screen == 4) {
        ICOUNT(28);
        memset(mem + e, 1, 16);
        if (U8(0x90AC5)) U8(e + 1) = 0;
    }
    if (screen != 0) return;
    uint16_t s1c = U16(p + 0x1C), s1e = U16(p + 0x1E);
    ICOUNT(U8(0x90ADB) ? 75 : 20);
    if (U8(0x90ADB)) {                                   /* upgrades affordable and below the cap */
        if (I32(g_upgrade_costs + 0x00) <= money && (uint32_t)(s1c >> 10 & 0x1F) < U8(g_ai_level + 5)) U8(e + 6) = 1;
        if (I32(g_upgrade_costs + 0x08) <= money && (uint32_t)(s1e & 0x1F) < U8(g_ai_level + 6)) U8(e + 7) = 1;
        if (I32(g_upgrade_costs + 0x04) <= money && (uint32_t)(s1c & 0x1F) < U8(g_ai_level + 4)) U8(e + 4) = 1;
        if (I32(g_upgrade_costs + 0x0C) <= money && (uint32_t)(s1c >> 5 & 0x1F) < U8(g_ai_level + 3)) U8(e + 5) = 1;
        if (I32(g_upgrade_costs + 0x10) <= money && (uint32_t)(s1e >> 5 & 0x1F) < U8(g_ai_level + 7)) U8(e + 8) = 1;
        if (I32(g_upgrade_costs + 0x14) <= money && (uint32_t)(s1e >> 10 & 0x1F) < U8(g_ai_level + 8)) U8(e + 9) = 1;
    } else {                                             /* downgrades: anything above 0 */
        if (s1c >> 10 & 0x1F) U8(e + 6) = 1;
        if (s1e & 0x1F) U8(e + 7) = 1;
        if (s1c & 0x1F) U8(e + 4) = 1;
        if (s1c >> 5 & 0x1F) U8(e + 5) = 1;
        if (s1e >> 5 & 0x1F) U8(e + 8) = 1;
        if (s1e >> 10 & 0x1F) U8(e + 9) = 1;
    }
    if (U32(p + 0xFC)) U8(e + 10) = 1;
    U8(e + 11) = 1;
}

/* ---- fades between the mech lab's screens -------------------------------------------------
   Colours 0x40..0x61 are the bottom panel's. */

/* Fade the bottom panel out, to colour 0xA8. */
void mechlab_panel_fade_out(void) {
    ICOUNT(16 + 16 * 15);
    for (int32_t level = 0; level < 64; level += 4) {
        U16(0x90B3E) = 1;
        call_guest(mechlab_draw, 0, 0, 0, 0);
        mechlab_present();
        palette_fade_toward((uint32_t)level, 0xA8, 0x40, 0x22);
    }
}

/* Fade the bottom panel back in. */
void mechlab_panel_fade_in(void) {
    ICOUNT(15 + 16 * 15);
    for (int32_t level = 64; level > 0; level -= 4) {
        palette_fade_toward((uint32_t)level, 0xA8, 0x40, 0x22);
        call_guest(mechlab_draw, 0, 0, 0, 0);
        mechlab_present();
    }
}

/* Fade the whole screen to black. */
void mechlab_fade_out(void) {
    ICOUNT(19 + 17 * 15);
    for (int32_t level = 0; level <= 64; level += 4) {
        U16(0x90B3E) = 1;
        call_guest(mechlab_draw, 0, 0, 0, 0);
        mechlab_present();
        palette_fade_toward((uint32_t)level, 0, 0, 0xFF);
    }
}

/* ---- the panel at the bottom of the screen ------------------------------------------------ */

#define LAB_BUTTON(i) (U32(g_buttons) + (uint32_t)(i) * 0x1F8)
#define LAB_SPRITE(i) (U32(g_buttons) + (uint32_t)(i) * 0x10)   /* sprites of the button animations */

/* Play the "pressed" animation of button `index`, showing the frame of `letter` (0 = 'A'). */
void mechlab_press_button(int32_t index, uint32_t letter) {
    ICOUNT(45);
    gptr script = stack_alloc(12), button = LAB_BUTTON((int16_t)index);
    gstrcpy(script, 0x80CB5 /* "A5" */);
    U8(script) = (uint8_t)(letter + 'A');
    anim_set_script(button + 0x18C, script);
    U8(button + 0x380) |= 1;
    U16(button + 0x374) = 0;
    U16(0x90AE8) = 6;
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
        sprite_draw_with(LAB_BUTTON((int16_t)button) + 0x18C + 0x0C + (uint32_t)i * 16, 0, 0, 0x48F94, 0);
    }
}

/* Centre message `id` on x, `width` characters wide. */
static void draw_label(int32_t x, int32_t y, int32_t id, uint32_t width, uint32_t lines) {
    gptr text = lang_string(id);
    text_draw_wrapped(U32(g_font), x, y, text, 0x46, 0xFF, width, lines, 6, 0);
}

/* The same for a message with the word for a level (g_ai_level + `which`) in it. */
static void draw_level_label(int32_t x, int32_t y, int32_t id, uint32_t which) {
    gptr level = lang_string(U8(g_ai_level + which) + 0x26F);
    call_guest_cdecl(w_sprintf, 3, g_text_buffer, lang_string(id), level);
    text_draw_wrapped(U32(g_font), x, y, g_text_buffer, 0x46, 0xFF, 12, 2, 6, 0);
}

/* The texts on the buttons of the current screen's panel. */
void mechlab_draw_labels(void) {
    ICOUNT(50);
    ai_load_level(I8(U32(g_pilot1) + 0x1B));
    switch (I16(g_mechlab_screen)) {
    case 2:                                              /* main menu */
        ICOUNT(142);
        draw_label(0x5F, 0x98, 0x1C6, 30, 2);
        draw_label(0x48, 0xA5, 0x1C4, 12, 2);
        draw_label(0x79, 0xA5, 0x1C5, 12, 2);
        draw_label(0xCD, 0x98, 0x1CC, 12, 2);
        draw_label(0xAE, 0xAB, 0x1CA, 12, 2);
        draw_label(0xD7, 0xAB, 0x1CB, 12, 2);
        draw_label(0x112, 0xA9, 0x1C7, 12, 2);
        draw_label(0x112, 0xB9, 0x1C8, 12, 2);
        draw_label(0x112, 0x99, 0x1C9, 12, 2);
        draw_label(0x1D, I16(0x81E00), 0x1DC, 12, 8);
        break;
    case 0:                                              /* training and robot upgrades */
        ICOUNT(151);
        draw_label(0x1D, I16(0x81E00), 0x1DB, 12, 8);
        draw_level_label(0xAF, 0x96, 0x1D3, 1);
        draw_level_label(0x69, 0x96, 0x1D5, 1);
        draw_level_label(0xAF, 0xA8, 0x1D7, 2);
        draw_level_label(0x69, 0xA8, 0x1D9, 2);
        draw_label(0x3E, 0xB5, 0x1CD, 12, 2);
        draw_label(0x69, 0xBB, 0x1CF, 12, 2);
        draw_label(0xA0, 0xBB, 0x1D1, 12, 2);
        break;
    case 1:
        ICOUNT(61);
        draw_label(0x1D, I16(0x81E00), 0x1DB, 12, 8);
        draw_label(0x44, 0x98, 0x1C1, 12, 2);
        draw_label(0x75, 0x98, 0x1C2, 12, 2);
        draw_label(0xA6, 0x98, 0x1C3, 12, 2);
        break;
    case 3:                                              /* yes or no */
        ICOUNT(28);
        draw_label(0x72, 0xB4, 0xE6, 12, 2);
        draw_label(0xCD, 0xB4, 0xE5, 12, 2);
        break;
    case 4:                                              /* a message to confirm */
        ICOUNT(14);
        draw_label(0xA1, 0xB4, 0xE0, 12, 2);
        break;
    case 6:                                              /* four choices */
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

/* Draw the panel of the current screen: its background, the disabled entries, the texts. */
void mechlab_draw_panel(void) {
    ICOUNT(54);
    int16_t screen = I16(g_mechlab_screen);
    frame_restore(U32(g_buttons));
    sprite_draw(U32(g_buttons) + 0x1D28, 0, 0);
    mechlab_update_enabled();
    switch (screen) {
    case 2:
        ICOUNT(9);
        sprite_draw(LAB_SPRITE(0x3B), 0, 0);
        mechlab_draw_disabled(8, 10);
        mechlab_draw_labels();
        break;
    case 3:
        ICOUNT(37);
        sprite_draw(LAB_SPRITE(0x3C), 0, 0);
        mechlab_draw_labels();
        draw_panel_message(0xA4);
        break;
    case 4:
        ICOUNT(46);
        sprite_draw(LAB_SPRITE(0x3D), 0, 0);
        mechlab_draw_disabled(7, 3);
        mechlab_draw_labels();
        draw_panel_message(0xA4);
        break;
    case 6:
        ICOUNT(45);
        sprite_draw(LAB_SPRITE(0x3F), 0, 0);
        mechlab_draw_disabled(2, 4);
        mechlab_draw_labels();
        draw_panel_message(0xA0);
        break;
    case 0:
        ICOUNT(19);
        sprite_draw(LAB_SPRITE(0x39), 0, 0);
        sprite_draw(U32(g_buttons) + 0xB70 + U8(g_ai_level) * 16u, 0, 0);
        mechlab_draw_disabled(3, 11);
        mechlab_draw_labels();
        break;
    case 1:
        ICOUNT(9);
        sprite_draw(LAB_SPRITE(0x3A), 0, 0);
        mechlab_draw_disabled(9, 4);
        mechlab_draw_labels();
        break;
    case 100: {                                          /* the robots on offer */
        int16_t x = 0;
        ICOUNT(3 + 32 * 10);
        for (int16_t i = 0; i < 32; i++) {
            if (!(U32(U32(g_pilot1) + 0xFC) & 1u << i)) continue;
            ICOUNT(15);
            sprite_draw(U32(g_buttons) + 0x1B30 + (uint32_t)i * 16, 0xA0 - U8(0x90ADC) * 0x1D + x, 0x93);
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

/* The six upgrades of a robot: where the level is kept (5 bits), its weight in the price and its
   place in g_upgrade_costs. */
static const struct { uint8_t field, shift, weight, cost; } upgrades[6] = {
    { 0x1C, 10, 2, 0 }, { 0x1C, 0, 2, 1 }, { 0x1E, 0, 2, 2 }, { 0x1C, 5, 2, 3 }, { 0x1E, 5, 5, 4 }, { 0x1E, 10, 3, 5 },
};

/* Work out what the next level of each upgrade costs in g_upgrade_costs (when selling, 70% of
   the current level's price) and the worth of a pilot's robot (+0x104): 85% of all it has.
   Prices are a factor for the robot model times one for the level. The level factors run to 9;
   level 10 reads the model number behind the table, as in the original, and is never sold. */
void pilot_update_prices(gptr p) {
    ICOUNT(133);
    gptr tables = stack_alloc(0x58), by_model = tables, by_level = tables + 0x2C;
    gmemcpy(by_model, 0x81FE4, 11 * 4);
    gmemcpy(by_level, 0x82010, 10 * 4);
    int32_t model = I8(p + 0x1B);
    U32(tables + 0x54) = (p & 0xFFFF0000) | (uint16_t)model;
    if (model < 0) ICOUNT(2), model = 0;
    uint32_t factor = U32(by_model + (uint32_t)model * 4), offset = U8(0x90ADB);
    if (!offset) ICOUNT(65);
    for (int k = 0; k < 6; k++) {
        uint32_t level = U16(p + upgrades[k].field) >> upgrades[k].shift & 0x1F;
        uint32_t cost = factor * U32(by_level + (level + offset) * 4) * upgrades[k].weight;
        if (!offset) cost = (uint32_t)((int32_t)(cost * 70) / 100);
        U32(g_upgrade_costs + (uint32_t)upgrades[k].cost * 4) = cost;
    }
    uint32_t worth = 0;
    ICOUNT(25 * 50);
    for (uint32_t i = 0; i < 25; i++)
        for (int k = 0; k < 6; k++) {
            if (i > (U16(p + upgrades[k].field) >> upgrades[k].shift & 0x1Fu)) continue;
            ICOUNT(11);
            worth += factor * U32(by_level + i * 4) * upgrades[k].weight;
        }
    worth += U32(ROBOT_PRICES + (uint32_t)model * 4);
    U32(p + 0x104) = (uint32_t)((int32_t)(worth * 85) / 100);
    stack_free(0x58);
}

/* Take away the robots (bits of +0xFC) a pilot can't afford any more with the money and the worth
   of the current robot, as long as any are on offer. */
void pilot_drop_unaffordable(gptr p) {
    int32_t total = (int32_t)(U32(p + 0x28) + U32(p + 0x104));
    ICOUNT(20);
    if (!U8(0x90ADC)) return;
    ICOUNT(7 + 32 * 6);
    pilot_update_prices(p);
    for (uint32_t i = 0; i < 32; i++) {
        if (total >= I32(ROBOT_PRICES + i * 4)) continue;
        ICOUNT(6);
        if (!(U32(p + 0xFC) & 1u << i)) continue;
        ICOUNT(7);
        U32(p + 0xFC) ^= 1u << i;
        U8(0x90ADC)--;
    }
}

/* ---- pilots' photos (PHOTOS.DAT) ----------------------------------------------------------
   The file holds the number of photos (16 bits), and from 0xC8 on the position of each. A photo
   is a part slot: its sprite, 0x90 bytes, the byte +0x94, and in the low 10 bits of +0x96 its
   number. */
#define PHOTO_NUMBER 0x96
#define PHOTO_SELECTABLE 0x94   /* byte: nonzero for the photos that can be browsed to */
#define PHOTO_FILE I16(0x90D98) /* handle, 0 or -1 when closed */
#define PHOTO_CACHE(i) (0x907A0 + (uint32_t)(i) * 0x98)
#define PHOTOS_CACHED 5

/* Read a part slot written by part_slot_write, replacing its sprite if the file has one. */
void part_slot_read(gptr slot, int32_t fd_arg) {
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
    U16(0x90D98) = (uint16_t)call_guest_cdecl(w_sopen, 2, 0x90AA8, 0x200);
    if (PHOTO_FILE == -1) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), name);
        call_guest(fatal_error, g_message_buffer, line, file, 0);
    }
    call_guest(w_read, (uint32_t)PHOTO_FILE, 0x90AD6, 2, 0);
}

/* Load photo `number` into a slot. */
static void photo_load(gptr slot, int32_t number) {
    gptr at = stack_alloc(4);
    sprite_delete(slot);
    call_guest(w_lseek, (uint32_t)PHOTO_FILE, 0xC8 + (uint32_t)number * 4, 0, 0);
    call_guest(w_read, (uint32_t)PHOTO_FILE, at, 4, 0);
    call_guest(w_lseek, (uint32_t)PHOTO_FILE, U32(at), 0, 0);
    part_slot_read(slot, PHOTO_FILE);
    stack_free(4);
}

/* Reload the photo of a pilot's part slot by its number. */
void pilot_load_photo(gptr slot) {
    ICOUNT(31);
    photos_open(0x80D34 /* "PHOTOS.DAT" */, 0x1020, 0x80D3F /* "mechlab.cpp" */);
    photo_load(slot, U16(slot + PHOTO_NUMBER) & 0x3FF);
}

/* Draw photo `number` at (x, y), from a cache of the last five; the current one is left in
   0x90AC8. With `step` 1 (forward) or another value (back), look from there for the next photo that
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
        U16(0x90D98) = 0xFFFF;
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
    if (!cached) i = I16(0x90A98);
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
        if (number >= I16(0x90AD6)) number = 0;
        if (number < 0) number = (int16_t)(U16(0x90AD6) - 1);
    }
    if (++I16(0x90A98) >= PHOTOS_CACHED) U16(0x90A98) = 0;
    if (U32(slot)) sprite_draw(U32(slot), x, y);
    U32(0x90AC8) = slot;
    return number;
}

/* Draw the sprite of a part slot, if it has one. */
void part_slot_draw(gptr slot, int32_t x, int32_t y) {
    ICOUNT(10);
    if (U32(slot)) sprite_draw(U32(slot), (int16_t)x, (int16_t)y);
}

/* ---- pilot files ---------------------------------------------------------------------------- */

#define PILOT_SIZE 0x1AC
#define PART_SIZE 0x44
#define PATH_SIZE 0xA0          /* the game's folder (at most 127 characters) and the file name */

static uint32_t parts_size(gptr p) { return (uint32_t)(I16(p + 0xF6) * PART_SIZE); }

/* The path of file `name` in the game's folder. */
static void data_path(gptr path, gptr name) {
    gstrcpy(path, g_data_path);
    gstrcpy(path + (uint32_t)strlen(gstr(path)), name);
    ICOUNT(40 + 5 * (int32_t)strlen(gstr(path)));
}

/* Load the parts of pilot `p` from its file, whose record has been read; `line` and `file` are for
   the error when there is no memory. */
static void pilot_load_parts(gptr p, uint32_t fd, int32_t line, gptr file) {
    ICOUNT(45);
    uint32_t size = parts_size(p);
    U32(p + 0x110) = mem_alloc(size);
    if (!U32(p + 0x110)) fatal_message(0xA7, line, file);
    call_guest(w_read, fd, U32(p + 0x110), size, 0);
    str_descramble(U32(p + 0x110), size);
}

/* The photo at the end of a pilot's file. */
static void pilot_read_photo(gptr p, uint32_t fd) {
    U32(p + 0x114) = 0;
    part_slot_read(p + 0x114, (int32_t)fd);
    call_guest(w_close, fd, 0, 0, 0);
}

/* Free the parts, buffers and photo of pilot `p` and read its record, parts and photo. */
static void pilot_read(gptr p, uint32_t fd, int32_t line, gptr file) {
    if (U32(p + 0x110)) call_guest(w_free, U32(p + 0x110), 0, 0, 0);
    U32(p + 0x110) = 0;
    sprite_delete(p + 0x114);
    robot_load(p, fd);
    pilot_load_parts(p, fd, line, file);
    robot_number_parts(p);
    pilot_read_photo(p, fd);
}

/* From now on photos come from the file the pilot's record names. */
static void photos_use(gptr p) {
    ICOUNT(20);
    gstrcpy(0x90AA8, p + 0x5B);
    photo_draw(0, 0, -1, 0);
}

/* A copy of two bits: the level of the opponents the pilot last chose. */
static void pilot_copy_level(gptr p) {
    ICOUNT(13);
    U16(p + 0x9E) = (uint16_t)((U16(p + 0x9E) & 0xF9FF) | (U16(p + 0x1AA) >> 10 & 3) << 9);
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
    if (!U8(0x90AD5)) {
        photos_use(p);
        U8(0x90AD5) = 0;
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
    pilot_copy_level(p);
    photos_use(p);
    return 0;
}

/* Bring the parts and photo of pilot `p` back to what its file holds. The record stays as it is. */
void pilot_restore_parts(gptr p) {
    ICOUNT(75);
    gptr path = stack_alloc(PATH_SIZE), saved = stack_alloc(PILOT_SIZE);
    robot_reset(saved);
    data_path(path, pilot_filename(p, p + 4));
    robot_free(p);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, path, 0x200);
    if (fd != -1) {
        robot_load(saved, (uint32_t)fd);                 /* only to get past the record */
        pilot_load_parts(p, (uint32_t)fd, 0xF6C, 0x80D11 /* "mechlab.cpp" */);
        pilot_read_photo(p, (uint32_t)fd);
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
    if (!U32(p + 0x110)) return;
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
    uint32_t size = parts_size(p);
    str_scramble(U32(p + 0x110), size);
    call_guest(w_write, fd, U32(p + 0x110), size, 0);
    str_descramble(U32(p + 0x110), size);
    if (U32(p + 0x114)) part_slot_write(p + 0x114, (int32_t)fd);
    call_guest(w_close, fd, 0, 0, 0);
    stack_free(PATH_SIZE);
}

/* ---- opponents -------------------------------------------------------------------------------- */

/* Fill a pilot template (0x37 bytes) from a pilot: the reverse of robot_set_from_template. A robot
   model of -1 means that the pilot buys one: a random one out of those on offer, of the first three
   without the full story, that the money is enough for. */
void robot_make_template(gptr t, gptr p) {
    ICOUNT(160 + 5 * strlen(gstr(p + 4)));
    gstrcpy(t, p + 4);
    U16(t + 0x36) = (uint16_t)((U16(t + 0x36) & 0xFFF9) | (U16(p + 0xB2) >> 1 & 1) << 2 | (U16(p + 0x9E) >> 8 & 1) << 1);
    U8(t + 0x24) = U8(p + 0x1AA);
    U16(t + 0x18) = (U16(t + 0x18) & 0x8000) | (U16(p + 0x1C) & 0x7FFF);
    U16(t + 0x1A) = (U16(t + 0x1A) & 0x8000) | (U16(p + 0x1E) & 0x7FFF);
    U16(t + 0x1E) = (U16(t + 0x1E) & 0xFF80) | (U16(p + 0x22) & 0x7F);
    U16(t + 0x1C) = (U16(t + 0x1C) & 0xC000) | (U16(p + 0x20) & 0x3FFF);
    U32(t + 0x2C) = U32(p + 0x28);
    U16(t + 0x16) = U16(p + 0x1A);
    U16(t + 0x12) = U16(p + 0x16);
    U16(t + 0x14) = U16(p + 0x18);
    U16(t + 0x26) = U16(p + 0x24);
    U16(t + 0x28) = U16(p + 0x26);
    U8(t + 0x30) = U8(p + 0x2C);
    U8(t + 0x31) = U8(p + 0x2D);
    U8(t + 0x32) = U8(p + 0x2E);
    U32(t + 0x20) = U32(p + 0x100);
    if (I8(t + 0x17) != -1) return;
    uint32_t model;
    do {
        ICOUNT(18);
        model = random_below(11);
        if (!U8(g_melee_extra)) model = random_below(3);
    } while (!mechlab_flag(model) || I32(t + 0x2C) < I32(ROBOT_PRICES + model * 4));
    U8(t + 0x17) = (uint8_t)model;
    U32(t + 0x2C) -= U32(ROBOT_PRICES + model * 4);
}

/* Load the opponent of template `t` from the tournament file of the first pilot (+0x2F) into `robot`.
   Returns 0, or -1 without the file. */
int32_t opponent_load(gptr t, gptr robot) {
    ICOUNT(90);
    int32_t fd = (int16_t)call_guest_cdecl(w_sopen, 2, U32(g_pilot1) + 0x2F, 0x200);
    robot_free(robot);
    if (fd == -1) return -1;
    gptr at = stack_alloc(4);
    call_guest(w_lseek, (uint32_t)fd, 0x12C + U16(t + 0x34) * 4u, 0, 0);
    call_guest(w_read, (uint32_t)fd, at, 4, 0);
    call_guest(w_lseek, (uint32_t)fd, U32(at), 0, 0);
    stack_free(4);
    robot_load(robot, (uint32_t)fd);
    robot_set_from_template(t, robot);
    pilot_load_photo(robot + 0x114);
    pilot_copy_level(robot);
    call_guest(w_close, (uint32_t)fd, 0, 0, 0);
    return 0;
}

/* ---- robots for sale ---------------------------------------------------------------------------- */

/* Choose up to five random robots to offer a pilot (bits of +0xFC, their number in 0x90ADC), out of
   those the money and the worth of the present robot are enough for, without its own model. */
void pilot_make_offers(gptr p) {
    enum { OFFERS = 5 };
    ICOUNT(45 + 32 * 6);
    int32_t money = (int32_t)(U32(p + 0x28) + U32(p + 0x104));
    U32(p + 0xFC) = 0;
    U8(0x90ADC) = 0;
    pilot_update_prices(p);
    uint32_t possible = 0;
    int32_t count = 0;
    for (uint32_t i = 0; i < 32; i++) {
        if (money < I32(ROBOT_PRICES + i * 4)) continue;
        ICOUNT(3);
        if (!mechlab_flag2(i) || (int32_t)i == I16(p + 0x1A) >> 8) continue;
        ICOUNT(12);
        possible ^= 1u << i;
        count++;
    }
    for (int32_t left = count < OFFERS ? count : OFFERS; left;) {
        ICOUNT(11);
        uint32_t i = random_below(32);
        if (!((uint32_t)(int32_t)(int16_t)possible & 1u << i)) continue;     /* 16 bits, as in the original */
        ICOUNT(12);
        U32(p + 0xFC) |= 1u << i;
        U8(0x90ADC)++;
        possible ^= 1u << i;
        left--;
    }
}

/* ---- the mech lab as a whole -------------------------------------------------------------------- */

/* Set up the mech lab: both robots and an empty arena with the lab's screen. */
void mechlab_start(void) {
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
    U32(0x8E4BC) = 0;
    call_guest(f_04404c, U32(g_pilot1), 0, 0, 0);
    mechlab_draw_panel();
    palette_build_luminance(g_screen);
    bios_keys_drop();
}

/* Ask a question (g_message_buffer) in the lab's bottom panel. Returns 1 for the left answer, which
   is selected first, 0 for the right one and -1 for Escape. An answer counts when the animation of
   its button has got to frame 7. */
int32_t mechlab_ask(void) {
    enum { LEFT = 1, RIGHT = 2, QUESTION = 3, ENTRIES = 0x90AF0, ENTRIES_SIZE = 0x40 };
    const gptr selected = 0x90AEC, cursor = 0x90B30, press = BUTTON(U32(g_buttons), 29) + BTN_FRAME;
    ICOUNT(75);
    gptr entries = stack_alloc(ENTRIES_SIZE);
    uint8_t before[ENTRIES_SIZE];
    uint16_t screen_before = U16(g_mechlab_screen), selected_before = U16(selected);
    gmemcpy(entries, 0x82078, ENTRIES_SIZE);
    memcpy(before, mem + ENTRIES, ENTRIES_SIZE);
    U16(0x90AE6) = 0;
    if (!U8(0x90AC0)) mechlab_panel_fade_out();
    U8(0x90AC0) = 0;
    U16(g_mechlab_screen) = QUESTION;
    U16(selected) = LEFT;
    mechlab_draw_panel();
    arena_update_hazards(U32(g_buttons));
    call_guest(f_03d850, entries, 0, 0, 0);
    U8(g_mechlab_redraw_bottom) = 1;
    mechlab_panel_fade_in();
    U16(0x90AE6) = 1;

    int32_t result = 0;
    uint16_t wait = 0;                                  /* frames without moves */
    bool there = false, done = false;                   /* the cursor has got to the selected answer */
    while (!done) {
        ICOUNT(75);
        mechlab_update_enabled();
        gptr place = ENTRIES + (uint32_t)I16(selected) * 4;
        bool now = U16(cursor) == U16(place) && U16(cursor + 2) == U16(place + 2);
        if (now && !there) wait = 4;
        there = now;
        int32_t key = (int16_t)menu_input_read(U32(g_controls), 0xFE), move = key;
        if (wait) wait--, move = 0;
        if (key == KEY_ESCAPE) {
            done = true;
            U16(0x90B36) = 0xFFFF;
            result = -1;
        }
        if (there && I16(selected) == LEFT) {
            if (move == KEY_RIGHT || move == KEY_PAGE_DOWN || move == KEY_PAGE_UP) U16(selected) = RIGHT;
        } else if (there && I16(selected) == RIGHT) {
            if (move == KEY_LEFT || move == KEY_END || move == KEY_HOME) U16(selected) = LEFT;
        }
        if (U8(U32(g_player1) + 0x38) & 1) {
            U16(press) = 3;
            wait = 5;
        }
        if (I16(press) == 7) {
            ICOUNT(20);
            if (I16(selected) == LEFT || I16(selected) == RIGHT) {
                result = I16(selected) == LEFT;
                mechlab_press_button(6, result ? 0 : 1);
                done = true;
            }
            U8(g_mechlab_redraw_info) = 1;
        }
        if (U16(0x9076C) != U16(selected)) {
            U16(0x9076C) = U16(selected);
            U8(g_mechlab_redraw_info) = 1;
        }
        U16(BUTTON(U32(g_buttons), 1) + BTN_FRAME) = U16(0x90B36);
        call_guest(mechlab_draw, 0, 0, 0, 0);
        mechlab_present();
    }
    mechlab_panel_fade_out();
    U16(g_mechlab_screen) = screen_before;
    U16(selected) = selected_before;
    memcpy(mem + ENTRIES, before, ENTRIES_SIZE);
    mechlab_draw_panel();
    stack_free(ENTRIES_SIZE);
    return result;
}
