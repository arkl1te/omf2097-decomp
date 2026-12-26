/* melee.cpp - what the screens for choosing a pilot and a robot show, and what the game's own pilots are like,
 * rewritten from the recompiled code. melee.c has the choosing itself.
 *
 * Both screens show ten portraits at the bottom, of which each player's cursor is on one, and the players'
 * pilots at the top. */
#include <stdio.h>
#include <stdlib.h>

#include "melee.h"
#include "painted.h"
#include "tags.h"

/* ---- the pilots ----------------------------------------------------------------------------------- */

/* What the game's own pilots are like: tables with an entry for each of the eleven. */
enum {
    TRAIT_ABILITIES = 0x821DC,  /* int8, 12 bytes per ability */
    TRAIT_LIKES = 0x82200,      /* int8, 12 bytes each: throws, special moves, jumping moves, low, middle and high ones, */
    TRAIT_LIKES_JUMPS = 0x82248,        /* and to jump and walk */
    TRAIT_LIKES_FORWARD = 0x82254,
    TRAIT_LIKES_BACK = 0x82260,
    TRAIT_SKILL = 0x8226C,      /* int8 */
    TRAIT_BLOCKS = 0x82278,
    TRAIT_9E = 0x82284,         /* int8: bits 9..10 of +0x9E */
    TRAIT_RECOVER = 0x82290,    /* float */
    TRAIT_WEAR = 0x822BC,
    TRAIT_MOOD = 0x822E8,       /* int16, 22 bytes for each of five moods */
    TRAIT_E8 = 0x90E34,         /* int16, always 0; not used, as the next two */
    TRAIT_EA = 0x82356,
    TRAIT_EC = 0x90E4A,
};

/* Give a pilot the traits of the one with its number. The computer's are better or worse with the difficulty,
   and better with each opponent the player has beaten. */
void melee_set_traits(gptr pilot, int32_t by_computer_arg) {
    ICOUNT(470);
    uint32_t n = U8(pilot + PILOT_NUMBER);
    int32_t abilities[ABILITIES];
    for (uint32_t i = 0; i < ABILITIES; i++) abilities[i] = I8(TRAIT_ABILITIES + 12 * i + n);
    if (!U8(g_melee_extra) && n == 9) abilities[POWER] = 15, abilities[AGILITY] = 11, abilities[ENDURANCE] = 15;

    static const uint8_t likes[6] = {0, 1, 2, 3, 5, 4};      /* the table has middle moves before high ones */
    for (uint32_t i = 0; i < 6; i++) I16(pilot + PILOT_LIKES + 2 * i) = I8(TRAIT_LIKES + 12 * likes[i] + n);
    I16(pilot + PILOT_LIKES_JUMPS) = (int16_t)(I8(TRAIT_LIKES_JUMPS + n) * 5);
    I16(pilot + PILOT_LIKES_FORWARD) = I8(TRAIT_LIKES_FORWARD + n);
    I16(pilot + PILOT_LIKES_BACK) = I8(TRAIT_LIKES_BACK + n);

    int32_t level = U8(g_cpu_level), beaten = (int16_t)melee_opponents_beaten();
    ICOUNT(117);                                         /* the original counts them twice */
    int32_t skill = (int16_t)(I8(TRAIT_SKILL + n) * (level + 1) / 2 + level * 14 + beaten * level / 2);
    int32_t blocks = (int16_t)(I8(TRAIT_BLOCKS + n) * (level + 1) / 3 + level * 17 + beaten * level / 2);

    U16(pilot + 0x9E) = (uint16_t)((U16(pilot + 0x9E) & 0xF9FF) | (U8(TRAIT_9E + n) & 3) << 9);
    U32(pilot + PILOT_RECOVER) = U32(TRAIT_RECOVER + 4 * n);
    U32(pilot + PILOT_WEAR) = U32(TRAIT_WEAR + 4 * n);
    uint32_t mood[5];
    for (uint32_t i = 0; i < 5; i++) mood[i] = U16(TRAIT_MOOD + 22 * i + 2 * n) & 0x7F;
    U16(pilot + PILOT_MOOD) = (uint16_t)((U16(pilot + PILOT_MOOD) & 0xF80F) | mood[0] << 4);
    U16(pilot + PILOT_MOOD + 2) = (uint16_t)((U16(pilot + PILOT_MOOD + 2) & 0xC000) | mood[2] << 7 | mood[1]);
    U16(pilot + PILOT_MOOD + 4) = (uint16_t)((U16(pilot + PILOT_MOOD + 4) & 0xC000) | mood[4] << 7 | mood[3]);
    U32(pilot + 0xC4) = 0;
    U16(pilot + 0xE8) = U16(TRAIT_E8 + 2 * n);
    U16(pilot + 0xEA) = U16(TRAIT_EA + 2 * n);
    U16(pilot + 0xEC) = U16(TRAIT_EC + 2 * n);

    int32_t less = 0;                                    /* what the abilities lose; the best levels add to them */
    gptr throws = pilot + PILOT_LIKES, specials = pilot + PILOT_LIKES + 2, forward = pilot + PILOT_LIKES_FORWARD;
    if ((int16_t)by_computer_arg) switch (level) {
    case 0:
        skill /= 3, blocks /= 3, less = 5;
        U16(throws) -= 140, U16(specials) -= 140;
        U16(pilot + PILOT_MOOD) &= 0xF80F, U16(pilot + PILOT_MOOD + 2) &= 0xC000, U16(pilot + PILOT_MOOD + 4) &= 0xC000;
        break;
    case 1: skill = skill * 2 / 3, blocks = blocks * 2 / 3, less = 2; break;
    case 4:
        skill = skill * 3 / 2, blocks = blocks * 3 / 2, less = -2;
        U16(throws) += 20, U16(specials) += 10, U16(forward) += 20;
        break;
    case 5:
        skill = skill * 2 + 20, blocks = blocks * 2 + 20, less = -4;
        U16(throws) += 20, U16(specials) += 10, U16(forward) += 20;
        break;
    case 6:
        skill = skill * 3 + 40, blocks = blocks * 3 + 40, less = -7;
        U16(throws) += 30, U16(specials) += 20, U16(forward) += 40;
        break;
    }
    for (int i = 0; i < ABILITIES; i++) {
        int32_t value = abilities[i] & 0x7F;
        ability_set(pilot, i, value > less ? (uint32_t)(value - less) : 0);
    }
    U16(pilot + PILOT_SKILL) = (uint16_t)((int16_t)skill < 1 ? 1 : skill);
    U16(pilot + PILOT_BLOCKS) = (uint16_t)((int16_t)blocks < 1 ? 1 : blocks);
}

