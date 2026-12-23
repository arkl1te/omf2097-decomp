/* melee.cpp - choosing pilots and robots for one or two players, the fights of a one-player game, and
 * what is shown before and after a fight, rewritten from the recompiled code.
 *
 * melee_run() goes from the pilots' screen to the robots' one, then to the fights (melee_play) and back.
 * pilots.c draws the screens. */
#include <stddef.h>

#include "melee.h"

static void unchoose(void) { CHOSEN(0) = CHOSEN(1) = 0; }

/* Remember the selections made (copied into the options). */
void melee_store_choices(void) {
    ICOUNT(5);
    U8(g_melee_saved) = U8(g_melee_choice1);
    U8(g_melee_saved + 1) = U8(g_melee_choice2);
}

/* Reset the selection screen's state. */
void melee_reset(void) {
    ICOUNT(13);
    OPPONENT_DRAWN = 0;
    WAIT(0) = WAIT(1) = 5;
    U32(g_menu_strings + 560) = 0;
    U32(g_menu_strings + 564) = 0;
}

/* Opponents in the list: 10, in the shareware version 9. */
static uint32_t melee_opponent_count(void) { return U8(g_melee_extra) ? 10 : 9; }

/* How many opponents are beaten - or all of them when the last one is on. */
uint32_t melee_opponents_beaten(void) {
    ICOUNT(117);
    uint32_t n = melee_opponent_count(), beaten = 0;
    for (int16_t i = 0; (uint32_t)(int32_t)i < n; i++)
        if (!U8(g_melee_to_fight + i)) beaten++;
    return U8(U32(g_pilot2) + PILOT_NUMBER) == n ? n : beaten;
}

