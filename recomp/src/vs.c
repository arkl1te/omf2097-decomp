/* vs.cpp - the screen before a fight: both robots in the hangar, their pilots, and what they have to say or the arena
 * to choose, rewritten from the recompiled code. The mechanic's screen after a tournament fight (shop.c) uses the same
 * picture, and what is shared by both is here. */
#include "har.h"
#include "icepit.h"
#include "mouse.h"
#include "presence.h"
#include "vs.h"

/* Pick a random x within 80 pixels of `x` where the pixel 13 rows above y is dark (colour
   1..96), trying up to 1000 times. Gives x itself when none is found or y is below row 130. */
int32_t vs_random_dark_x(int32_t x, int32_t y) {
    ICOUNT(22);
    int32_t offset = 0x50, tries = 0;
    uint8_t c = 0;
    while ((c > 96 || c == 0) && (int16_t)tries < 1000) {
        offset = (int32_t)random_below(0xA0) - 0x50;
        tries++;
        ICOUNT(23);
        c = U8(U32(g_frame_buffer) + (uint32_t)((int16_t)y * 320) + (uint32_t)(int16_t)x + (uint32_t)(int16_t)offset - 0x1040);
    }
    if ((int16_t)tries < 1000 && (int16_t)y <= 0x82) return x + offset;
    return x;
}

/* ---- what is on the screen ------------------------------------------------------------------------------------ */

/* The last opponent of a one-player game, who only fights players that have set the computer to this level. */
static uint32_t last_opponent(void) { return U8(g_melee_extra) ? 10 : 9; }
static int32_t level_for_last(void) { return U8(g_melee_extra) ? 2 : 1; }

static bool refused_by_last(void) {
    return U8(g_cpu_level) < level_for_last() && U8(g_match_kind) == MATCH && !U8(g_demo)
        && I16(g_player2_input) == INPUT_COMPUTER && U8(U32(g_pilot2) + PILOT_NUMBER) == last_opponent();
}

/* What a pilot says, around the middle `x`: its height, and drawing it. */
enum { SAYS_COLOR = 0xCF, SAYS_WIDTH = 0x19, SAYS_LINES = 5 };
static int32_t speech_height(gptr text, int32_t y) {
    return (int16_t)text_wrapped_height(U32(g_font), 0xA0, y, text, SAYS_COLOR, 0xFF, SAYS_WIDTH, SAYS_LINES, 6, 0);
}
static void speech_draw(gptr text, int32_t x, int32_t y) {
    text_draw_wrapped(U32(g_font), x, (int16_t)y, text, SAYS_COLOR, 0xFF, SAYS_WIDTH, SAYS_LINES, 6, 0);
}

/* Two players, or one in the simulator, choose the arena. */
static bool arena_is_shown(void) { return U8(U32(g_player2) + HAR_INPUT) != INPUT_COMPUTER || U8(g_simulation); }

enum { ARENA_X0 = 0x37, ARENA_Y0 = 0x96, ARENA_X1 = 0x109, ARENA_Y1 = 0xC7 };        /* the box */

/* The arena's picture, name and description. */
static void arena_draw(void) {
    enum { NAMES = 0x39, DESCRIPTIONS = 0x43, NOT_AVAILABLE = 0x1DF, POWER_PLANT = 2 };
    ICOUNT(85);
    draw_grid_box(ARENA_X0, ARENA_Y0, ARENA_X1, ARENA_Y1);
    U16(g_draw_flags) = 0;
    sprite_draw(BUTTON(U32(g_buttons), VS_ARENAS) + BTN_SPRITES + U8(g_arena) * 0x10u, 0x3B, 0x9B);
    int32_t width = 3 * (int32_t)strlen(gstr(lang_string(NAMES + U8(g_arena))));
    draw_text_shadowed(lang_string(NAMES + U8(g_arena)), (int16_t)(0xC0 - width + 4), 0x99, 0, 0xFF);
    int32_t height = (int16_t)text_wrapped_height(U32(g_font), 0xBD, 0x96, lang_string(DESCRIPTIONS + U8(g_arena)), 0, 0, 0x18, 10, 6, 0);
    text_draw_wrapped_shadowed(0xC6, (int16_t)((0x2A - height) / 2 + 0x9E), lang_string(DESCRIPTIONS + U8(g_arena)), 0, 0, 0x18, 10, 6, 0);
    if (U8(g_melee_extra) || U8(g_arena) == POWER_PLANT) return;
    ICOUNT(16);
    text_draw_wrapped_shadowed(0x5C, 0xB5, lang_string(NOT_AVAILABLE), 0, 0, 0x14, 10, 6, 0);
}