/* Give a pilot's robot the colours the pilot likes. */
void set_own_colors(gptr pilot) {
    for (uint32_t i = 0; i < 3; i++) U8(pilot + PILOT_COLORS + i) = U8(g_pilot_colors + 3u * U8(pilot + PILOT_NUMBER) + i);
}

/* ---- parts of the screens ------------------------------------------------------------------------- */

static void text_append(gptr text, gptr more) { gstrcpy(text + (uint32_t)strlen(gstr(text)), more); }

/* Fill `n` bytes; the cost is that of the C library's memset. */
static void row_fill(gptr row, uint8_t color, uint32_t n) {
    ICOUNT(48 + n / 2);
    gmemset(row, color, n);
}

/* A bar filled to `percent`; a selected one has other colours. The last column and row aren't filled. */
void stat_bar_draw(int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg, int32_t percent_arg, uint32_t selected_arg) {
    enum { LIGHT = 0xA7, EMPTY = 0xA2, DARK = 0xA3, FILL = 0xA5 };
    int32_t x0 = (int16_t)x0_arg, y0 = (int16_t)y0_arg, x1 = (int16_t)x1_arg, y1 = (int16_t)y1_arg, percent = (int16_t)percent_arg;
    uint32_t selected = (uint8_t)selected_arg;
    int32_t width = (int16_t)(x1 - x0);
    uint32_t filled = percent < 0 ? 0 : (uint16_t)(width * percent / 100);
    ICOUNT(50);
    screen_rect(g_screen, (uint32_t)x0, (uint32_t)y0, (uint32_t)x1, (uint32_t)y1, 2 * selected + EMPTY);
    gptr frame = U32(g_frame_buffer);
    for (int32_t y = y0; y < y1; y++) {
        ICOUNT(y == y0 ? 18 : 24);
        row_fill(frame + (uint32_t)(y * 320 + x0), (uint8_t)(y == y0 ? LIGHT : y == y1 - 1 ? selected + DARK : 2 * selected + FILL), filled);
    }
    if (!filled) return;
    for (int32_t y = y0; y < y1; y++) {
        ICOUNT(26);
        gptr row = frame + (uint32_t)(y * 320);
        U8(row + (uint32_t)(x1 - 1 - (width - (int32_t)filled))) = (uint8_t)(selected + DARK);
        U8(row + (uint32_t)x0) = LIGHT;
    }
}

/* Draw `text` in capitals, each line centred on x, from y on: at most `lines` lines of `width` characters,
   `line_height` rows apart. */
