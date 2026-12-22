/* melee.cpp - the robot and pilot selection screens, rewritten from the recompiled code (in progress). */
#include "guest.h"

/* Remember the selections made (copied into the options). */
void melee_store_choices(void) {
    ICOUNT(5);
    U8(g_melee_saved) = U8(g_melee_choice_a);
    U8(g_melee_saved + 1) = U8(g_melee_choice_b);
}

/* Reset the selection screen's state. */
void melee_reset(void) {
    ICOUNT(13);
    U16(g_melee_state) = 0;
    U16(g_melee_state + 2) = 5;
    U16(g_melee_state + 4) = 5;
    U32(g_menu_strings + 560) = 0;
    U32(g_menu_strings + 564) = 0;
}

/* Opponents in the list: 10 with the extra one unlocked, otherwise 9. */
static uint32_t melee_opponent_count(void) { return U8(g_melee_extra) ? 10 : 9; }

/* How many opponents are not yet beaten (g_melee_beaten) - or all of them when the player's
   second pilot is at the last one. */
uint32_t melee_opponents_left(void) {
    ICOUNT(117);
    uint32_t n = melee_opponent_count(), left = 0;
    for (int16_t i = 0; (uint32_t)(int32_t)i < n; i++)
        if (!U8(g_melee_beaten + i)) left++;
    return U8(U32(g_pilot2) + 0x98) == n ? n : left;
}

/* 1 if any opponent is beaten, 11 if only the one after the list is, else 0. */
uint32_t melee_any_beaten(void) {
    ICOUNT(13);
    uint32_t n = melee_opponent_count();
    for (int16_t i = 0; (uint32_t)(int32_t)i < n; i++) {
        ICOUNT(8);
        if (U8(g_melee_beaten + i)) return 1;
    }
    return U8(g_melee_beaten + n) ? 11 : 0;
}

/* Upper-case a name in place (two copies in the original). */
void melee_name_upper(gptr s) { str_upper(s); }
void scores_name_upper(gptr s) { str_upper(s); }

/* After a robot's move reaches its last frames, switch its state to 7 - or 6 when the other
   robot's +0x1F1 is 4 - and remember the move. */
void har_update_move_state(gptr har, gptr other) {
    ICOUNT(24);
    gptr af = U32(har + 0xF8);
    gptr move = af + U8(af + 0x4C) * 0x230u;
    uint32_t frame = U32(af + 0x98);
    if (frame < U32(move + 0xB88) && (int32_t)(frame + 2) >= I32(move + 0xB8C)) {
        U8(har + 0x3C) = (U8(har + 0x3C) & 0x0F) | 0x70;
        if (U8(other + 0x1F1) == 4) U8(har + 0x3C) = (U8(har + 0x3C) & 0x0F) | 0x60;
    }
    U32(har + 0x908) = U8(af + 0x4C);
}

/* Brighten portrait `index` (a 59 x 39 box at g_portrait_pos[index]) by moving colours 0..47
   up by 48 - only on screen variant 1.
   Once both players of a two-player match have chosen, the game draws the screen with no choice, -1,
   and calls this too. That box ends 13 rows below the frame buffer: the original changed whatever
   memory came next, often the screen's own buttons, which could crash the game later. */
void melee_highlight_portrait(int32_t index_arg) {
    int32_t index = (int16_t)index_arg;
    ICOUNT(20);
    if (U8(g_melee_screen_kind) != 1) return;
    ICOUNT(59 * (6 + 39 * 21));
    gptr pos = g_portrait_pos + 4 * (uint32_t)index;
    for (int32_t x = 1; x < 60; x++)
        for (int32_t y = 1; y < 40; y++) {
            uint32_t offset = (uint32_t)(I16(pos) + x) + (uint32_t)(I16(pos + 2) + y) * 320;
            gptr p = U32(g_frame_buffer) + offset;
            if (offset < 64000 && U8(p) < 48) U8(p) += 48;
        }
}