/* The pilots of a one-player game say something to each other. */
static void pilots_talk(void) {
    enum { FIRST_SAYS = 0x2EE, SECOND_ANSWERS = 0x367, PILOTS = 11 };
    int32_t first = U8(U32(g_pilot1) + PILOT_NUMBER), second = U8(U32(g_pilot2) + PILOT_NUMBER);
    int32_t says = FIRST_SAYS + first * PILOTS + second, answers = SECOND_ANSWERS + second * PILOTS + first;
    ICOUNT(119);
    U16(U32(g_font) + 0x16) = 0x80;
    int32_t half = speech_height(lang_string(says), 0xA7) / 2;
    speech_draw(lang_string(says), 0x8C, 0xA7 - half);
    U16(U32(g_font) + 0x16) = 0x80;
    int32_t half2 = speech_height(lang_string(answers), 0xBB - half) / 2;
    speech_draw(lang_string(answers), 0xB4, 0xBB - half2);
}

/* Draw the next frame. Below the robots is the arena for two players or in the simulator, else what the pilots say: to
   each other, the last opponent's refusal, or a tournament's rival in the player's language or in English. */
void vs_screen_draw(void) {
    enum { REFUSAL = 0x2EC };
    ICOUNT(42);
    uint32_t step = ticks_since_last_frame(g_screen, 10);
    U16(g_vs_time) += (uint16_t)step;
    U16(g_vs_step) = (uint16_t)step;
    U8(g_screen_busy) |= 1;
    scene_draw(U16(g_vs_time), (uint16_t)step);
    ICOUNT(15);
    if (arena_is_shown()) {
        arena_draw();
    } else if (U8(g_match_kind) != MATCH) {
        gptr quotes = U32(g_pilot2) + PILOT_QUOTES, text = U32(quotes + 4 * U8(g_language));
        if (!text) text = U32(quotes);
        if (text) {
            ICOUNT(36);
            speech_draw(text, 0xB4, (0x162 - speech_height(text, 0xBB)) / 2);
        }
    } else if (refused_by_last()) {
        ICOUNT(44);
        U16(U32(g_font) + 0x16) = 0x80;
        int32_t height = speech_height(lang_string(REFUSAL), 0xA7);
        speech_draw(lang_string(REFUSAL), 0xA5, 0xAF - height / 2);
    } else {
        pilots_talk();
    }
    U8(g_screen_busy) &= 0xFE;
}

/* ---- shared with the mechanic's screen -------------------------------------------------------------------------- */

/* Load a screen file in place of the current screen. */
void vs_load(int32_t line, gptr file, gptr name) {
    wait_let_go();                                          /* before loading, which forgets the keys that are down */
    backdrop_replace((uint32_t)line, file);
    draw_list_clear();
    backdrop_load(name);
}

/* The robot of a pilot, big and from the front. */
void robot_picture_draw(gptr pilot, uint32_t draw_flags) {
    ICOUNT(15);
    U16(g_draw_flags) = (uint16_t)draw_flags;
    sprite_draw(BUTTON(U32(g_buttons), VS_ROBOTS) + BTN_SPRITES + (uint32_t)I8(pilot + PILOT_MODEL) * 0x10, 0xA0, 0);
}

/* The heights of the three walkways in front of the robots. */
int32_t walkway_y(int32_t number) {
    ICOUNT(5);
    return number == 2 ? 0x76 : number == 1 ? 0x95 : 0x51;
}

static int32_t add_object(uint32_t kind, int32_t x, int32_t y, uint32_t layer, uint32_t place, bool mirrored) {
    ICOUNT(24);
    int32_t number = (int16_t)arena_object_add(U32(g_buttons), x, y, kind, 0, 0, layer);
    if (!number) return 0;
    gptr o = ARENA_OBJECT_AT(U32(g_buttons), number);
    U8(o + OBJECT_PLACE) = (uint8_t)((U8(o + OBJECT_PLACE) & 0xC0) | place);
    if (mirrored) U8(o + OBJECT_FLAGS) |= 0x20;
    return number;
}