void text_draw_wrapped_shadowed(int32_t x_arg, int32_t y, gptr text, uint32_t unused1, uint32_t unused2, uint32_t width_arg,
                                uint32_t lines_arg, uint32_t line_height_arg, uint32_t unused3) {
    enum { COPY = 90, SIZE = 0x10C };
    (void)unused3;
    int32_t x = (int16_t)x_arg, width = (uint8_t)width_arg, lines = (uint8_t)lines_arg, line_height = (uint8_t)line_height_arg;
    gptr font = U32(g_font), line_text = stack_alloc(SIZE), next = stack_alloc(4);
    ICOUNT(22);
    melee_name_upper(text);
    for (int32_t line = 0; line < lines; line++, text = U32(next)) {
        ICOUNT(30);
        int32_t length = (int16_t)text_line_break(font, text, next, (uint32_t)width);
        if (length == -1) {                              /* after the end: a line of spaces */
            ICOUNT(36);
            U8(line_text) = 0;
            str_pad(font, line_text, width);
            draw_text_shadowed(line_text, x, (int16_t)(y + line * 6), (uint8_t)unused1, (uint8_t)unused2);
            break;
        }
        ICOUNT(200);
        gmemcpy(line_text, text, COPY);
        U8(line_text + COPY) = 0;
        if ((int32_t)strlen(gstr(line_text)) > length) {
            if (line == lines - 1) {                     /* the rest doesn't fit: cut it off, in the text itself too */
                length = width - 2;
                U8(text + (uint32_t)width - 1) = 0;
                U8(line_text + (uint32_t)width - 1) = 0;
            } else {
                U8(line_text + (uint32_t)length) = 0;
            }
        }
        str_pad(font, line_text, width);
        str_pad(font, line_text, length);
        str_remove_newlines(line_text, length);
        int32_t half = 3 * (int32_t)strlen(gstr(line_text));
        draw_text_shadowed(line_text, (int16_t)(x - half), (int16_t)(y + line * line_height), (uint8_t)unused1, (uint8_t)unused2);
    }
    stack_free(4);
    stack_free(SIZE);
}

static gptr portrait_pixel(int32_t index, int32_t x, int32_t y) {
    return U32(g_frame_buffer) + (uint32_t)((portrait_y(index) + y) * 320 + portrait_x(index) + x);
}

/* A robot that no cursor is on is drawn in dark colours, one that the shareware version doesn't have in even
   darker ones. */
void melee_dim_portrait(int32_t index_arg) {
    enum { DIM = 0xD0, NOT_AVAILABLE = 0xB0 };
    int32_t index = (int16_t)index_arg;
    ICOUNT(24);
    if (SCREEN_KIND != ROBOTS) return;
    bool available = U8(g_melee_extra) || index < FREE_ROBOTS;
    for (int32_t x = 0; x < PORTRAIT_WIDTH; x++) {
        ICOUNT(10 + 21 * PORTRAIT_HEIGHT);
        for (int32_t y = 0; y < PORTRAIT_HEIGHT; y++) {
            gptr p = portrait_pixel(index, x, y);
            uint8_t color = U8(p);
            if (color >= 96) continue;
            ICOUNT(available ? 12 : 10);
            U8(p) = (uint8_t)(available ? (color & 15) / 2 + DIM : (color & 15) / 4 + NOT_AVAILABLE);
        }
    }
}

/* What the shareware version doesn't have of the robots is drawn in the second player's colours. */
static void mark_not_available(void) {
    if (U8(g_melee_extra)) return;
    for (int32_t i = FREE_ROBOTS; i < PORTRAITS; i++)
        for (int32_t x = 0; x < PORTRAIT_WIDTH; x++) {
            ICOUNT(10 + 21 * PORTRAIT_HEIGHT);
            for (int32_t y = 0; y < PORTRAIT_HEIGHT; y++) {
                gptr p = portrait_pixel(i, x, y);
                if (U8(p) < 48) ICOUNT(4), U8(p) += 48;
            }
        }
}

/* Work out what the robots' colours become behind a translucent box: the closest of colours 96..252 to a dark blue. */
void melee_shade_table_build(void) {
    enum { FIRST = 96, LAST = 252 };
    ICOUNT(20);
    for (uint32_t color = 1; color < FIRST; color++) {
        ICOUNT(35);
        gptr picture = g_robot_palette + 3 * (color + 0xA0);       /* of the pilots, as in melee_show_screen */
        int32_t blue = (int16_t)(SCREEN_KIND == PILOTS ? (U8(picture) + U8(picture + 1) + U8(picture + 2)) >> 3 : 2 * (color & 15));
        int32_t best = 1000;
        for (uint32_t i = FIRST; i <= LAST; i++) {
            gptr rgb = g_robot_palette + 3 * i;
            int32_t distance = U8(rgb) + U8(rgb + 1) + abs(U8(rgb + 2) - blue);
            ICOUNT(37);
            if (distance > best) continue;
            ICOUNT(30);
            best = distance;
            U8(g_box_shades + color) = (uint8_t)i;
        }
    }
}

