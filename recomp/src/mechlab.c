/* mechlab.cpp - the robot customisation screens, rewritten from the recompiled code (in progress). */
#include <stdlib.h>

#include "guest.h"

#define SCREEN_PART_ANY U8(g_mechlab_busy) || U8(g_mechlab_busy + 1)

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
static int32_t part_price(uint32_t level) { return U16(g_part_prices + 2 * level) * 10; }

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
        if (U8(0x90AD4)) {
            U8(e + 1) = U8(e + 8) = U8(e + 3) = U8(e + 4) = U8(e + 10) = U8(e + 2) = 0;
        } else {
            if (U8(p + 0x1A) == 1) U8(e + 1) = 0;
            if (!U8(p + 0x2F))                           /* no robot name: nothing to change */
                U8(e + 1) = U8(e + 8) = U8(e + 4) = U8(e + 2) = U8(e + 3) = 0;
        }
    }
    if (screen == 1) {                                   /* buy parts: the next level of each */
        uint32_t arm = (U16(p + 0x20) >> 7) & 0x7F, leg = U8(p + 0x20) & 0x7F, body = U8(p + 0x22) & 0x7F;
        if (part_price(arm) <= money && arm < 24) U8(e + 1) = 1;
        if (part_price(leg) <= money && leg < 24) U8(e + 2) = 1;
        if (part_price(body) <= money && body < 24) U8(e + 3) = 1;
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