void vs_add_gantry(uint32_t layer, bool right) { add_object(VS_GANTRY, right ? 320 : 0, 0, layer, 0x1E, right); }

/* A worker on a walkway. Returns the number of the object, 0 = none. */
int32_t vs_add_worker(uint32_t kind, int32_t x, int32_t y, uint32_t layer, bool right) {
    return add_object(kind, (int16_t)x, (int16_t)y, layer, 0x0A, right);
}

void vs_start(struct vs_wait *w) {
    ICOUNT(18);
    vs_screen_draw();
    screen_present_all();
    wait_key_release(U32(g_controls));
    palette_fade_in(g_screen);
    ticks_since_last_frame(g_screen, 0);
    w->start = (uint32_t)get_ticks();
    w->done = false;
    w->present = true;
}

void vs_next_frame(struct vs_wait *w) {
    ICOUNT(13);
    vs_screen_draw();
    frame_present();
    anim_table_new_frame(U32(g_anim_table));
    if (w->present) screen_present_all();
    w->present = false;
}

int32_t vs_demo_key(struct vs_wait *w, int32_t key) {
    enum { SHOWN_FOR = 500 };
    ICOUNT(8);
    if (!U8(g_demo)) return key;
    if ((uint32_t)get_ticks() > w->start + SHOWN_FOR) return KEY_ENTER;
    if ((uint32_t)get_ticks() < w->start) w->start = 0;
    return key;
}

/* Choose the arena before (-1) or after (1) the current one. */
void vs_change_arena(struct vs_wait *w, int step) {
    const uint32_t LAST = ARENA_COUNT - 1;
    ICOUNT(8);
    if (step < 0) U8(g_arena) = (uint8_t)(U8(g_arena) ? U8(g_arena) - 1 : LAST);
    else U8(g_arena) = U8(g_arena) == LAST ? 0 : U8(g_arena) + 1;
    w->present = true;
}

bool goes_on(int32_t key) {
    ICOUNT(10);
    return U8(U32(g_controls) + CTL_BUTTONS) & 3 || key == ' ' || key == KEY_ENTER;
}

/* Help, leaving, and going on. */
bool vs_handle_key(struct vs_wait *w, int32_t key) {
    enum { HELP_PAGE = 8, QUITS = 2, QUITS_DEMO = 1 };
    ICOUNT(6);
    if (key == KEY_F1) {
        ICOUNT(12);
        vs_screen_draw();
        screen_present_all();
        help_show(VS_CALLBACK, HELP_PAGE);
        vs_screen_draw();
        anim_table_new_frame(U32(g_anim_table));
        screen_present_all();
        w->present = true;
    }
    if (key == KEY_ESCAPE) {
        ICOUNT(7);
        U8(g_fight_left) = U8(g_demo) ? QUITS_DEMO : QUITS;
        w->done = true;
    }
    bool pressed = goes_on(key);
    if (pressed) w->done = true;
    return pressed;
}

/* ---- the screen before a fight ---------------------------------------------------------------------------------- */

/* VS.BK has only the left half of the hangar. As in the original the first pixel of each row but the first one comes from
   the row above, which is copied one pixel too far. */
static void mirror_background(void) {
    enum { SIZE = 160 };
    ICOUNT(SIZE * (8 * SIZE + 11));
    for (uint32_t y = 0; y < SIZE; y++) {
        gptr row = U32(g_frame_buffer) + y * 320;
        for (uint32_t x = 0; x < SIZE; x++) U8(row + 320 - x) = U8(row + x);
    }
}

/* Give the second robot's half of the picture the second player's colours. */
static void recolor_right_half(void) {
    ICOUNT(160 * (6 + 200 * 13));
    for (uint32_t x = 160; x < 320; x++)
        for (uint32_t y = 0; y < 200; y++) {
            gptr p = U32(g_frame_buffer) + y * 320 + x;
            if (U8(p) && U8(p) <= 0x30) U8(p) += 0x30;
        }
}