/* Brighten portrait `index` (a 59 x 39 box at g_portrait_pos[index]) by moving colours 0..47
   up by 48 - only on screen variant 1.
   Once both players of a two-player match have chosen, the game draws the screen with no choice, -1,
   and calls this too. That box ends 13 rows below the frame buffer: the original changed whatever
   memory came next, often the screen's own buttons, which could crash the game later. */
void melee_highlight_portrait(int32_t index_arg) {
    int32_t index = (int16_t)index_arg;
    ICOUNT(20);
    if (SCREEN_KIND != 1) return;
    ICOUNT(59 * (6 + 39 * 21));
    gptr pos = g_portrait_pos + 4 * (uint32_t)index;
    for (int32_t x = 1; x < 60; x++)
        for (int32_t y = 1; y < 40; y++) {
            uint32_t offset = (uint32_t)(I16(pos) + x) + (uint32_t)(I16(pos + 2) + y) * 320;
            gptr p = U32(g_frame_buffer) + offset;
            if (offset < 64000 && U8(p) < 48) U8(p) += 48;
        }
}

/* Brightness of something that has been pulsing since `start` (in ticks): 0..31 and back in 128
   ticks. */
static int32_t pulse_level(int32_t now, uint32_t start) {
    int32_t t = (now - (int32_t)start) & 0x7F;
    ICOUNT(t < 64 ? 14 : 17);
    return (t < 64 ? t : 127 - t) >> 1;
}

/* Pulse the cursors' colours: 0xF6 and 0xF7 for the first and second player unless they have chosen, and 0xF8
   for both on the same portrait. */
void melee_pulse_colors(void) {
    ICOUNT(18);
    int32_t now = get_ticks();
    if (U8(g_melee_dark)) return;
    ICOUNT(40);
    U8(g_replay_flags) &= 0xFB;
    int32_t first = pulse_level(now, U16(g_melee_moved_at));
    palette_tint(g_screen, 0, 0, 0, CHOSEN(0) ? 0 : first, 0xF6, 1, 0);
    int32_t second = pulse_level(now, U16(g_melee_moved_at + 4));
    palette_tint(g_screen, 0, 0, 0, CHOSEN(1) ? 0 : second, 0xF7, 1, 0);
    palette_tint(g_screen, 0, 0, 0, pulse_level(now, U16(g_melee_moved_at)), 0xF8, 1, 0);
}

/* ---- drawing the screens -------------------------------------------------------------------------- */

static void sprite_add(int32_t place, int32_t x, int32_t y, gptr sprite, uint32_t mode) {
    ICOUNT(22);
    draw_list_add(U32(g_anim_table), place, x, y, sprite, mode, 100, 100, 0xFF, 0xFF, 0xFF, 15, 0);
}

/* Picture `n` of button `button` of the screen. */
static gptr picture(uint32_t button, uint32_t n) { return BUTTON(U32(g_buttons), button) + BTN_SPRITES + 16 * n; }

/* The robot that a player's cursor is on, moving. */
static void robot_add(int side) {
    enum { FIRST_ROBOT = 18, SECOND_PLAYER = 0x801 /* mirrored, in the second robot's colours */ };
    ICOUNT(46);
    uint32_t button = (uint32_t)(FIRST_ROBOT + CHOICE(side));
    gptr b = BUTTON(U32(g_buttons), button);
    anim_run_script(b + 0x18C, I16(g_melee_time));
    if (side) sprite_add(0x13, 0xD2, 0x5F, picture(button, U16(b + BTN_STYLE) & 0x1F), U16(TAG_DRAW) | SECOND_PLAYER);
    else sprite_add(0x12, 0x6E, 0x5F, picture(button, U16(b + BTN_STYLE) & 0x1F), U16(TAG_DRAW));
}

/* The name below a pilot's photo: the pilot's, or that of the player on the other machine. */
static void pilot_name_draw(int side) {
    enum { TEXT_PILOTS = 0x15, LONGEST = 10, SIZE = 0x40 };
    ICOUNT(60);
    gptr pilot = PILOT(side), name = pilot + PILOT_NAME, text = stack_alloc(SIZE);
    if (!U32(g_net_sync + 20 + 36 * (uint32_t)side)) gstrcpy(name, lang_string((int16_t)(U8(pilot + PILOT_NUMBER) + TEXT_PILOTS)));
    gstrcpy(text, name);
    U8(text + LONGEST) = 0;
    ICOUNT(12 * (int32_t)strlen(gstr(text)));
    text_draw_outlined(text, (int16_t)((side ? 0x120 : 0x21) - 3 * (int32_t)strlen(gstr(text))), 0x35, 0xD1, 0xFF);
    stack_free(SIZE);
}