/* Who is left to fight: 1 = any from the list, 11 = only the last one, who comes after them, 0 = nobody. */
enum { ONLY_THE_LAST = 11 };
uint32_t melee_opponents_left(void) {
    ICOUNT(13);
    uint32_t n = melee_opponent_count();
    for (int16_t i = 0; (uint32_t)(int32_t)i < n; i++) {
        ICOUNT(8);
        if (U8(g_melee_to_fight + i)) return 1;
    }
    return U8(g_melee_to_fight + n) ? ONLY_THE_LAST : 0;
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

/* Start a one-player game: everybody is still to be fought, each with another robot. The shareware version has one
   opponent less, and only the first four robots, of which the last opponent has the fourth. */
void melee_shuffle_opponents(void) {
    ICOUNT(2700);
    uint32_t n;
    memset(mem + g_melee_to_fight, 1, 11);
    if (U8(g_melee_extra)) {
        for (int16_t i = 0; i < 12; i++) U8(g_melee_order + i) = (uint8_t)i;
        n = 10;
    } else {
        for (int16_t i = 0; i < 11; i++) U8(g_melee_order + i) = (uint8_t)(i / 3);
        U8(g_melee_to_fight + 10) = 0;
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

/* ---- a one-player game --------------------------------------------------------------------------- */

/* Enter the player in the high scores. As in the original this works on a copy, whose parts and photo are
   freed afterwards though the player's record still points to them. */
static void enter_score(void) {
    enum { SIZE = 0x1AC };
    ICOUNT(680);
    gptr copy = stack_alloc(SIZE);
    gmemcpy(copy, PILOT(0), SIZE);
    scores_enter(copy);
    robot_clear(copy);
    stack_free(SIZE);
}

/* Once the player has chosen a robot, draw the opponent: the one whose portrait number is the same as the
   robot's, or if that one is beaten, any other; the last one only when all others are. When nobody is left the
   player has won the game. */
void melee_next_opponent(void) {
    ICOUNT(30);
    uint32_t last = melee_opponent_count();
    if (U8(g_demo)) melee_shuffle_opponents();
    if (CHOSEN(0)) {
        uint32_t left = melee_opponents_left();
        if (!left) {
            ICOUNT(12);
            unchoose();
            U32(PILOT(0) + PILOT_WINNINGS) = U32(g_points);
            ending_show();
            if (!U8(g_demo)) enter_score();
            melee_reset();
            U8(g_fight_left) = 1;
        } else {
            ICOUNT(36);
            uint32_t n = left == ONLY_THE_LAST ? last : (uint32_t)CHOICE(0);
            if (left != ONLY_THE_LAST)
                while (!U8(g_melee_to_fight + n)) ICOUNT(7), n = random_below(last);
            gptr pilot = PILOT(1);
            U8(pilot + PILOT_NUMBER) = (uint8_t)n;
            U8(pilot + PILOT_MODEL) = U8(g_melee_order + n);
            CHOICE(1) = U8(g_melee_order + n);
            set_own_colors(pilot);
            if (left == ONLY_THE_LAST) U16(pilot + 0xC4) = 100;
            CHOSEN(1) = 1;
        }
    }
    net_robots_init(PILOT(0), PILOT(1));
}

/* A fight between two players is over: count the wins. */
static void count_wins(void) {
    const gptr first = g_net_sync, second = g_net_sync + 36;
    ICOUNT(40);
    U8(g_fight_left) = 0;
    unchoose();
    if (pilot_beaten(PILOT(1))) netmsg_count_local(first), netmsg_count_remote(second);
    if (pilot_beaten(PILOT(0))) netmsg_count_local(second), netmsg_count_remote(first);
    netmsg_store(first);
    netmsg_store(second);
    SCREEN_KIND = NEITHER;
}

/* The player has lost and doesn't go on. */
static void game_over(void) {
    if (!U8(g_demo)) enter_score();
    ICOUNT(20);
    unchoose();
    U8(g_fight_left) = by_computer(1) ? (U8(g_demo) ? 2 : 1) : 0;
    SCREEN_KIND = NEITHER;
    melee_shuffle_opponents();
}

/* One fight against the opponent, repeated as long as the player loses and wants to continue. True if the
   player has won. */
static bool fight_opponent(void) {
    for (;;) {
        ICOUNT(50);
        if (by_computer(1)) melee_set_traits(PILOT(1), 1);
        if (U8(g_fight_left) == 1) return false;
        melee_store_choices();
        net_robots_init(PILOT(0), PILOT(1));
        call_guest(vs_show, 0, 0, 0, 0);
        if (U8(g_fight_left)) return false;
        U8(g_melee_fought) = 1;
        fight_run(1);
        if (!by_computer(1)) {
            if (U8(g_fight_left) != 1) count_wins();
            return false;
        }
        if (U8(g_fight_left)) return false;
        bool lost = pilot_beaten(PILOT(0));
        if (!lost && !pilot_beaten(PILOT(1))) {
            unchoose();
            melee_shuffle_opponents();
            return false;
        }
        if ((!lost || U8(g_hidden_opponent)) && !U8(g_demo)) return true;      /* losing to a hidden one doesn't count */

        U32(PILOT(0) + PILOT_WINNINGS) = U32(g_points);
        U32(g_points) = 0;
        call_guest(news_show, PILOT(0), PILOT(1), 0, 0);
        if (U8(g_fight_left) == 1 || !by_computer(1)) return false;
        if (U8(g_demo) || !(uint16_t)vs_continue_box()) {
            game_over();
            return false;
        }
        enter_score();
        if (U8(g_fight_left) == 1) return false;
    }
}

/* Both have chosen: a fight between two players, or one after another against all opponents. */
void melee_play(void) {
    enum { STADIUM = 0, POWER_PLANT = 2 };
    ICOUNT(40);
    call_guest(w_srand, (uint32_t)get_ticks(), 0, 0, 0);
    U32(g_rand_seed_count) = call_guest(w_rand, 0, 0, 0, 0);
    random_seed(U32(g_rand_seed_count));
    if (by_computer(1)) U8(g_arena) = (uint8_t)random_below(ARENAS);
    U8(g_melee_fought) = 0;
    U8(g_hidden_beaten) = 0;
    melee_shuffle_opponents();
    U8(g_melee_to_fight + U8(PILOT(0) + PILOT_NUMBER)) = 0;         /* not against themselves */
    for (;;) {
        ICOUNT(30);
        if (by_computer(1)) {
            melee_next_opponent();
            if (++U8(g_arena) >= ARENAS) U8(g_arena) = 0;
        }
        if (model_of(PILOT(1)) == NOVA) U8(g_arena) = STADIUM;
        if (!U8(g_melee_extra)) U8(g_arena) = POWER_PLANT;
        if (!fight_opponent()) return;
        U8(g_melee_to_fight + U8(PILOT(1) + PILOT_NUMBER)) = 0;
        call_guest(news_show, PILOT(0), PILOT(1), 0, 0);
        melee_next_opponent();                           /* and again above: it draws two, and the first is not fought */
    }
}

/* ---- choosing ------------------------------------------------------------------------------------- */

/* The high nibble of HAR_BUTTONS, and its two buttons. */
enum { UP = 0x10, RIGHT = 0x30, DOWN = 0x50, LEFT = 0x70, DIRECTION = 0xF0, PUNCH = 1, KICK = 2 };

/* What melee_run remembers until the next fight, for both players. */
struct choosing {
    uint8_t seen[2][PORTRAITS];                          /* 1: the cursor has been there; higher: pressed down there again */
    bool let_go_first[2];                                /* the buttons don't choose until they have been let go */
    int16_t last[2];                                     /* where the cursor was in the frame before, -1 = nowhere */
    int32_t demo_wait;
};

static uint8_t buttons_of(int side) { return U8(HAR(side) + HAR_BUTTONS); }
static void buttons_clear(int side) { U8(HAR(side) + HAR_BUTTONS) &= (uint8_t)~(PUNCH | KICK); }
static bool seen_all(const struct choosing *c, int side) { return !memchr(c->seen[side], 0, PORTRAITS); }

/* A sound at the cursor's column. */
static void cursor_sound(int side, int32_t sound) {
    ICOUNT(14);
    screen_play_menu_sound(U32(g_buttons), (int16_t)(CHOICE(side) % COLUMNS * 80), sound);
}

static void message_box(int32_t text) {
    ICOUNT(9);
    text_box_show(lang_string(text), 0x28, 0x2C, 0x118, 0x74);
    U16(g_melee_refresh) = 2;
}

/* The demo's player presses something at random. */
static void demo_input(void) {
    static const uint8_t directions[4] = {DOWN, UP, LEFT, RIGHT};
    gptr buttons = HAR(0) + HAR_BUTTONS;
    ICOUNT(50);
    for (uint32_t i = 0; i < 4; i++)
        if ((int32_t)random_below(10) < 2) U8(buttons) = (U8(buttons) & 0x0F) | directions[i];
    if ((int32_t)random_below(100) >= 6) return;
    U8(buttons) = (U8(buttons) & 0x0E) | PUNCH;
    if (U8(g_melee_extra)) return;
    if (CHOICE(0) >= FREE_ROBOTS && SCREEN_KIND == ROBOTS) CHOICE(0) = (int16_t)random_below(FREE_ROBOTS);
    else if (CHOICE(0) >= FREE_PILOTS && SCREEN_KIND == PILOTS) CHOICE(0) = (int16_t)random_below(FREE_PILOTS);
}

/* Holding kick on the pilots' screen, once the cursor has been on every portrait: up and down select one of the
   pilot's abilities, right raises it by taking a point from each of the others, and left does the opposite. */
static void change_abilities(int side, const struct choosing *c) {
    enum { HIGHEST = 20 };
    ICOUNT(80);
    if (seen_all(c, side)) U8(g_melee_can_change + side) = 1;
    uint32_t direction = buttons_of(side) & DIRECTION;
    if (U8(g_melee_stat_held + side) == direction >> 4 || !U8(g_melee_can_change + side)) return;
    ICOUNT(110);
    gptr stat = g_melee_stat + (uint32_t)side, pilot = PILOT(side);
    if (direction == DOWN && U8(stat) < ABILITIES - 1) U8(stat)++;
    if (direction == UP && U8(stat) > 0) U8(stat)--;
    if (direction == LEFT || direction == RIGHT)
        for (int other = 0; other < ABILITIES; other++) {
            if (other == U8(stat)) continue;
            int from = direction == RIGHT ? other : U8(stat), to = direction == RIGHT ? U8(stat) : other;
            ICOUNT(15);
            if (!ability(pilot, from) || ability(pilot, to) >= HIGHEST) continue;
            ICOUNT(24);
            ability_set(pilot, from, ability(pilot, from) - 1);
            ability_set(pilot, to, ability(pilot, to) + 1);
        }
    U8(g_melee_stat_held + side) = (uint8_t)(direction >> 4);
}

static void move_cursor(int side, struct choosing *c) {
    ICOUNT(28);
    uint32_t direction = buttons_of(side) & DIRECTION;
    if (direction != UP && direction != DOWN && direction != LEFT && direction != RIGHT) return;
    if (U8(g_melee_moved + side) || CHOSEN(side)) return;
    ICOUNT(24);
    int32_t choice = CHOICE(side);
    switch (direction) {
    case LEFT:
        choice--;
        if (choice == -1) choice = 4;
        else if (choice == 4) choice = 9;
        while (!U32(g_portrait_exists + 4 * (uint32_t)choice)) choice--;
        break;
    case RIGHT:
        choice++;
        if (choice == 5) choice = 0;
        if (choice == 10) choice = 5;
        if (choice >= PORTRAITS || !U32(g_portrait_exists + 4 * (uint32_t)choice)) choice = 0;
        break;
    case DOWN:
        if (choice < COLUMNS) choice += COLUMNS;
        else c->seen[side][choice]++;
        break;
    case UP:
        if (choice >= COLUMNS) choice -= COLUMNS;
        break;
    }
    CHOICE(side) = (int16_t)choice;
    U8(g_melee_moved + side) = 1;
    U32(g_melee_moved_at + 4 * (uint32_t)side) = (uint32_t)get_ticks();
}

/* On the robots' screen: F9 brings the robots' colours back to those in SETUP.CFG, 1 to 3 change the first
   robot's and 4 to 6 the second's. In a network game everyone changes their own. Returns the key if it is another. */
static int32_t color_keys(int32_t key) {
    enum { KEY_F9 = 0xDB, COLORS = 16, EVENT_COLORS = 0x15 };
    ICOUNT(24);
    if (SCREEN_KIND != ROBOTS) return key;
    uint32_t player = U8(U32(g_controls) + 8);
    if (key == KEY_F9 && player == U32(g_local_player)) {
        ICOUNT(50);
        for (int side = 0; side < 2; side++) {
            if (U8(HAR(side) + HAR_INPUT) == INPUT_NETWORK) continue;
            gptr colors = PILOT(side) + PILOT_COLORS;
            gmemcpy(colors, g_robot_colors + 3 * (uint32_t)side, 3);
            event_send(EVENT_COLORS, U8(HAR(0) + HAR_PLAYER), colors);         /* the first player's number for both */
        }
        net_robots_init(PILOT(0), PILOT(1));
        pilot_apply_colors(PILOT(0), 0);
        pilot_apply_colors(PILOT(1), 1);
    }
    if (key < '1' || key > '6') return key;
    int side = key >= '4';
    uint32_t n = (uint32_t)(key - '1');
    if (player != U8(HAR(side) + HAR_PLAYER) && U8(g_net_mode) == 1) return key;
    ICOUNT(26);
    gptr color = PILOT(side) + PILOT_COLORS + n % 3;
    if (++U8(color) >= COLORS) U8(color) = 0;
    U8(g_robot_colors + n) = U8(color);
    net_robots_init(PILOT(0), PILOT(1));
    pilot_apply_colors(PILOT(side), (uint32_t)side);
    palette_build_luminance(g_screen);
    return 0;
}

/* Punch chooses what the cursor is on; so does kick, unless it is for changing abilities. */
static void choose(int side, const struct choosing *c) {
    enum { TEXT_NO_PILOT = 0x93, TEXT_NO_ROBOT = 0x94 };
    ICOUNT(20);
    uint8_t buttons = buttons_of(side);
    if (!(buttons & PUNCH) && (!(buttons & KICK) || U8(g_melee_can_change + side))) return;
    if (side ? by_computer(1) : I16(g_player1_input) == INPUT_COMPUTER) return;
    if (WAIT(side) || U8(g_melee_dark)) return;
    ICOUNT(16);
    if (!U8(g_melee_extra)) {
        if (CHOICE(side) >= FREE_ROBOTS && SCREEN_KIND == ROBOTS) { message_box(TEXT_NO_ROBOT); return; }
        if (CHOICE(side) >= FREE_PILOTS && SCREEN_KIND == PILOTS) { message_box(TEXT_NO_PILOT); return; }
    }
    if (!CHOSEN(side)) {
        ICOUNT(9);
        buttons_clear(side);
        WAIT(side) = 5;
        if (!c->let_go_first[side]) cursor_sound(side, 2);
    }
    if (!c->let_go_first[side]) CHOSEN(side) = 1;
}

/* Someone has chosen: punch and kick together take that back, and the computer chooses too. */
static void after_choosing(struct choosing *c, int32_t key) {
    enum { SCAN_ALT = 56, SCAN_E = 18, SCAN_D = 32 };
    ICOUNT(50);
    if (U8(g_key_down + SCAN_ALT) && U8(g_key_down + SCAN_E) && U8(g_key_down + SCAN_D)) {      /* straight to the end */
        memset(mem + g_melee_to_fight, 0, U8(g_melee_extra) ? 10 : 9);
        CHOSEN(0) = 1;
        melee_next_opponent();
    }
    if (CHOSEN(0)) U8(g_melee_to_fight + U8(PILOT(0) + PILOT_NUMBER)) = 0;
    if (CHOSEN(0) && !OPPONENT_DRAWN && by_computer(1)) {
        if (SCREEN_KIND == ROBOTS) {
            melee_next_opponent();
            OPPONENT_DRAWN = 1;
        } else {
            CHOSEN(1) = 1;
        }
    }
    if (!CHOSEN(0) && !CHOSEN(1)) return;
    for (int side = 0; side < 2; side++)
        if (CHOSEN(side) && (buttons_of(side) & (PUNCH | KICK)) == (PUNCH | KICK)) c->let_go_first[side] = true, CHOSEN(side) = 0;
    if ((buttons_of(0) & (PUNCH | KICK) || key) && !WAIT(0)) OPPONENT_DRAWN = 0;
}

/* Take over what the cursors are on. */
static void use_choices(const struct choosing *c) {
    ICOUNT(40);
    uint32_t kind = SCREEN_KIND;
    if (kind != PILOTS && kind != ROBOTS) return;
    for (int side = 0; side < 2; side++) {
        if (kind == PILOTS) U8(PILOT(side) + PILOT_NUMBER) = (uint8_t)CHOICE(side);
        U8(PILOT(side) + PILOT_MODEL) = (uint8_t)CHOICE(side);
    }
    if (kind != PILOTS) return;
    if (CHOICE(0) != c->last[0]) melee_set_traits(PILOT(0), 0);
    if (CHOICE(1) != c->last[1]) melee_set_traits(PILOT(1), by_computer(1));
}

/* Both have chosen a pilot: now the robots. */
static void pilots_chosen(struct choosing *c) {
    ICOUNT(100);
    memset(c->seen, 0, sizeof c->seen);
    U16(g_melee_refresh) = 2;
    melee_frame_draw();
    screen_present_all();
    set_own_colors(PILOT(0));
    set_own_colors(PILOT(1));
    net_flush_frames();
    melee_show_screen(ROBOTS);
    unchoose();
    buttons_clear(0);
    buttons_clear(1);
    WAIT(0) = WAIT(1) = 5;
}

/* Both have chosen a robot: fight. Returns false when the game goes back to the main menu.
   Nova: the cursor has been on every robot, down has been pressed ten times or more on the sixth (the first of the
   lower row), and the eighth is chosen. */
static bool robots_chosen(const struct choosing *c) {
    enum { TIMES_DOWN = 10, HERE = 5, THEN_CHOOSE = 7 };
    ICOUNT(200);
    for (int side = 0; side < 2; side++)
        if (c->seen[side][HERE] > TIMES_DOWN && seen_all(c, side) && CHOICE(side) == THEN_CHOOSE) U8(PILOT(side) + PILOT_MODEL) = NOVA;
    net_flush_frames();
    melee_play();
    if (U8(g_fight_left) == 1) return false;
    if (U8(g_fight_left) == 2) {
        for (int side = 0; side < 2; side++) CHOICE(side) = (int16_t)model_of(PILOT(side));
        SCREEN_KIND = ROBOTS;
    }
    U8(g_melee_dark) = 1;
    unchoose();
    U16(g_melee_refresh) = 2;
    return true;
}

/* Show the frame: all of it, or only what has changed. */
static void present(void) {
    ICOUNT(40);
    if (U16(g_melee_refresh) || U8(g_melee_dark)) {
        dirty_mark_rect(0, 0, 320, 200);
        U16(g_melee_refresh)--;
        memset(mem + g_melee_redraw, 0, PORTRAITS);
        frame_present();
        if (!U8(g_melee_dark)) return;
        palette_fade_in(g_screen);
        U8(g_melee_dark) = 0;
        return;
    }
    dirty_mark_rect(0, 0x34, 0x140, 0x3C);               /* the pilots' names, the line above the portraits */
    dirty_mark_rect(0, 0x6B, 0x140, 0x73);
    if (SCREEN_KIND == PILOTS) {             /* the boxes */
        dirty_mark_rect(0x46, 0, 0x9E, 0x3C);
        dirty_mark_rect(0xFA, 0, 0xA2, 0x3C);
        dirty_mark_rect(1, 0x3E, 0x9F, 0x68);
        dirty_mark_rect(0x13F, 0x3E, 0xA1, 0x68);
    }
    for (int32_t i = 0; i < PORTRAITS; i++) {
        ICOUNT(7);
        if (!U8(g_melee_redraw + (uint32_t)i)) continue;
        ICOUNT(10);
        U8(g_melee_redraw + (uint32_t)i) = 0;
        dirty_mark_rect(portrait_x(i), portrait_y(i), portrait_x(i) + PORTRAIT_WIDTH + 1, portrait_y(i) + PORTRAIT_HEIGHT + 1);
    }
    frame_present();
}

/* Set up the screen: at the start and after each fight. */
static void start_choosing(struct choosing *c) {
    enum { FRAME_BUTTON = 5 };
    ICOUNT(150);
    wait_key_release(U32(g_controls));
    memset(c, 0, offsetof(struct choosing, last));
    for (int side = 0; side < 2; side++) U8(HAR(side) + HAR_JUMP_FLAGS) &= 0xFB;
    U16(g_melee_can_change) = 0;
    U16(g_melee_stat) = 0;
    har_set_controller(HAR(0));
    har_set_controller(HAR(1));
    WAIT(0) = WAIT(1) = 5;
    if (U8(g_melee_dark)) palette_fade_out(g_screen);
    U16(g_melee_moved) = 0;
    U16(g_melee_refresh) = 2;
    OPPONENT_DRAWN = OPPONENT_DRAWN == 0xFFFF;
    U8(HAR(0) + HAR_FLAGS3) &= 0xBF;
    U8(HAR(1) + HAR_FLAGS3) |= 0x40;
    for (int side = 0; side < 2; side++) har_face(HAR(side), false);

    backdrop_replace(0x581, 0x80DAF /* "melee.cpp" */);
    memset(mem + U32(g_anim_table) + 0x0C, 0, 0x4830);
    memset(mem + g_robot_palette, 0, PALETTE_SIZE);
    backdrop_load(0x80DB9 /* "melee.bk" */);
    U16(BUTTON(U32(g_buttons), FRAME_BUTTON) + BTN_FRAME) = by_computer(1) ? 11 : 1;     /* for one player or two */
    backdrop_draw_button(U32(g_buttons), FRAME_BUTTON);
    frame_restore(U32(g_buttons));
    frame_save(U32(g_buttons));
    screen_present_all();
    U16(U32(g_font) + 0x16) = 0x80;
    ICOUNT(256 * 7 + 48 * 9);
    for (uint32_t i = 0; i < 256; i++) U8(g_blend_table + i) = (uint8_t)(i < 48 ? i + 48 : i);

    CHOICE(0) = U8(g_melee_saved);
    CHOICE(1) = U8(g_melee_saved + 1);
    net_robots_init(PILOT(0), PILOT(1));
    robot_palette_build(PILOT(0), 0);
    robot_palette_build(PILOT(1), 1);
    palette_build_luminance(g_screen);
    if (!U8(g_fight_left)) {
        melee_show_screen(PILOTS);
        CHOICE(0) = 0;
        CHOICE(1) = 4;
    } else {                                             /* the demo goes on with other robots */
        for (int side = 0; side < 2; side++) CHOICE(side) = (int16_t)model_of(PILOT(side));
        melee_show_screen(ROBOTS);
        U8(g_fight_left) = 0;
    }
    c->last[0] = c->last[1] = -1;
}

/* A frame of choosing. False when the players leave. */
static bool choosing_frame(struct choosing *c) {
    enum { KEY_ALT_G = 0x3F8, HELP_PILOTS = 4, HELP_ROBOTS = 5 };
    ICOUNT(120);
    WAIT(0) = WAIT(1) = 0;
    int32_t key = menu_read_players(HAR(0), HAR(1));
    for (int side = 0; side < 2; side++)
        if (!(buttons_of(side) & (PUNCH | KICK))) c->let_go_first[side] = false;
    if (key == KEY_ALT_G) {
        U32(g_menu_background) = 0x1E5E0 /* melee_frame_draw */;
        call_guest(gameplay_menu, 0, 0, 0, 0);
        menu_input_read(U32(g_controls), 100);
        wait_key_release(U32(g_controls));
        melee_frame_draw();
        screen_present_all();
        c->let_go_first[0] = c->let_go_first[1] = true;
    }
    if (U8(g_demo) && !c->demo_wait) demo_input(), c->demo_wait = 1;
    else if (c->demo_wait) c->demo_wait--;

    for (int side = 0; side < 2; side++) {
        uint8_t *seen = &c->seen[side][CHOICE(side)];
        if (!*seen) *seen = 1;
        U8(g_melee_redraw + (uint32_t)CHOICE(side)) = 1;
    }
    if (key == KEY_ESCAPE && U8(g_demo)) {
        U8(g_fight_left) = 1;
        U8(g_demo) = 0;
        return false;
    }
    if (key == KEY_ESCAPE && !U16(g_melee_refresh)) {
        if (SCREEN_KIND == ROBOTS) {
            melee_show_screen(PILOTS);
            unchoose();
        } else if (U8(g_net_mode) != 1 || U8(U32(g_controls) + 8) == U32(g_local_player)) {
            U8(g_fight_left) = 1;
            return false;
        }
    }
    for (int side = 0; side < 2; side++) {
        uint8_t direction = buttons_of(side) >> 4;
        if (U8(g_melee_held + side) != direction) U8(g_melee_held + side) = direction, U8(g_melee_moved + side) = 0;
    }
    for (int side = 0; side < 2; side++)
        if (buttons_of(side) & KICK && SCREEN_KIND == PILOTS) change_abilities(side, c);
        else move_cursor(side, c);
    key = color_keys(key);
    choose(0, c);
    choose(1, c);
    if (key == KEY_F1 && !U16(g_melee_refresh)) {
        ICOUNT(20);
        U32(g_melee_moved_at) = (uint32_t)get_ticks();
        U32(g_melee_moved_at + 4) = (uint32_t)get_ticks();
        melee_pulse_colors();
        help_show(0x1E5E0 /* melee_frame_draw */, SCREEN_KIND == PILOTS ? HELP_PILOTS : HELP_ROBOTS);
        key = 0;
        U16(g_melee_refresh) = 1;
    }
    after_choosing(c, key);
    use_choices(c);
    if (CHOSEN(0) && CHOSEN(1)) {
        if (SCREEN_KIND == PILOTS) {
            pilots_chosen(c);
        } else {
            if (!robots_chosen(c)) return false;
            start_choosing(c);
            return true;
        }
    }

    U8(g_melee_pulse) = 1;
    melee_frame_draw();
    U8(g_melee_pulse) = 0;
    for (int side = 0; side < 2; side++) {
        if (c->last[side] == CHOICE(side)) continue;
        if (c->last[side] != -1) cursor_sound(side, 1);
        c->last[side] = CHOICE(side);
    }
    present();
    anim_table_new_frame(U32(g_anim_table));
    return true;
}

/* Everything of a one-player game or one between two players, from the pilots' screen on until the players go
   back to the main menu. */
void melee_run(void) {
    enum { MATCH = 2, SIZE = 0x40, TEXT_OPTIONS_SENT = 0xBA, EVENT_OPTIONS = 0x0F };
    ICOUNT(120);
    memset(mem + g_net_sync, 0, 72);
    netmsg_set_names(g_net_sync, 0);
    netmsg_set_names(g_net_sync + 36, 1);
    if (U8(g_net_mode) == 1) {                           /* a network game has gameplay options of its own */
        U16(g_options_hi) = (U16(g_options_hi) & 0x801F) | 0x14A0;
        U8(g_options2) &= 0xE7;
    }
    U16(g_menu_x) = 0x46;
    U16(g_menu_y) = 5;
    U16(g_menu_width) = 0xB4;
    U16(g_menu_height) = 0x74;
    U32(g_menu_background) = 0x1E5E0 /* melee_frame_draw */;
    for (int side = 0; side < 2; side++)
        if (PILOT(side)) call_guest(w_operator_delete, robot_clear(PILOT(side)), 0, 0, 0);
    for (int side = 0; side < 2; side++) PILOT(side) = new_object(0x1AC, robot_reset);
    if (!PILOT(0) || !PILOT(1)) fatal_message(0xA7, 0x53C, 0x80DA5 /* "melee.cpp" */);
    if (U8(g_net_host)) {
        gptr options = stack_alloc(SIZE);
        call_guest(net_options_write, options, 0, options, 0);
        event_send(EVENT_OPTIONS, 0, options);
        message_show(lang_string(TEXT_OPTIONS_SENT), 0);
        stack_free(SIZE);
    }
    net_flush_frames();
    U8(g_match_kind) = MATCH;
    net_send_event(3, 2);
    U8(g_fight_left) = 0;
    OPPONENT_DRAWN = 0;
    U16(g_melee_cursors_off) = 0;
    SCREEN_KIND = NEITHER;
    melee_shuffle_opponents();
    U32(g_points) = U32(g_points + 4) = 0;
    unchoose();
    U8(g_melee_dark) = 1;
    for (int side = 0; side < 2; side++) memset(mem + PILOT(side) + PILOT_COLORS, 0, 3);

    struct choosing c = {0};
    start_choosing(&c);
    while (choosing_frame(&c)) {}
}