static void title_draw(void) {
    ICOUNT(60);
    gptr versus = lang_string(0xC9);
    call_guest_cdecl(w_sprintf, 5, g_message_buffer, 0x81109 /* "%s %s %s" */, U32(g_pilot1) + PILOT_NAME, versus, U32(g_pilot2) + PILOT_NAME);
    int32_t x = 0xA0 - 3 * (int32_t)strlen(gstr(g_message_buffer));
    font_draw_text(U32(g_font), g_message_buffer, x + 1, 4, 0xCA, 0xFF);
    font_draw_text(U32(g_font), g_message_buffer, x, 5, 0xCA, 0xFF);
    font_draw_text(U32(g_font), g_message_buffer, x, 4, 0xCF, 0xFF);
}

static void pilots_draw(void) {
    enum { LEFT = -8, RIGHT = 328, TOP = 150 };
    ICOUNT(25);
    for (uint32_t second = 0; second < 2; second++) {
        gptr pilot = U32(second ? g_pilot2 : g_pilot1);
        int32_t x = second ? RIGHT : LEFT;
        U16(g_draw_flags) = (uint16_t)second;
        if (U8(g_match_kind) == MATCH) sprite_draw(BUTTON(U32(g_buttons), VS_PILOTS) + BTN_SPRITES + U8(pilot + PILOT_NUMBER) * 0x10u, x, TOP);
        else photo_slot_draw(pilot + PILOT_PHOTO, x, TOP);
    }
}

/* A welder at one robot, wherever it's dark, and a scientist at the other, near the edge but not on the lowest walkway. */
static void add_workers(void) {
    enum { NEAR_EDGE = 0x28, LOW = 140 };
    ICOUNT(40);
    int32_t y = walkway_y((int16_t)random_below(3));
    uint32_t swapped = random_below(2);
    int32_t x = vs_random_dark_x(0x50, y);
    if ((uint16_t)swapped) {
        x = NEAR_EDGE;
        if (y > LOW) y = 0x76;
    }
    vs_add_worker(VS_WELDER + swapped, x, y, 0x0B, false);

    y = walkway_y((int16_t)random_below(3));
    x = vs_random_dark_x(0xF0, y);
    if (!(uint16_t)swapped) {
        x = 320 - NEAR_EDGE;
        if (y > LOW) y = 0x76;
    }
    vs_add_worker(VS_WELDER + (swapped ^ 1), x, y, 0x0A, true);
}

/* A direction that the player presses anew; left and up choose the arena before. */
static int arena_step(gptr har, uint32_t *held) {
    enum { UP = 1, RIGHT = 3, DOWN = 5, LEFT = 7 };
    uint32_t direction = U32(har + HAR_BUTTONS) >> 4 & 0xF, before = *held;
    ICOUNT(14);
    *held = direction;
    if (direction == before) return 0;
    return direction == LEFT || direction == UP ? -1 : direction == RIGHT || direction == DOWN ? 1 : 0;
}

/* The mouse: the wheel, or a click in the left or right half of the arena's box, chooses the one before or after. Any other click
   is a key, which is returned. */
static int32_t arena_mouse(const struct mouse *m, int32_t key, int *step) {
    *step = 0;
    if (arena_is_shown()) {
        bool in_box = mouse_in(m, ARENA_X0, ARENA_Y0, ARENA_X1, ARENA_Y1);
        if (m->left && in_box) *step = m->x < (ARENA_X0 + ARENA_X1) / 2 ? -1 : 1;
        else if (m->wheel) *step = -m->wheel;
        if (*step) return key;
    }
    return key ? key : m->left ? KEY_ENTER : m->right ? KEY_ESCAPE : 0;
}

/* The last opponent doesn't fight such a beginner: say so, and end the game with what the player has reached. */
static void refuse(void) {
    ICOUNT(50);
    U32(U32(g_pilot1) + PILOT_MONEY) = U32(g_points);
    gptr level = lang_string(0x158 + level_for_last()), text = lang_string(0x2ED);
    call_guest_cdecl(w_sprintf, 4, g_message_buffer, text, level, U32(g_pilot2) + PILOT_NAME);
    U32(g_menu_background) = VS_CALLBACK;
    text_box_show(g_message_buffer, 0x28, 0x2C, 0x118, 0x74);
    if (!U8(g_demo)) player_enter_score();
    U8(g_fight_left) = 1;
}