/* The boxes with a pilot's abilities and story. */
static void pilot_boxes_draw(int side) {
    enum { WIDTH = 0x59, TEXT_ABILITIES = 0xD9, TEXT_STORIES = 0x88, STORY_WIDTH = 27, STORY_LINES = 8, STORY_LINE_HEIGHT = 7 };
    gptr har = HAR(side), font = U32(g_font);
    int32_t x = side ? 0xA1 : 0x46;
    draw_grid_box(x, 0, x + WIDTH, 0x3C);
    for (int32_t i = 0; i < ABILITIES; i++) {
        ICOUNT(45);
        int32_t width = 6 * (int32_t)strlen(gstr(lang_string(TEXT_ABILITIES + i)));
        draw_text_shadowed(lang_string(TEXT_ABILITIES + i), (int16_t)(((0x58 - width) >> 1) + x + 1), 4 + 18 * i, 0, 0xFF);
    }
    for (int32_t i = 0; i < ABILITIES; i++) {
        ICOUNT(35);
        bool selected = U8(g_melee_stat + side) == i && U8(har + HAR_BUTTONS) & 2 && U8(g_melee_can_change + side);
        stat_bar_draw(x + 5, 11 + 18 * i, x + 0x53, 18 + 18 * i, (int32_t)ability(PILOT(side), i) * 5, selected);
    }
    ICOUNT(50);
    int32_t left = side ? 0xA1 : 0, right = side ? 0x13F : 0x9F, story = U8(PILOT(side) + PILOT_NUMBER) + TEXT_STORIES;
    draw_grid_box(left, 0x3E, right, 0x68);
    int32_t height = (int16_t)text_wrapped_height(font, side ? 0xF4 : 0x53, side ? 0x41 : 0x42, lang_string(story), 0, 0, STORY_WIDTH, STORY_LINES, STORY_LINE_HEIGHT, 0);
    text_draw_wrapped_shadowed(side ? 0xF3 : 0x53, (int16_t)((0x2A - height) / 2 + 0x3F), lang_string(story), 0, 0, STORY_WIDTH, STORY_LINES, STORY_LINE_HEIGHT, 0);
}

/* The frame around a portrait. */
static void cursor_draw(int32_t index, int32_t color) {
    int32_t x = portrait_x(index), y = portrait_y(index);
    ICOUNT(18);
    frame_replace_color(x, y, (int16_t)(x + PORTRAIT_WIDTH), (int16_t)(y + PORTRAIT_HEIGHT), color);
}

/* Darken the portraits without a cursor, and draw the cursors. */
static void cursors_draw(bool two_players) {
    enum { FIRST = 0xF6, SECOND = 0xF7, BOTH = 0xF8 };
    int32_t available = U8(g_melee_extra) ? 11 : FREE_ROBOTS;
    for (int32_t i = 0; i < PORTRAITS; i++) {
        ICOUNT(16);
        bool under_cursor = i == CHOICE(0) || (i == CHOICE(1) && two_players);
        if (!under_cursor || i >= available) melee_dim_portrait(i);
    }
    if (CHOICE(0) < 0) return;
    if (two_players && CHOICE(0) == CHOICE(1)) {
        cursor_draw(CHOICE(0), BOTH);
    } else {
        cursor_draw(CHOICE(0), FIRST);
        if (two_players) cursor_draw(CHOICE(1), SECOND);
    }
}

/* How often a player has won. */
static void wins_draw(int side) {
    enum { TEXT_WINS = 0x23F };
    ICOUNT(130);
    gptr text = g_melee_wins_text;
    gstrcpy(text, lang_string(TEXT_WINS));
    call_guest(w_ltoa, U8(g_net_sync + 2 + 36 * (uint32_t)side), g_text_buffer, 10, 0);
    text_append(text, 0x80DC2 /* " " */);
    text_append(text, g_text_buffer);
    if (side) text_append(text, 0x80DC6 /* " " */);
    text_draw_outlined(text, side ? (int16_t)(0x13E - 6 * (int32_t)strlen(gstr(text))) : 2, 0x6C, 0xD1, 0xFF);
}