/* A copy of `name` in g_text_buffer with each word capitalised and the rest lower case. */
gptr name_title_case(gptr name) {
    strcpy(gstr(g_text_buffer), gstr(name));
    int16_t len = (int16_t)strlen(gstr(name));
    ICOUNT(31 + 19 * len);
    for (int16_t i = 0; i < len; i++) {
        int8_t c = I8(g_text_buffer + i);
        if (i == 0 || U8(g_text_buffer + i - 1) == ' ') {
            if (c >= 'a' && c <= 'z') U8(g_text_buffer + i) = (uint8_t)(c - 0x20);
        } else if (c >= 'A' && c <= 'Z')
            U8(g_text_buffer + i) = (uint8_t)(c + 0x20);
    }
    return g_text_buffer;
}

/* Start a tournament: nobody beaten yet, and a shuffled opponent order (with the extra
   opponent: 0..11; otherwise 0,0,0,1,1,1,2,2,2,3 and slot 10 empty). */
void melee_shuffle_opponents(void) {
    ICOUNT(2700);
    uint32_t n;
    memset(mem + g_melee_beaten, 1, 11);
    if (U8(g_melee_extra)) {
        for (int16_t i = 0; i < 12; i++) U8(g_melee_order + i) = (uint8_t)i;
        n = 10;
    } else {
        for (int16_t i = 0; i < 11; i++) U8(g_melee_order + i) = (uint8_t)(i / 3);
        U8(g_melee_beaten + 10) = 0;
        U8(g_melee_order + 10) = 0;
        n = 9;
    }
    for (int16_t i = 0; i < 150; i++) {
        int16_t a = (int16_t)random_below(n), b = (int16_t)random_below(n);
        uint8_t t = U8(g_melee_order + a);
        U8(g_melee_order + a) = U8(g_melee_order + b);
        U8(g_melee_order + b) = t;
    }
}

/* Prepare one robot for a network game: copy stat bits 5..9 of +0x1E to bits 10..14, name it
   after its robot type (message 0x15 + type) or the network player's name, and give it its
   pilot's colours. */
static void net_robot_init(gptr r, gptr name, gptr pilot) {
    U16(r + 0xF4) = 0;
    U16(r + 0x1E) = (U16(r + 0x1E) & 0x83FF) | (((U16(r + 0x1E) >> 5) & 0x1F) << 10);
    gptr robot_name = lang_string((int16_t)(U8(r + 0x98) + 0x15));
    ICOUNT(55 + 5 * (int32_t)strlen(gstr(robot_name)));
    gstrcpy(r + 4, robot_name);
    if (name) {
        ICOUNT(5 * (int32_t)strlen(gstr(name)));
        gstrcpy(r + 4, name);
    }
    U8(r + 0x2C) = U8(pilot + 0x2C);
    U8(r + 0x2D) = U8(pilot + 0x2D);
    U8(r + 0x2E) = U8(pilot + 0x2E);
}

/* Prepare both robots for a network game; their upgrades (+0xA6, 11 bytes) are cleared, or
   set to the level chosen in bits 3..4 of g_options2. */
void net_robots_init(gptr r1, gptr r2) {
    net_robot_init(r1, U32(g_net_sync + 20), U32(g_pilot1));
    net_robot_init(r2, U32(g_net_sync + 56), U32(g_pilot2));
    uint8_t level = 0;
    if ((U8(g_options2) & 0x18) && U8(g_net_mode) == 1) level = (U16(g_options2) >> 3) & 3;
    memset(mem + r1 + 0xA6, level, 11);
    memset(mem + r2 + 0xA6, level, 11);
}

/* Brightness of something that has been pulsing since `start` (in ticks): 0..31 and back in 128
   ticks. */
static int32_t pulse_level(int32_t now, uint32_t start) {
    int32_t t = (now - (int32_t)start) & 0x7F;
    ICOUNT(t < 64 ? 14 : 17);
    return (t < 64 ? t : 127 - t) >> 1;
}