/* "Entering the arena", over which the progress bar of loading it appears. */
static void entering_draw(void) {
    enum { BOX = 2 };
    gptr box = stack_alloc(ITEM_SIZE), bar = stack_alloc(ITEM_SIZE);
    ICOUNT(50);
    menu_item_init(box, 0x32, 0x4A, 0x10E, 0x70, BOX, lang_string(0xC6), 0);
    menu_item_init(bar, 0x3A, 0x62, 0x106, 0x6D, BOX, 0x81112 /* "" */, 0);
    vs_screen_draw();
    U8(box + ITEM_FLAGS) = (uint8_t)((U8(box + ITEM_FLAGS) & 0xFC) | 2);
    menu_item_draw(box);
    U8(bar + ITEM_FLAGS) = (uint8_t)((U8(bar + ITEM_FLAGS) & 0xFC) | 2);
    menu_item_draw(bar);
    frame_present();
    anim_table_new_frame(U32(g_anim_table));
    button_present(box);
    menu_item_destroy(bar);
    menu_item_destroy(box);
    stack_free(ITEM_SIZE);
    stack_free(ITEM_SIZE);
}

/* Show the two pilots and robots before a fight, until a button is pressed; two players choose the arena here. Leaving
   sets g_fight_left. The screen is faded out first, unless it is `dark` already. */
void vs_show(uint32_t dark) {
    presence_scene(SCENE_VERSUS);
    enum { POWER_PLANT = 2, HOLD = 50 };
    ICOUNT(42);
    lang_string(0xC9);
    U16(g_vs_unused) = 0;
    har_set_controller(U32(g_player1));
    har_set_controller(U32(g_player2));
    U8(g_fight_left) = 0;
    if (!(uint16_t)dark) palette_fade_out(g_screen);
    loading_begin();
    vs_load(0x43, 0x810FC /* "vs.cpp" */, 0x81103 /* "vs.bk" */);
    ice_pit_add_picture();

    frame_restore(U32(g_buttons));
    mirror_background();
    frame_save(U32(g_buttons));
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    draw_list_draw(U32(g_anim_table), 0);
    robot_picture_draw(U32(g_pilot1), 0);
    robot_picture_draw(U32(g_pilot2), MIRRORED);
    recolor_right_half();
    title_draw();
    pilots_draw();
    frame_save(U32(g_buttons));
    screen_present_all();
    robot_palette_build(U32(g_pilot1), 0);
    robot_palette_build(U32(g_pilot2), 1);
    vs_add_gantry(0x0F, false);
    vs_add_gantry(0x0E, true);
    add_workers();
    loading_end();

    struct vs_wait w;
    uint32_t held1 = 0, held2 = 0;
    vs_start(&w);
    U32(U32(g_player1) + HAR_DIR_HOLD) = HOLD;
    U32(U32(g_player2) + HAR_DIR_HOLD) = HOLD;
    while (!w.done) {
        vs_next_frame(&w);
        struct mouse mouse = mouse_take();
        int32_t key = (int16_t)vs_demo_key(&w, menu_read_players(U32(g_player1), U32(g_player2)));
        int mouse_step;
        key = arena_mouse(&mouse, key, &mouse_step);
        if (mouse_step) vs_change_arena(&w, mouse_step);
        int step1 = arena_step(U32(g_player1), &held1), step2 = arena_step(U32(g_player2), &held2);
        if (step1 < 0 || step2 < 0) vs_change_arena(&w, -1);
        if (step1 > 0 || step2 > 0) vs_change_arena(&w, 1);
        if (vs_handle_key(&w, key) && !U8(g_melee_extra)) U8(g_arena) = POWER_PLANT;
    }

    ICOUNT(20);
    if (refused_by_last()) {
        refuse();
    } else if (I16(g_player2_input) == INPUT_COMPUTER && !U8(g_demo) && U8(g_match_kind) == MATCH && U8(g_fight_left) && U8(g_melee_fought)) {
        ICOUNT(15);
        U8(g_fight_left) = (uint16_t)yes_no_box(0x50, 0x50, 0xF0, 0x87, lang_string(0xD5) /* "...quit this game?" */, 1, 1, VS_CALLBACK) != 0;
    }
    if (U8(g_fight_left)) U8(g_demo) = 0;
    else entering_draw();
    U8(g_simulation) = 0;
}