/* Draw the next frame of the screen with the pilots or the robots. */
void melee_frame_draw(void) {
    enum { TEXT_ROBOTS = 0x20, TEXT_VS = 0xC9, LIT = 3, PHOTOS = 4, TEXT_CHOOSE_ROBOT = 0xBB, TEXT_CHOOSE_PILOT = 0xBC, NAMES_Y = 0x6C, NAMES_COLOR = 0xD1 };
    TEST_POINT(0x1E5E0);
    ICOUNT(100);
    bool two_players = !by_computer(1);
    if (U8(g_melee_pulse)) melee_pulse_colors();
    U32(g_melee_time) = (uint32_t)get_ticks() / 15;
    while (I32(g_melee_time) > 30000) ICOUNT(5), U32(g_melee_time) -= 30000;

    sprite_add(0, 0, 0, picture(PHOTOS, U8(PILOT(0) + PILOT_NUMBER)), 0);
    if (two_players) sprite_add(0, 0x13F, 0, picture(PHOTOS, U8(PILOT(1) + PILOT_NUMBER)), 1);
    if (SCREEN_KIND == ROBOTS && CHOICE(0) >= 0 && !U16(g_melee_cursors_off)) {
        robot_add(0);
        if (two_players) robot_add(1);
    } else if (SCREEN_KIND == PILOTS && CHOICE(0) >= 0 && CHOICE(1) >= 0) {
        int32_t available = U8(g_melee_extra) ? 20 : FREE_PILOTS;
        if (CHOICE(0) < available) sprite_add(2, 0, 0, picture(LIT, U8(PILOT(0) + PILOT_NUMBER)), 0);
        if (two_players && CHOICE(1) < available) sprite_add(3, 0, 0, picture(LIT, U8(PILOT(1) + PILOT_NUMBER)), 0);
    }
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    arena_update_hazards(U32(g_buttons));
    painted_choice_begin();
    draw_list_draw(U32(g_anim_table), 0);
    painted_choice_end();
    if (two_players && !U16(g_melee_cursors_off)) melee_highlight_portrait(CHOICE(1));

    if (SCREEN_KIND == ROBOTS) {
        ICOUNT(50);
        int32_t name = (int16_t)(model_of(PILOT(0)) + TEXT_ROBOTS), length = (int32_t)strlen(gstr(lang_string(name)));
        text_draw_outlined(lang_string(name), (int16_t)(two_players ? 0x92 - 6 * length : 0xA0 - 3 * length), NAMES_Y, NAMES_COLOR, 0xFF);
        if (two_players) {
            text_draw_outlined(lang_string(TEXT_VS), 0x98, NAMES_Y, 0xCF, 0xFF);
            text_draw_outlined(lang_string((int16_t)(model_of(PILOT(1)) + TEXT_ROBOTS)), 0xAE, NAMES_Y, NAMES_COLOR, 0xFF);
        }
    }
    pilot_name_draw(0);
    if (two_players) {
        pilot_name_draw(1);
    } else {
        ICOUNT(20);
        text_draw_wrapped_shadowed(0xF0, 0x61, lang_string(SCREEN_KIND == ROBOTS ? TEXT_CHOOSE_ROBOT : TEXT_CHOOSE_PILOT), 0, 0, 30, 8, 7, 0);
        dirty_mark_rect(0xA0, 0x61, 0x140, 0x67);
    }
    if (SCREEN_KIND == PILOTS && !(CHOSEN(0) && CHOSEN(1))) {
        pilot_boxes_draw(0);
        if (two_players) pilot_boxes_draw(1);
    }
    if (!U16(g_melee_cursors_off)) cursors_draw(two_players);
    if (CHOICE(0) >= 0) {
        U8(g_melee_redraw + (uint32_t)CHOICE(0)) = 1;
        U8(g_melee_redraw + (uint32_t)CHOICE(1)) = 1;
    }
    U16(g_melee_cursors_off) = 0;
    if (by_computer(0) || !two_players) return;
    wins_draw(0);
    wins_draw(1);
}

/* ---- the endings ---------------------------------------------------------------------------------- */

/* The pilots' screen for choosing an ending of the one-player game (endings.c); not part of the original. `reached` has a bit for each
   pilot whose ending there is. Take the faces of the others out of the screen's background. */
void pilots_blank(uint32_t reached) {
    enum { FACES = 96 /* colours below this */ };
    frame_restore(U32(g_buttons));
    for (int32_t i = 0; i < PORTRAITS; i++)
        for (int32_t at = 0; !(reached >> i & 1) && at < PORTRAIT_WIDTH * PORTRAIT_HEIGHT; at++) {
            gptr p = portrait_pixel(i, at % PORTRAIT_WIDTH, at / PORTRAIT_WIDTH);
            if (U8(p) < FACES) U8(p) = 0;
        }
    frame_save(U32(g_buttons));
}

/* The game's texts can end with a new line. */
static void name_end(gptr name) { gstr(name)[strcspn(gstr(name), "\r\n")] = 0; }