/* Pulse the melee screen's colours: 0xF6 and 0xF7 for the first and second player unless they have
   chosen (0x847C2, 0x847C4), and 0xF8. */
void melee_pulse_colors(void) {
    ICOUNT(18);
    int32_t now = get_ticks();
    if (U8(0x90E08)) return;
    ICOUNT(40);
    U8(g_replay_flags) &= 0xFB;
    int32_t first = pulse_level(now, U16(0x90E2C));
    palette_tint(g_screen, 0, 0, 0, U16(0x847C2) ? 0 : first, 0xF6, 1, 0);
    int32_t second = pulse_level(now, U16(0x90E30));
    palette_tint(g_screen, 0, 0, 0, U16(0x847C4) ? 0 : second, 0xF7, 1, 0);
    palette_tint(g_screen, 0, 0, 0, pulse_level(now, U16(0x90E2C)), 0xF8, 1, 0);
}

/* ---- before and after a fight ------------------------------------------------------------------ */

/* Draw the next frame of the screen that shows both pilots, with the text of g_message_buffer in a
   box at the bottom. */
void vs_frame_draw(void) {
    ICOUNT(68);
    U8(g_screen_busy) |= 1;
    uint32_t step = call_guest(ticks_since_last_frame, g_screen, 10, 0, 0);
    U16(g_vs_time) += (uint16_t)step;
    scene_draw(U16(g_vs_time), step);
    U8(g_screen_busy) &= 0xFE;
    gptr font = U32(g_font);
    int32_t height = (int16_t)text_wrapped_height(font, 0xA0, 0xAA, g_message_buffer, 0xCF, 0xFF, 0x20, 9, 9, 0);
    draw_bevel_box(0x14, 0x83, 0x12C, 0xBA);
    text_draw_wrapped8(font, 0xA0, (int16_t)(0xA0 - height / 2), g_message_buffer, 0xCF, 0xFF, 0x20, 9, 0);
}

/* Ask whether to continue after a lost fight. */
int32_t vs_continue_box(void) {
    ICOUNT(18);
    return yes_no_box(0x50, 0x4B, 0xF0, 0x7D, lang_string(0xD6), 1, 1, 0x1E5E8 /* vs_frame_draw */);
}

/* Draw the picture of a pilot, with the rank in the tournament below, in column `column` of the
   ranking. `player` 1 or 2 are the players' pilots, others (0) come from the photo file. */
void pilot_card_draw(gptr template, int32_t column, uint32_t player_arg) {
    enum { WIDTH = 0x3E };
    ICOUNT(75);
    uint32_t player = (uint8_t)player_arg, color = player == 1 ? 0xA7 : 0xA5;
    int32_t x = column * WIDTH;
    U16(g_clip) = (uint16_t)(x + 6);
    U16(g_clip + 4) = (uint16_t)(x + 0x42);
    U16(g_clip + 2) = 4;
    U16(g_clip + 6) = 0x3B;
    if (player == 1) part_slot_draw(U32(g_pilot1) + 0x114, (int16_t)x, 9);
    else if (player == 2) part_slot_draw(U32(g_pilot2) + 0x114, (int16_t)x, 9);
    else photo_draw((int16_t)x, 9, U8(template + 0x24), 0);
    uint32_t rank = U8(template + 0x16);
    gptr text;
    if (rank) {
        text = g_text_buffer;
        call_guest_cdecl(w_sprintf, 3, text, lang_string(0x23A), rank);
    } else {
        text = lang_string(0x23B);
    }
    text_draw_wrapped(U32(g_font), (int16_t)(x + 0x24), 0x3B, text, color, 0xFF, 15, 3, 6, 0);
    U16(g_clip) = 0;
    U16(g_clip + 4) = 320;
    U16(g_clip + 2) = 0;
    U16(g_clip + 6) = 200;
}