/* The name at the bottom of a portrait, with a black outline. */
static void portrait_name_draw(int32_t index, gptr name, uint32_t color) {
    enum { FIRST_X = 37 /* the middles of the openings in the picture, */, TWO_COLUMNS = 123 /* apart */, FIRST_Y = 143, ROW = 42 };
    int32_t x = FIRST_X + index % COLUMNS * TWO_COLUMNS / 2 - 3 * (int32_t)strlen(gstr(name)), y = FIRST_Y + index / COLUMNS * ROW;
    for (int32_t i = 0; i < 9; i++)
        if (i != 4) font_draw_text(U32(g_font), name, x + i % 3 - 1, y + i / 3 - 1, 0, 0xFF);
    font_draw_text(U32(g_font), name, x, y, color, 0xFF);
}

/* A line of the box beside the photo. */
static void title_draw(gptr text, const char *line, int32_t y) {
    strcpy(gstr(text), line);
    draw_text_shadowed(text, 0x73 - 3 * (int32_t)strlen(line), y, 0, 0xFF);
}

void pilots_endings_draw(int32_t chosen, uint32_t reached) {
    enum { LIT = 3, PHOTOS = 4, TEXT_PILOTS = 0x15, TEXT_STORIES = 0x88, SIZE = 0x200, BEHIND = 0xD0, CURSOR = 0xF6, NAME = 0xA4, NAME_CHOSEN = 0xA7, NAME_MISSING = 0xA2 };
    enum { STORY_X = 0x53, STORY_WIDTH = 27, STORY_LINES = 8, STORY_LINE_HEIGHT = 7 };
    gptr text = stack_alloc(SIZE), name = stack_alloc(SIZE);
    bool there = reached >> chosen & 1;
    palette_tint(g_screen, 0, 0, 0, pulse_level(get_ticks(), U32(g_melee_moved_at)), CURSOR, 1, 0);
    frame_restore(U32(g_buttons));
    if (there) {
        sprite_add(0, 0, 0, picture(PHOTOS, (uint32_t)chosen), 0);
        sprite_add(2, 0, 0, picture(LIT, (uint32_t)chosen), 0);
    }
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    draw_list_draw(U32(g_anim_table), 0);
    for (int32_t at = 0; !there && at < PORTRAIT_WIDTH * PORTRAIT_HEIGHT; at++) {
        gptr p = portrait_pixel(chosen, at % PORTRAIT_WIDTH, at / PORTRAIT_WIDTH);
        if (!U8(p)) U8(p) = BEHIND;
    }
    cursor_draw(chosen, CURSOR);

    int count = 0;
    for (int32_t i = 0; i < PORTRAITS; i++) {
        bool has = reached >> i & 1;
        count += has;
        gstrcpy(name, lang_string(TEXT_PILOTS + i));
        str_upper(name);
        name_end(name);
        portrait_name_draw(i, name, i == chosen ? NAME_CHOSEN : has ? NAME : NAME_MISSING);
    }
    gstrcpy(name, lang_string(TEXT_PILOTS + chosen));
    str_upper(name);
    name_end(name);
    text_draw_outlined(name, 0x21 - 3 * (int32_t)strlen(gstr(name)), 0x35, 0, 0xFF);

    char line[16];
    draw_grid_box(0x46, 0, 0x9F, 0x3C);
    title_draw(text, "ENDINGS", 8);
    title_draw(text, "ONE PLAYER", 21);
    title_draw(text, "GAME", 29);
    snprintf(line, sizeof line, "%i OF %i", count, PORTRAITS);
    title_draw(text, line, 44);

    draw_grid_box(0, 0x3E, 0x9F, 0x68);
    if (there) gstrcpy(text, lang_string(TEXT_STORIES + chosen));
    if (!there) {
        strcpy(gstr(text), "WIN THE ONE PLAYER GAME WITH ");
        text_append(text, name);
        strcat(gstr(text), " TO SEE THIS ENDING.");
    }
    int32_t height = (int16_t)text_wrapped_height(U32(g_font), STORY_X, 0x42, text, 0, 0, STORY_WIDTH, STORY_LINES, STORY_LINE_HEIGHT, 0);
    text_draw_wrapped_shadowed(STORY_X, (0x2A - height) / 2 + 0x3F, text, 0, 0, STORY_WIDTH, STORY_LINES, STORY_LINE_HEIGHT, 0);
    strcpy(gstr(text), "CHOOSE AN ENDING");
    text_draw_wrapped_shadowed(0xF0, 0x61, text, 0, 0, 30, 8, 7, 0);
    stack_free(SIZE);
    stack_free(SIZE);
}

/* ---- changing from one screen to the other -------------------------------------------------------- */

/* Fade the portraits, colours 0..95, in or out. */
static void portraits_fade(bool in) {
    for (int32_t level = 0; level <= 64; level += 4) {
        ICOUNT(13);
        wait_retrace();
        palette_set_brightness(g_screen, (uint32_t)(in ? level : 64 - level), 0, 96);
    }
}

/* Copy the lower part of the screen, with the portraits, to the display. */
static void portraits_present(void) {
    dirty_cells_clear();
    dirty_mark_rect(0, 0x68, 0x140, 0xC8);
    frame_present();
}

static void palette_copy_color(uint32_t to, uint32_t from) {
    ICOUNT(18);
    gmemcpy(g_robot_palette + 3 * to, g_robot_palette + 3 * from, 3);
}
/* The robots' portraits are in the colours of the players' robots; until those are shown they are grey. */
static void palette_gray_first(void) { for (uint32_t i = 1; i < 48; i++) palette_copy_color(i, 0xD0 + (i & 15) / 2); }
static void palette_gray_second(void) { for (uint32_t i = 48; i < 96; i++) palette_copy_color(i, 0xB0 + (i / 2 & 7) / 2); }

static void show_pilots(void) {
    enum { PILOT_COLORS_FROM = 0xA0 };                   /* where the screen's palette has the colours of their portraits */
    bool from_robots = SCREEN_KIND == ROBOTS;
    if (from_robots) {
        ICOUNT(40);
        CHOICE(0) = U8(PILOT(0) + PILOT_NUMBER);
        CHOICE(1) = U8(PILOT(1) + PILOT_NUMBER);
        U16(g_melee_cursors_off) = 1;
        melee_frame_draw();
        palette_gray_second();
        palette_gray_first();
        palette_set_brightness(g_screen, 64, 0, 96);
        mark_not_available();
        memset(mem + g_box_shades, 0, 96);
        screen_present_all();
        portraits_fade(false);
    }
    ICOUNT(200);
    backdrop_draw_button(U32(g_buttons), 0);
    gmemcpy(g_robot_palette, g_robot_palette + 3 * PILOT_COLORS_FROM, 3 * 96);
    U8(g_replay_flags) |= 0x20;
    memset(mem + g_robot_palette, 0, 3);
    palette_compute_brightness(g_screen, 0x20, 0, 96);
    gmemcpy(g_robot_palette, g_palette_faded, PALETTE_SIZE);
    if (from_robots) {
        portraits_present();
        portraits_fade(true);
    }
    SCREEN_KIND = PILOTS;
}

static void show_robots(void) {
    ICOUNT(30);
    frame_restore(U32(g_buttons));
    portraits_present();
    if (!U8(g_fight_left)) portraits_fade(false);
    ICOUNT(320 * (6 + 100 * 13));
    for (int32_t i = 100 * 320; i < 200 * 320; i++) {
        gptr p = U32(g_frame_buffer) + (uint32_t)i;
        if (U8(p) < 96) U8(p) = 0;
    }
    memset(mem + g_box_shades, 0, 96);
    for (int side = 0; side < 2; side++) U8(PILOT(side) + PILOT_MODEL) = (uint8_t)CHOICE(side);
    SCREEN_KIND = ROBOTS;
    backdrop_draw_button(U32(g_buttons), 1);
    frame_restore(U32(g_buttons));
    mark_not_available();
    portraits_present();
    palette_gray_first();
    palette_gray_second();
    if (!U8(g_fight_left)) portraits_fade(true);

    ICOUNT(60);                                          /* draw them once in these colours, without cursors */
    int16_t choice1 = CHOICE(0), choice2 = CHOICE(1);
    CHOICE(0) = CHOICE(1) = -1;
    U8(g_replay_flags) |= 0x20;
    anim_table_new_frame(U32(g_anim_table));
    melee_frame_draw();
    portraits_present();
    CHOICE(0) = choice1;
    CHOICE(1) = choice2;
    for (uint32_t side = 0; side < 2; side++)
        if (U8(g_fight_left)) robot_palette_build(PILOT(side), side);
        else pilot_apply_colors(PILOT(side), side);
}

/* Change to the pilots' screen (0) or the robots' (1). After a fight that is done without fading. */
void melee_show_screen(uint32_t robots_arg) {
    enum { FIRST = 0xF6 };                               /* the cursors' colours: red, blue, both */
    uint8_t robots = (uint8_t)robots_arg;
    ICOUNT(50);
    U16(g_draw_flags) = 0;
    static const uint8_t cursors[9] = {63, 0, 0, 0, 0, 63, 63, 0, 63};
    memcpy(mem + g_robot_palette + 3 * FIRST, cursors, sizeof cursors);
    if (U8(g_fight_left)) palette_set_level(g_screen, 0);
    lang_string(0);
    if (robots == 0) show_pilots();
    if (robots == 1) show_robots();
    melee_shade_table_build();
    U16(g_melee_refresh) = 2;
}
