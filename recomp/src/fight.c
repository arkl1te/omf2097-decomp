/* fight.cpp - a fight, from the arena's appearance to the last round, and the bars at the top of the
 * screen, rewritten from the recompiled code.
 *
 * fight_run() goes through the steps of a frame one after another: the robots and the round move on by
 * one tick (advance_robots, advance_round, advance_bonuses), the players' input is read and given to the
 * robots (read_input, apply_input), and the frame is drawn, waited for and shown (fight_frame_draw,
 * wait_frame, show_frame). What the loop itself remembers is in struct fight; everything else is in the
 * game's memory. */
#include "dents.h"
#include "elements.h"
#include "har.h"
#include "icepit.h"
#include "mirrors.h"
#include "newsphoto.h"
#include "night.h"
#include "particles.h"
#include "plant.h"
#include "portraits.h"
#include "smoke.h"
#include "presence.h"
#include "rain.h"
#include "sand.h"
#include "shine.h"
#include "stadium.h"
#include "wind.h"
#include "float.h"

enum { FIRE = 1, ICE = 2 };                             /* g_hidden_opponent */
enum { REPLAY_LOADING = 0x01, REPLAY_PAUSED = 0x02, REPLAY_TINTS = 0x10 };     /* g_replay_flags */

#define g_palette_kept (g_screen + SCREEN_PALETTE_KEPT)

/* ---- the bars at the top ------------------------------------------------------------------------- */

#define BAR_WIDTH 100                                   /* one pixel per percent */
enum { BAR1_X = 4, BAR2_X = 216 };

static gptr frame_row(int32_t y) { return U32(g_frame_buffer) + (uint32_t)(y * SCREEN_PITCH); }

/* The colours of a row of both bars: where they are empty, where they are full, and the right edge. */
struct bar_colors { uint8_t empty1, empty2, full1, full2, edge; };

/* Draw a row of both bars. The first one shrinks to the right, the second one to the left. */
static void bars_row(int32_t y, int32_t shown1, int32_t shown2, struct bar_colors c) {
    enum { LEFT_EDGE = 0xB9 };
    ICOUNT(405);
    gptr p = frame_row(y);
    memset(mem + p + BAR1_X, c.empty1, BAR_WIDTH);
    memset(mem + p + BAR2_X, c.empty2, BAR_WIDTH);
    U8(p + BAR1_X) = LEFT_EDGE;
    U8(p + BAR2_X + BAR_WIDTH) = c.edge;
    memset(mem + p + BAR1_X + BAR_WIDTH - shown1, c.full1, (uint32_t)shown1);
    memset(mem + p + BAR2_X, c.full2, (uint32_t)shown2);
}

/* The light and the dark end of the full part of both bars. */
static void bars_ends(int32_t y, int32_t rows, int32_t shown1, int32_t shown2, uint8_t light, uint8_t dark) {
    ICOUNT(32 * rows);
    for (gptr p = frame_row(y); rows--; p += SCREEN_PITCH) {
        if (shown1) {
            U8(p + BAR1_X + BAR_WIDTH - (uint32_t)shown1) = light;
            U8(p + BAR1_X + BAR_WIDTH) = dark;
        }
        if (shown2) {
            U8(p + BAR2_X + (uint32_t)shown2) = dark;
            U8(p + BAR2_X) = light;
        }
    }
}

/* What hits have just cost. Not part of the original, where a bar only shrinks by and by: here it shrinks at once, and what
   was lost stays in another colour for a while and then goes away. A hit that comes meanwhile adds to it, so the damage of a
   combo is seen as a whole. Only this drawing knows of it. */
struct loss {
    int32_t left;                       /* percent, in the last frame */
    int32_t full, end;                  /* the bar's full part, and up to where it shows what was lost */
    int32_t wait;                       /* frames until that begins to go away */
    bool changed;                       /* to be shown again */
};
enum { HEALTH = 0, STAMINA = 2 };
static struct loss losses[4];           /* health and stamina of both players */

/* In a new frame there is `left` of a bar, and the game would show `shown`. */
static void loss_advance(struct loss *l, int32_t left, int32_t shown, bool beaten) {
    enum { STAYS = 24 /* frames: half a second */ };
    int32_t full = shown, end = l->end;
    if (!particles_smooth()) {
        end = full;
    } else {
        if (left < 0) left = 0;
        if (left < full) full = left;
        if (!(U8(g_replay_flags) & REPLAY_PAUSED)) {
            if (left < l->left) l->wait = STAYS;
            else if (l->wait) l->wait--;
            else end--;
            l->left = left;
        }
        if (end < full || beaten) end = full;
    }
    if (full != l->full || end != l->end) l->changed = true;
    l->full = full, l->end = end;
}

/* Draw what was lost next to the full parts of both bars, from where these end. */
static void losses_draw(int32_t y, int32_t rows, const struct loss *l) {
    enum { LIGHT = 0xCF, COLOR = 0xF3, DARK = 0xCC };   /* yellow */
    int32_t lost1 = l[0].end - l[0].full, lost2 = l[1].end - l[1].full;
    for (int32_t row = 0; row < rows; row++) {
        gptr p = frame_row(y + row);
        uint8_t color = row == 0 ? LIGHT : row == rows - 1 ? DARK : COLOR;
        if (lost1) {
            memset(mem + p + BAR1_X + BAR_WIDTH - l[0].end, color, (uint32_t)lost1);
            U8(p + BAR1_X + BAR_WIDTH - (uint32_t)l[0].end) = LIGHT;
        }
        if (lost2) {
            memset(mem + p + BAR2_X + l[1].full, color, (uint32_t)lost2);
            U8(p + BAR2_X + (uint32_t)l[1].end) = DARK;
        }
    }
}

/* Draw both health bars. They move by one percent per frame towards the health there is. */
void health_bars_draw(void) {
    enum { Y = 4, ROWS = 8 };
    ICOUNT(75);
    gptr pilot[2] = {U32(g_pilot1), U32(g_pilot2)};
    int32_t left[2];
    if (!pilot[0] || !pilot[1]) return;
    if (U16(pilot[0] + PILOT_HEALTH) == U16(pilot[0] + PILOT_HEALTH_MAX) && U16(pilot[1] + PILOT_HEALTH) == U16(pilot[1] + PILOT_HEALTH_MAX))
        U16(g_health_shown1) = U16(g_health_shown2) = 100;
    for (uint32_t i = 0; i < 2; i++) {
        gptr shown = g_health_shown1 + 2 * i;
        int32_t health = left[i] = I16(pilot[i] + PILOT_HEALTH) * 100 / I16(pilot[i] + PILOT_HEALTH_MAX);
        if (!U16(shown)) U16(shown) = (uint16_t)health;
        if (!(U8(g_replay_flags) & REPLAY_PAUSED) && health != I16(shown)) {
            U16(shown) = (uint16_t)(U16(shown) + (health < I16(shown) ? -1 : 1));
            U8(g_bars_changed + 2 + i) = 1;
        }
    }
    for (gptr shown = g_health_shown1; shown <= g_health_shown2; shown += 2)
        if (I16(shown) < 0 || I16(shown) > 100) U16(shown) = 0;

    static const struct bar_colors top = {0xB9, 0xB9, 0xB7, 0xB7, 0xBE}, middle = {0xF9, 0xF9, 0xF6, 0xF6, 0xBE},
                                   bottom = {0xBE, 0xBE, 0xB4, 0xB4, 0xBE};
    struct loss *lost = &losses[HEALTH];
    for (uint32_t i = 0; i < 2; i++) loss_advance(&lost[i], left[i], I16(g_health_shown1 + 2 * i), false);
    int32_t shown1 = lost[0].full, shown2 = lost[1].full;
    for (int32_t row = 0; row < ROWS; row++) bars_row(Y + row, shown1, shown2, row == 0 ? top : row == ROWS - 1 ? bottom : middle);
    losses_draw(Y, ROWS, lost);
    bars_ends(Y, ROWS, shown1, shown2, 0xB7, 0xB4);
}

/* How stunned a robot is, in percent of what makes it dizzy. */
static int32_t stun_percent(gptr har) { return (int32_t)((int64_t)(int32_t)(U32(har + HAR_STUN) * 100) * 256 / I32(har + HAR_STUN_MAX)) >> 8; }

/* Draw both stun bars: full while a robot isn't stunned at all. They move by a quarter of the way per
   frame, and blink when little is left; the more stunned, the redder. The two differ a little, as in the
   original. */
void stun_bars_draw(void) {
    enum { Y = 13, ROWS = 4, BLINK_FRAMES = 8 };
    static const uint8_t limits[2][4] = {{60, 70, 78, 87}, {45, 60, 70, 80}};
    ICOUNT(145);
    bool blinks[2];
    uint8_t blink_color[2] = {0xE4, 0xE4};
    int32_t left[2];
    for (uint32_t i = 0; i < 2; i++) {
        int32_t stun = stun_percent(U32(g_player1 + 4 * i));
        blinks[i] = stun > limits[i][0];
        if (blinks[i]) U8(g_bars_changed + 4 + i) = 1;
        for (uint32_t k = 1; k < 4; k++) blink_color[i] += stun > limits[i][k];
        left[i] = 100 - stun;
    }
    U8(g_stun_blink)++;
    if (pilot_beaten(U32(g_pilot1)) || pilot_beaten(U32(g_pilot2))) U8(g_stun_blink) = 0;
    for (uint32_t i = 0; i < 2; i++) {
        gptr shown = g_stun_shown1 + 2 * i, changed = g_bars_changed + 4 + i;
        if (left[i] > 100) left[i] = 100;
        if (left[i] < 0 || I32(U32(g_player1 + 4 * i) + HAR_STUN) < 0 || pilot_beaten(U32(g_pilot1 + 4 * i))) left[i] = 0;
        if (left[i] == 0 || left[i] == 100) {
            U16(shown) = (uint16_t)left[i];
            U8(changed) = 1;
        }
        if (U8(g_replay_flags) & REPLAY_PAUSED) {
            blinks[i] = false;
        } else if (I16(shown) != left[i]) {
            int32_t missing = left[i] - I16(shown);
            if (missing < -2 || missing > 2) U16(shown) = (uint16_t)(I16(shown) + missing / 4);
            else if (i == 0) U16(shown) = (uint16_t)left[i];        /* the second bar stays a little off */
            U8(changed) = 1;
        }
    }

    struct loss *lost = &losses[STAMINA];
    for (uint32_t i = 0; i < 2; i++) loss_advance(&lost[i], left[i], I16(g_stun_shown1 + 2 * i), pilot_beaten(U32(g_pilot1 + 4 * i)));
    int32_t shown1 = lost[0].full, shown2 = lost[1].full;
    bool lit = U8(g_stun_blink) & BLINK_FRAMES;
    struct bar_colors top = {0xB9, 0xB9, 0xE2, 0xE2, 0xBD}, bottom = {0xBD, 0xBD, 0xE0, 0xE0, 0xBD}, middle = {0xF9, 0xF9, 0xF8, 0xF8, 0xBD};
    if (blinks[0] && lit) middle.empty1 = 0xBE, middle.full1 = blink_color[0];
    if (blinks[1] && lit) middle.empty2 = 0xBE, middle.full2 = blink_color[1];
    for (int32_t row = 0; row < ROWS; row++) bars_row(Y + row, shown1, shown2, row == 0 ? top : row == ROWS - 1 ? bottom : middle);
    losses_draw(Y, ROWS, lost);
    bars_ends(Y, ROWS, shown1, shown2, 0xE2, 0xE0);
}

/* ---- names, points and pilots ----------------------------------------------------------------------- */

/* Two texts with a shadow, at the left and at the right edge, `y` from the top. */
static void corner_texts(gptr left, gptr right, int32_t y) {
    enum { SHADOW = 0xF8, COLOR = 0xE7, LEFT = 4, RIGHT = 316 };
    static const struct { int8_t dx, dy; uint8_t color; } passes[] = {{1, 0, SHADOW}, {0, 1, SHADOW}, {0, 0, COLOR}};
    for (int i = 0; i < 3; i++) {
        ICOUNT(38);
        int32_t dx = passes[i].dx, line = y + passes[i].dy;
        font_draw_text(U32(g_font), left, LEFT + dx, line, passes[i].color, 0xFF);
        font_draw_text(U32(g_font), right, RIGHT + dx - 6 * (int32_t)strlen(gstr(right)), line, passes[i].color, 0xFF);
    }
}

/* The same for the first or second player's points; the shadows are drawn in the other order. */
static void points_draw(bool second) {
    enum { SHADOW = 0xF8, COLOR = 0xE7, LEFT = 4, RIGHT = 316, Y = 33 };
    const gptr text = g_points_text;
    ICOUNT(60);
    number_format(text, I32(g_points + 4 * second));
    if (!second && U8(g_demo)) return;
    int32_t x = second ? RIGHT - 6 * (int32_t)strlen(gstr(text)) : LEFT;
    font_draw_text(U32(g_font), text, x, Y + 1, SHADOW, 0xFF);
    font_draw_text(U32(g_font), text, x + 1, Y, SHADOW, 0xFF);
    font_draw_text(U32(g_font), text, x, Y, COLOR, 0xFF);
}

/* Draw everything at the top of the screen, behind the robots: the bars, the pilots' faces, and names and
   points. Only the first player's points are shown against the computer, and in a demo none. */
void status_draw(void) {
    enum { ROBOTS = 0x20 };
    ICOUNT(120);
    gptr pilot1 = U32(g_pilot1), pilot2 = U32(g_pilot2);
    gptr robot1 = lang_string(ROBOTS + I8(pilot1 + PILOT_MODEL)), robot2 = lang_string(ROBOTS + I8(pilot2 + PILOT_MODEL));
    rain_status_begin();
    wind_status_begin();
    stadium_status_begin();
    night_status_begin();
    plant_status_begin();
    smoke_status_begin();
    health_bars_draw();
    stun_bars_draw();
    for (uint32_t i = 0; i < 2; i++)
        if (I16(g_points_shown + 2 * i) != I32(g_points + 4 * i)) U8(g_bars_changed + i) = 1;
    if (U32(g_fight_portraits)) {
        bool added = portraits_in_match();              /* the original wouldn't do it */
        if (added) cost_free_begin();
        ICOUNT(11);
        U16(g_draw_flags) = 0;
        U8(g_draw_level) = 0xFF;
        U8(g_draw_level + 1) = U8(g_draw_level + 2) = 100;
        sprite_draw_plain(U32(g_fight_portraits), 0, 0);
        if (added) cost_free_end();
    }
    U16(g_points_shown) = U16(g_points);
    U16(g_points_shown + 2) = U16(g_points + 4);
    corner_texts(pilot1 + PILOT_NAME, pilot2 + PILOT_NAME, 19);
    corner_texts(robot1, robot2, 26);
    points_draw(false);
    if (U8(U32(g_player2) + HAR_INPUT) != INPUT_COMPUTER) points_draw(true);
    rain_status_end();
    wind_status_end();
    stadium_status_end();
    night_status_end();
    plant_status_end();
    smoke_status_end();
}

/* ---- a fight ------------------------------------------------------------------------------------- */

/* Points at the end of a round. Each kind is shown for a while and then added to the score: a counter for
   the first three, and the frames until the next one goes on. */
struct bonus {
    uint8_t perfect, vitality, finish, wait;
    bool perfect_done, vitality_done, finish_done;
    uint8_t finish_kind;                /* 1 scrapped, 2 destroyed */
};

/* What the loop remembers from one frame to the next. */
struct fight {
    /* the whole fight */
    int16_t round;                      /* from 1 */
    bool ends;                          /* leave the loop after this frame */
    uint8_t speed_wait;                 /* frames until F9 and F10 count again, */
    bool speed_held;                    /* and whether one of them was held in the last one */
    bool shows_fps;
    double started;                     /* for the frames per second */
    /* a round */
    int16_t brightness;                 /* of the fade-in, 0..64 */
    bool result_shown;                  /* YOU WIN or YOU LOSE */
    bool photo_taken;
    int16_t photo_wait;                 /* frames until the photo for the newspaper */
    struct bonus bonus;
};

static bool by_computer(gptr har) { return U8(har + HAR_INPUT) == INPUT_COMPUTER; }
static int32_t rounds_to_win(void) { return U16(g_options2) >> 1 & 3; }              /* one less */
static bool match_won(void) { return I16(g_rounds_won1) > rounds_to_win() || I16(g_rounds_won2) > rounds_to_win(); }
static bool round_decided(void) { return pilot_beaten(U32(g_pilot1)) || pilot_beaten(U32(g_pilot2)); }
static gptr button(uint32_t i) { return BUTTON(U32(g_buttons), i); }
static gptr button_sprite(uint32_t i, uint32_t sprite) { return button(i) + BTN_SPRITES + 0x10 * sprite; }
static void button_start(uint32_t i) { U16(button(i) + BTN_FRAME) = 0, U8(button(i) + BTN_FLAGS) |= 1; }
static void copy_palette(gptr to, gptr from) { gmemcpy(to, from, PALETTE_SIZE); }

/* Screen animations of an arena, by button. */
enum { ANIM_FIRE_PIT = 5, ANIM_ROUND = 6, ANIM_ROUND_NUMBER = 7, ANIM_YOU_LOSE = 8, ANIM_YOU_WIN = 9, ANIM_FIGHT = 10, ANIM_READY = 11,
       ANIM_HIDDEN = 12 };

/* ---- before the first round ---------------------------------------------------------------------- */

/* What points are multiplied by: more the better the computer is or the harder the tournament. */
static void choose_points_factor(void) {
    static const uint8_t by_level[] = {20, 40, 60, 80, 100, 150, 200}, by_difficulty[] = {50, 100, 150, 200};
    ICOUNT(35);
    uint32_t level = U8(g_cpu_level), difficulty = U16(U32(g_pilot1) + PILOT_DIFFICULTY) >> 11 & 7;
    if (level < 7) U32(g_points_factor) = by_level[level];
    if (U8(g_match_kind) == TOURNAMENT) U32(g_points_factor) = difficulty < 4 ? by_difficulty[difficulty] : 50;
    if (!by_computer(U32(g_player1)) && !by_computer(U32(g_player2))) U32(g_points_factor) = 100;
}

static void append(gptr text, gptr more) { gstrcpy(text + (uint32_t)strlen(gstr(text)), more); }

/* The file of a recording that is played: in the folder given on the command line, or in the game's. */
static void play_recording(void) {
    ICOUNT(60);
    gptr path = g_message_buffer;
    if (!U32(g_play_name)) str_assign(g_play_name, 0x8087D /* "LAST.REC" */);
    if (U32(g_play_folder)) {
        gstrcpy(path, U32(g_play_folder));
        if (U8(path + (uint32_t)strlen(gstr(path)) - 1) != '\\') append(path, 0x80886 /* "\" */);
        append(path, U32(g_play_name));
        if (file_exists(path)) {
            recording_open(g_record_mode, path);
            return;
        }
    }
    if (file_exists(U32(g_play_name))) {
        gstrcpy(path, g_data_path);
        append(path, U32(g_play_name));
        recording_open(g_record_mode, path);
        return;
    }
    call_guest_cdecl(w_sprintf, 3, path, lang_string(0xA8), U32(g_play_name));
    fatal_error(path, 0x307, 0x80888 /* "fight.cpp" */);
}

static void start_recordings(void) {
    ICOUNT(25);
    recording_close(g_record_mode);
    if (U8(g_recording)) {
        gstrcpy(g_message_buffer, g_data_path);
        append(g_message_buffer, 0x80874 /* "last.rec" */);
        recording_create(g_record_mode, g_message_buffer);
    }
    U32(g_rand_seed_count) = U32(g_net_frame);
    if (U8(g_playing)) play_recording();
}

/* Make the second pilot Fire or Ice. */
static void make_hidden_opponent(void) {
    static const struct hidden {
        uint16_t name;
        int16_t moves[6];                               /* 0xCA..: how much it likes each kind of move, */
        int16_t jumps, forward, back;                   /* and to jump and walk */
        uint8_t model, agility, power, endurance;
        int16_t skill;
        uint32_t factor;                                /* of the points */
    } hidden[2] = {
        {0xBE /* FIRE */, {50, 20, 10, -5, 10, 10}, -20, 100, 10, 5, 26, 24, 30, 130, 5},
        {0xBF /* ICE */, {50, 50, 20, 2, 20, 20}, 0, 10, 100, 1, 30, 30, 33, 170, 10},
    };
    uint32_t which = U8(g_hidden_opponent);
    if (which != FIRE && which != ICE) return;
    ICOUNT(80);
    const struct hidden *h = &hidden[which - 1];
    gptr pilot = U32(g_pilot2);
    gstrcpy(pilot + PILOT_NAME, lang_string(h->name));
    for (uint32_t i = 0; i < 6; i++) U16(pilot + PILOT_LIKES + 2 * i) = (uint16_t)h->moves[i];
    U16(pilot + PILOT_LIKES_JUMPS) = (uint16_t)h->jumps;
    U16(pilot + PILOT_LIKES_FORWARD) = (uint16_t)h->forward;
    U16(pilot + PILOT_LIKES_BACK) = (uint16_t)h->back;
    U8(pilot + PILOT_MODEL) = h->model;
    U16(pilot + PILOT_ABILITIES) = (uint16_t)((U16(pilot + PILOT_ABILITIES) & 0xC000) | h->power << 7 | h->agility);
    U8(pilot + PILOT_ENDURANCE) = (U8(pilot + PILOT_ENDURANCE) & 0x80) | h->endurance;
    U16(pilot + PILOT_SKILL) = (uint16_t)h->skill;
    U16(pilot + PILOT_BLOCKS) = (uint16_t)h->skill;
    if (which == ICE) U16(pilot + PILOT_DRAW_FLAGS) = 0x400;
    U8(pilot + PILOT_ENHANCED + h->model) = 3;
    U32(g_points_factor) *= h->factor;
}

static void robot_delete(gptr slot) {
    gptr har = U32(slot);
    ICOUNT(7);
    if (har) call_guest(w_operator_delete, har_free(har), 0, 0, 0);
}

static void robots_create(int32_t line, gptr file) {
    ICOUNT(24);
    for (uint32_t second = 0; second < 2; second++) {
        gptr har = call_guest(w_operator_new, HAR_SIZE, 0, 0, 0);
        U32(g_player1 + 4 * second) = har ? har_init(har, second) : 0;
    }
    if (!U32(g_player1) || !U32(g_player2)) fatal_message(0xA7, line, file);
}

static void portraits_free(void) {
    if (!U32(g_fight_portraits)) return;
    ICOUNT(6);
    call_guest(w_operator_delete, sprite_free(U32(g_fight_portraits)), 0, 0, 0);
    U32(g_fight_portraits) = 0;
}

/* The picture of a pilot: its photo in a tournament. In other games those of the game's own pilots (portraits.c), which have to be
   freed again; Fire and Ice have none. */
static gptr portrait_of(uint32_t second) {
    gptr pilot = U32(g_pilot1 + 4 * second);
    if (!portraits_in_match()) return U32(pilot + PILOT_PHOTO);
    return second && U8(g_hidden_opponent) ? 0 : portrait_load(U8(pilot + PILOT_NUMBER));
}
static void portrait_done_with(gptr photo) {
    if (photo && portraits_in_match()) call_guest(w_operator_delete, sprite_free(photo), 0, 0, 0);
}

/* The pilots' faces are shown between the bars, in the original only in tournaments. Draw them over the arena, and make a
   sprite of what that changed; the lower half of the frame buffer has the arena without them. */
static void portraits_create(void) {
    enum { REDUCED = 70 /* percent */, Y = 5, X1 = 0x6B, X2 = 0xD5, LINES = 40, GRAB_LINES = 50 };
    gptr frame = U32(g_frame_buffer), arena = frame + FRAME_SIZE / 2;
    portraits_free();                                   /* those of the fight before a hidden opponent came */
    ICOUNT(60 + SCREEN_PITCH * (6 + LINES * 17) + FRAME_SIZE / 5);
    gptr portraits = call_guest(w_operator_new, 0x10, 0, 0, 0);
    if (portraits) portraits = sprite_init(portraits);
    U32(g_fight_portraits) = portraits;
    if (!portraits) fatal_message(0xA7, 0x376, 0x8089C /* "fight.cpp" */);
    gptr photo = portrait_of(1);
    if (photo) {
        U16(g_draw_flags) = 1;                          /* mirrored */
        sprite_draw_reduced(photo, X2, Y, REDUCED, REDUCED);
    }
    portrait_done_with(photo);
    photo = portrait_of(0);
    if (photo) {
        U16(g_draw_flags) = 0;
        sprite_draw_reduced(photo, X1, Y, REDUCED, REDUCED);
    }
    portrait_done_with(photo);
    for (uint32_t i = 0; i < SCREEN_PITCH * LINES; i++)
        if (U8(frame + i) == U8(arena + i)) U8(frame + i) = 0;
    memset(mem + frame + SCREEN_PITCH * LINES, 0, FRAME_SIZE - SCREEN_PITCH * LINES);
    sprite_grab(U32(g_fight_portraits), 0, 0, SCREEN_PITCH, GRAB_LINES);
}

/* May a hidden opponent be called in this fight in the Fire Pit? Only against the computer and without a
   tournament: Fire from level 4 on, and Ice, while fighting Fire, on the highest level. */
static bool hidden_possible(void) {
    ICOUNT(30);
    uint32_t level = U8(g_cpu_level), hidden = U8(g_hidden_opponent);
    if (level < 4 || (hidden == FIRE && level <= 5) || (hidden == ICE && level == 6)) return false;
    return U8(g_match_kind) != TOURNAMENT && by_computer(U32(g_player2)) && !U8(g_demo);
}

/* Fade to the arena. The palette of the robots is kept aside meanwhile, as the menu's is still shown. In
   the Fire Pit the background changes with Fire and Ice. */
static void draw_background(void) {
    uint32_t hidden = U8(g_hidden_opponent);
    bool fire_pit = arena_base() == ARENA_FIRE_PIT;
    ICOUNT(50);
    if (!hidden) {
        copy_palette(g_palette_faded, g_robot_palette);
        copy_palette(g_robot_palette, g_palette_kept);
        copy_palette(g_palette_kept, g_palette_faded);
        if (!U8(g_playing)) palette_fade_out(g_screen);
        copy_palette(g_robot_palette, g_palette_kept);
        if (U8(g_arena) == ARENA_ICE_PIT) ice_pit_put_out_torches(U32(g_buttons));
        if (U8(g_hidden_beaten) && fire_pit) {
            U8(g_hidden_possible) = 0;
            U16(button(0) + BTN_KIND) = 0;
            sprite_draw(button_sprite(ANIM_FIRE_PIT, 1), 0, 0);
        }
        return;
    }
    buttons_use_script(U32(g_buttons), hidden);
    if (!fire_pit) return;
    sprite_draw(button_sprite(ANIM_FIRE_PIT, 0), 0, 0);
    if (U8(g_cpu_level) <= 5 || hidden == ICE) sprite_draw(button_sprite(ANIM_FIRE_PIT, 1), 0, 0);
    U16(button(0) + BTN_KIND) = 0;
    if (hidden == ICE) {
        U16(button(ANIM_FIRE_PIT) + BTN_KIND) = 1;
        U8(button(ANIM_FIRE_PIT) + 0x376) = 0xFF;
        sprite_draw(button_sprite(ANIM_FIRE_PIT, 2), 0, 0);
    }
}

/* Arenas can colour the robots, as Fire and Ice do. */
static void tint_robots(void) {
    enum { FIRST = 1, FIRST_ROBOT = 0x2F, BOTH = 0x5F };
    uint32_t arena = arena_base(), color = U8(g_arena_tint_colors + arena), hidden = U8(g_hidden_opponent);
    if (!color) return;
    ICOUNT(55);
    U8(g_brightness) = 63;
    gptr rgb = g_robot_palette + 3 * color;
    palette_tint(g_screen, U8(rgb), U8(rgb + 1), U8(rgb + 2), U8(g_arena_tint_levels + arena), FIRST, BOTH, 1);
    if (hidden == FIRE) palette_tint(g_screen, 63, 35, 0, 0x10, FIRST, FIRST_ROBOT, 1);
    if (hidden == ICE) palette_tint(g_screen, 0, 20, 63, 0x13, FIRST, FIRST_ROBOT, 1);
    gmemcpy(g_robot_palette, g_screen + SCREEN_PALETTE_WORK, 3 * 0x60);
}

/* Moves that need the Fire Pit call the hidden opponent: they can't be started by the computer, nor by a
   player where there is none to call. */
static void forbid_calling(gptr har) {
    ICOUNT(1 + 7 * MOVES);
    for (uint32_t i = 0; i < MOVES; i++) {
        gptr needs = MOVE(har, i) + MOVE_NEEDS;
        if (U8(needs) & 8 << ARENA_FIRE_PIT) ICOUNT(4), U8(needs) |= 2;
    }
}

/* Set up the fight: the opponent if it is a hidden one, both robots, the arena, and everything about them
   that changes in a fight. */
static void prepare_fight(struct fight *f) {
    loading_begin();
    ICOUNT(290 + FRAME_SIZE / 4 + FRAME_SIZE / 8);
    gptr pilot1 = U32(g_pilot1), pilot2 = U32(g_pilot2);
    U16(U32(g_player1) + HAR_JUMP_FLAGS) |= 4;
    U16(U32(g_player2) + HAR_JUMP_FLAGS) |= 4;
    U32(g_net_frame) = 1;
    start_recordings();
    net_end_frame();
    random_seed(0);
    U8(g_hidden_possible) = 0;
    U8(g_hidden_called) = 0;
    f->round = 1;
    U8(g_hidden_appears) = 0;
    make_hidden_opponent();
    U16(g_rounds_won1) = 0;
    U16(g_rounds_won2) = 0;
    copy_palette(g_palette_kept, g_robot_palette);
    U16(g_redraw_all) = 1;
    U32(g_freeze) = 0;

    robot_delete(g_player1);
    robot_delete(g_player2);
    robots_create(0x359, 0x80892 /* "fight.cpp" */);
    gptr har1 = U32(g_player1), har2 = U32(g_player2);
    bool hidden = U8(g_hidden_opponent);
    if (!hidden) U8(g_replay_flags) |= REPLAY_LOADING;
    U16(g_load_progress) = 0;
    arena_start(har1, har2);
    if (U8(g_demo)) U8(har1 + HAR_INPUT) = INPUT_COMPUTER;
    robot_palette_build(pilot1, 0);
    if (!hidden) robot_palette_build(pilot2, 1);
    blend_table_build();
    sound_apply_volumes();
    frame_restore(U32(g_buttons));
    gmemcpy(U32(g_frame_buffer) + FRAME_SIZE / 2, U32(g_frame_buffer), FRAME_SIZE / 2);
    if (U8(g_match_kind) == TOURNAMENT || portraits_in_match()) portraits_create();
    frame_restore(U32(g_buttons));
    U8(g_replay_flags) &= (uint8_t)~REPLAY_LOADING;
    palette_build_luminance(g_screen);
    if (arena_base() == ARENA_FIRE_PIT) U8(g_hidden_possible) = hidden_possible();
    draw_background();
    for (uint32_t i = 0; i < 2; i++)
        for (uint32_t k = 0; k < 3; k++) anim_recolor(MOVE(U32(g_player1 + 4 * i), MOVE_SCRAP + k));
    plant_shadow_draw();
    frame_save(U32(g_buttons));
    palette_set_brightness(g_screen, 0, 0, 0xFF);
    gmemcpy(U32(g_back_buffer), U32(g_frame_buffer), FRAME_SIZE);
    U8(0x8E492) |= 0x40;
    bios_keys_drop();
    f->started = dbl_from_uint((uint32_t)get_ticks());
    tint_robots();

    particles_prepare();
    dents_prepare();
    rain_begin();
    wind_begin();
    stadium_begin();
    night_begin();
    plant_begin();
    smoke_begin();
    mirrors_begin();
    shine_begin();
    elements_begin();
    sand_begin();
    U32(g_screen + SCREEN_FRAMES) = 0;
    for (uint32_t i = 0; i < 2; i++) {
        gptr pilot = i ? pilot2 : pilot1;
        U16(pilot + PILOT_DAMAGE_DONE) &= 0xF000;
        U16(pilot + PILOT_HITS) &= 0xFE00;
        U16(pilot + 0xA4) &= 0xF000;
    }
    har_prepare_moves(har1);
    har_prepare_moves(har2);
    bool can_call = by_computer(har2) && I16(g_player1_input) != INPUT_COMPUTER &&
                    (U8(g_cpu_level) > 5 || (U8(g_cpu_level) >= 4 && U8(g_hidden_opponent) != FIRE));
    if (!can_call) forbid_calling(har1);
    forbid_calling(har2);
    U8(g_net_sync + 5) = U8(g_net_sync + 6) = 0;
    U8(g_net_sync + 41) = U8(g_net_sync + 42) = 0;
    U8(g_net_sync + 4) = U8(g_net_sync + 40) = (uint8_t)(rounds_to_win() + 1);
    loading_end();
}

/* ---- the start of a round ------------------------------------------------------------------------ */

/* Load the voice that announces this round. The arena's sounds 3 to 9 are the numbers. */
static void load_round_sounds(struct fight *f) {
    enum { FIGHT = 10, ROUND = 16, NUMBERS = 22, SOUND_SIZE = 0x14 };
    ICOUNT(110);
    sample_release(g_sound_table + FIGHT * SOUND_SIZE);
    sample_release(g_sound_table + ROUND * SOUND_SIZE);
    for (uint32_t i = 0; i < 7; i++) sample_release(g_sound_table + (NUMBERS + i) * SOUND_SIZE);
    if (U8(g_match_kind) == TOURNAMENT || !rounds_to_win()) {
        sound_load(FIGHT);
    } else {
        sound_load(ROUND);
        sound_load((uint32_t)(f->round + NUMBERS));
    }
    gptr sounds = U32(g_buttons) + SCREEN_SOUNDS;
    U8(sounds + 14) = FIGHT;
    U8(sounds + 15) = ROUND;
    for (uint32_t i = 0; i < 7; i++) U8(sounds + 3 + i) = (uint8_t)(NUMBERS + 1 + i);
}

/* Put a robot where it starts, unhurt. */
static void place_robot(uint32_t second) {
    enum { X1 = 110, X2 = 210, GROUND_Y = 190 };
    gptr har = U32(g_player1 + 4 * second), pilot = U32(g_pilot1 + 4 * second);
    U16(pilot + PILOT_HEALTH) = U16(pilot + PILOT_HEALTH_MAX);
    U16(har + HAR_COMBO) &= 0xFC00;
    U8(har + HAR_CHAIN) &= 0x80;
    U32(har + HAR_STUN) = 0;
    U32(har + HAR_X) = (second ? X2 : X1) << 8;
    U32(har + HAR_Y) = GROUND_Y << 8;
    U8(har + HAR_STATE) = STATE_STAND;
    U32(har + HAR_TICK) = 0;
    har_face(har, second);
    I32(har + HAR_AI_SKILL) = I16(pilot + PILOT_SKILL);
    I32(har + HAR_AI_BLOCKS) = I16(pilot + PILOT_BLOCKS);
}

/* Set up a round. Without a connection in a network game there is none: returns false. */
static bool start_round(struct fight *f) {
    enum { WAIT = 80 };
    netmsg_store(g_net_sync);
    netmsg_store(g_net_sync + 36);
    load_round_sounds(f);
    ICOUNT(165);
    gptr arena = U32(g_buttons);
    f->result_shown = false;
    f->photo_taken = false;
    f->photo_wait = 2;
    f->brightness = 0;
    memset(&f->bonus, 0, sizeof f->bonus);
    U8(g_fight_left) = 0;
    U32(g_fight_over) = 0;
    arena_shake(arena, -1, -1);
    U8(arena + ARENA_FLAGS) &= 0xFD;
    U32(g_fight_wait) = WAIT;
    for (uint32_t i = 0; i < 2; i++) {
        gptr har = U32(g_player1 + 4 * i);
        U8(U32(g_pilot1 + 4 * i) + PILOT_FLAGS) &= 0xF9;       /* neither scrapped nor destroyed */
        U32(har + HAR_TARGET_X) = 0;
        U32(har + HAR_TARGET_Y) = 0;
        U32(har + HAR_DIR_HOLD) = 0;
        U8(har + HAR_PUSHED) &= 0xF7;
        for (uint32_t k = 0; k < 3; k++) arena_objects_disable(arena, 0, MOVE(har, MOVE_SCRAP + k));
        place_robot(i);
    }
    arena_objects_disable_all(arena);
    particles_clear();
    round_lamps_show();
    memset(mem + g_bars_changed, 1, 6);
    memset(losses, 0, sizeof losses);
    voices_stop_all();
    U8(g_pause_allowed) = 1;
    if (U8(g_net_lost)) {
        memset(mem + U32(g_back_buffer), 0, FRAME_SIZE);
        U8(g_net_lost) = 0;
        return false;
    }
    netmsg_store(g_net_sync);
    netmsg_store(g_net_sync + 36);
    return true;
}

/* ---- the steps of a frame ------------------------------------------------------------------------ */

/* A tick of the robots: what they do, where they go and what they hit. */
static void advance_robots(void) {
    ICOUNT(60);
    gptr har1 = U32(g_player1), har2 = U32(g_player2);
    har_update_state(har1);
    har_update_state(har2);
    har_tick(har1);
    har_tick(har2);
    har_clamp_to_arena(har1);
    har_clamp_to_arena(har2);
    hars_push_apart(har1, har2);
    if (by_computer(har1)) har_recover_moves(har1);
    if (by_computer(har2)) har_recover_moves(har2);
    har_update_state(har1);
    har_update_state(har2);
    hars_check_hits();
    har_update_state(har1);
    har_update_state(har2);
}

/* Queue what the players press, and what the computer wants if `computer_too`. */
static void read_input(bool computer_too) {
    ICOUNT(8);
    joystick_read(U32(g_controls));
    har_poll_input(U32(g_player1), computer_too);
    har_poll_input(U32(g_player2), computer_too);
}

/* End the network's frame and give the robots the input that belongs to it. The random numbers restart
   from the frame number, so that both sides of a network game see the same; every 60 frames they compare
   a checksum of the robots. */
static void apply_input(void) {
    enum { CHECK_EVERY = 60, SNAPSHOT_SIZE = 0x3C, EVENT_CHECKSUM = 0x12 };
    ICOUNT(50);
    gptr har1 = U32(g_player1), har2 = U32(g_player2);
    random_seed(U32(g_net_frame));
    if (U32(g_net_frame) % CHECK_EVERY == 0) {
        ICOUNT(14);
        gptr snapshot = stack_alloc(SNAPSHOT_SIZE + 8), event = snapshot + SNAPSHOT_SIZE;
        netmsg_snapshot_players(snapshot);
        U32(event + 4) = 4;                             /* a byte; the original sends three more, left to chance */
        U32(event) = data_checksum(snapshot, SNAPSHOT_SIZE);
        event_send(EVENT_CHECKSUM, U8(har1 + HAR_PLAYER), event);
        stack_free(SNAPSHOT_SIZE + 8);
    }
    net_end_frame();
    U32(g_net_frame)++;
    har_read_inputs(har1);
    har_read_inputs(har2);
    har_control(har1);
    har_control(har2);
    U8(har1 + HAR_JUMP_FLAGS) &= 0xEF;
    U8(har2 + HAR_JUMP_FLAGS) &= 0xEF;
}

/* Come back from a pause, a page of help or the menu to a fight whose picture they have covered. */
static void show_fight_again(void) {
    fight_frame_show();
    dirty_mark_rect(0, 0, SCREEN_PITCH, 200);
}

static void escape_menu(struct fight *f) {
    ICOUNT(35);
    gptr controls = U32(g_controls);
    uint32_t seed_count = U32(g_rand_seed_count);
    U8(g_replay_flags) |= REPLAY_PAUSED;
    fight_frame_draw();
    if (U8(controls + 8) == U32(g_local_player)) {
        U8(0x905ED) = 1;
        fight_menu(0x1E5C8 /* fight_frame_draw */);
        net_wait_reply();
        if (U8(g_fight_left) == 1) f->ends = true;
        else if (U8(g_net_mode) != 1) delay_ticks(500);
    } else {
        net_wait_ready();
    }
    net_flush_frames();
    show_fight_again();
    menu_input_read(U32(g_controls), 100);
    U8(g_replay_flags) &= (uint8_t)~REPLAY_PAUSED;
    U32(g_rand_seed_count) = seed_count;
}

/* The keys that aren't for the robots. */
static void handle_keys(struct fight *f) {
    enum { KEY_F9 = 0xDB, KEY_F10 = 0xDC, KEY_PAUSE = 0x3F9, SCAN_ALT = 56, SCAN_F = 33, SCAN_T = 20, SCAN_F9 = 67, SCAN_F10 = 68, HELP_FIGHT = 9 };
    ICOUNT(35);
    menu_cheats(U32(g_controls));
    int32_t key = I16(U32(g_controls) + 4);
    bool fighting = !U32(g_fight_wait) && !U32(g_fight_over);
    U32(g_screen + SCREEN_FRAMES)++;
    if (U8(g_key_down + SCAN_ALT) && U8(g_key_down + SCAN_F) && U8(g_key_down + SCAN_T)) {
        f->shows_fps = true;
        U32(g_screen + SCREEN_FRAMES) = 0;
        f->started = dbl_from_uint((uint32_t)get_ticks());
    }
    bool speed_key = key == KEY_F9 || key == KEY_F10, held = U8(g_key_down + SCAN_F9) || U8(g_key_down + SCAN_F10);
    if (FIXED && held && !f->speed_held) f->speed_wait = 0;
    f->speed_held = held;
    if (speed_key && !f->speed_wait) {
        ICOUNT(10);
        uint32_t most = FIXED ? 10 : 19;                /* above 10 nothing gets faster */
        if (key == KEY_F10 && ++U32(g_settings_speed) > most) U32(g_settings_speed) = most;
        if (key == KEY_F9 && U32(g_settings_speed)) U32(g_settings_speed)--;
        U16(g_game_speed) = U16(g_settings_speed);
    }
    /* Once per press: not for the repeats of a held key, of which one can still come after it was released. The original
       never counts down, so there the first time is the only one. */
    if (speed_key || (FIXED && f->speed_wait && held)) f->speed_wait = 2;
    else if (FIXED && f->speed_wait) f->speed_wait--;
    if ((key == KEY_PAUSE || key == KEY_F1) && fighting) {
        ICOUNT(12);
        U8(g_replay_flags) |= REPLAY_PAUSED;
        if (key == KEY_PAUSE) {
            fight_pause();
            show_fight_again();
        } else {
            help_show(0x1E5C8 /* fight_frame_draw */, HELP_FIGHT);
            fight_frame_show();
        }
        delay_ticks(500);
        U8(g_replay_flags) &= (uint8_t)~REPLAY_PAUSED;
    }
    if (key == KEY_ESCAPE && U8(g_demo)) {
        U8(g_demo) = 0;
        f->ends = true;
        U8(g_fight_left) = 1;
    } else if (key == KEY_ESCAPE && fighting) {
        escape_menu(f);
    }
}

/* Before a round: fade in, and announce it. */
static void count_down(struct fight *f) {
    enum { SHOW_FIGHT = 20, SHOW_ROUND = 60, FULL = 64 };
    ICOUNT(35);
    U8(g_replay_flags) &= (uint8_t)~REPLAY_TINTS;
    U8(U32(g_player1) + HAR_STATE) = STATE_STAND;
    U8(U32(g_player2) + HAR_STATE) = STATE_STAND;
    int32_t left = (int32_t)--U32(g_fight_wait);
    f->brightness = left ? (int16_t)(f->brightness + 4) : FULL;
    if (f->brightness > FULL) {
        f->brightness = FULL;
    } else if (left) {
        U8(g_brightness) = (uint8_t)f->brightness;
        palette_tint(g_screen, 0, 0, 0, FULL - f->brightness, 0, 0xFF, 0);
    }
    empty_function2();
    empty_function2();
    if (left == SHOW_FIGHT) button_start(ANIM_FIGHT);
    if (left != SHOW_ROUND) return;
    if (!rounds_to_win() || U8(g_match_kind) != MATCH) {
        button_start(ANIM_READY);
        return;
    }
    /* The script of the number: its letters are the sprites, a digit after "s0" the sound. */
    button_start(ANIM_ROUND);
    button_start(ANIM_ROUND_NUMBER);
    ICOUNT(30);
    gptr script = U32(button(ANIM_ROUND_NUMBER) + BTN_SCRIPT);
    for (uint32_t i = 0; i < 8; i++) str_replace_char(script, 'A' + i, (uint32_t)('A' + f->round - 1));
    for (gptr p = script; U8(p); p++) {
        ICOUNT(20);
        if (U8(p) != 's' || U8(p + 1) != '0') continue;
        U8(p + 2) = (uint8_t)('2' + f->round);
        break;
    }
}

/* One of the players has just been beaten. */
static void decide_round(struct fight *f) {
    enum { TICKS = 80, SHAKE = 30 };
    ICOUNT(55);
    U32(g_fight_over) = TICKS;
    arena_objects_end_flagged(U32(g_buttons));
    palette_set_all(g_screen, g_robot_palette);
    U16(g_shake) = SHAKE;
    f->round++;
    if (pilot_beaten(U32(g_pilot1))) {
        U8(g_net_sync + 41)++;
        U16(g_rounds_won2)++;
        U8(g_net_sync + 6)++;
    }
    if (pilot_beaten(U32(g_pilot2))) {
        if (arena_base() == ARENA_FIRE_PIT && U8(g_hidden_opponent)) U8(g_hidden_beaten) = 1;
        U8(g_net_sync + 5)++;
        U16(g_rounds_won1)++;
        U8(g_net_sync + 42)++;
    }
    round_lamps_show();
}

static bool person_won(uint32_t second) {
    uint32_t input = U8(U32(g_player1 + 4 * second) + HAR_INPUT);
    return !pilot_beaten(U32(g_pilot1 + 4 * second)) && input != INPUT_COMPUTER && input != INPUT_NETWORK;
}

/* What happens around the robots: the start of a round, its end, and the ticks after that. */
static void advance_round(struct fight *f) {
    enum { SHOW_RESULT = 70, SHAKE_MAX = 25 };
    ICOUNT(20);
    if (I32(g_fight_wait) > 0) count_down(f);
    else U8(g_replay_flags) |= REPLAY_TINTS;

    int32_t left = I32(g_fight_over);
    if (left > 0) {
        ICOUNT(15);
        if (left == SHOW_RESULT && !f->result_shown) {
            f->result_shown = true;
            button_start(person_won(0) || person_won(1) ? ANIM_YOU_WIN : ANIM_YOU_LOSE);
        }
        delay_ticks((int16_t)(U16(g_shake) * 3));
        U32(g_fight_over)--;
        if (I16(g_shake) > SHAKE_MAX) U16(g_shake) = SHAKE_MAX;
        if (U16(g_shake)) U16(g_shake)--;
    } else if (round_decided() && !f->result_shown) {
        decide_round(f);
    }
    if (U32(g_fight_over) == 1) f->ends = true;
    if (U8(g_hidden_appears) && U8(g_hidden_possible)) U8(button(ANIM_HIDDEN) + BTN_FLAGS) |= 1;
}

/* Let the time of a frame go by: more below full speed, and more as a hit lands (the HIT PAUSE setting). */
static void wait_frame(void) {
    enum { FULL_SPEED = 10, STOP = 100 };
    ICOUNT(20);
    if (I16(g_game_speed) < FULL_SPEED) {
        if (!U8(g_net_mode)) read_input(false);
        delay_ticks((int16_t)((FULL_SPEED - U16(g_game_speed)) * 5));
    }
    int32_t freeze = I32(g_freeze);
    if (freeze < 0) {
        I32(g_freeze) = -freeze;                        /* a hit: stop in the next frame, once this one has been shown */
    } else if (freeze) {
        ICOUNT(6);
        if (freeze == STOP) {
            I32(g_freeze) = 0;
            delay_ticks((int16_t)(U16(g_hit_pause) * 24));
        }
        I32(g_freeze) -= U32(g_fight_over) ? 2 : 4;
        if (I32(g_freeze) < 2) I32(g_freeze) = 0;
    }
}

/* Show the frame: what has changed of the arena, and of the bars. */
static void show_frame(void) {
    enum { FIRST_BAR = 2 };             /* in g_bars_changed, in the same order as `losses` */
    static const struct { uint8_t bar; int16_t x0, y0, x1, y1; } parts[] = {
        {4, 4, 13, 105, 17}, {5, 216, 13, 317, 17},     /* stun */
        {2, 4, 4, 105, 12}, {3, 216, 4, 317, 12},       /* health */
        {0, 4, 33, 76, 40}, {1, 244, 33, 316, 40},      /* points */
    };
    ICOUNT(35);
    for (uint32_t i = 0; i < 6; i++) {
        struct loss *lost = parts[i].bar >= FIRST_BAR ? &losses[parts[i].bar - FIRST_BAR] : NULL;
        bool changed = U8(g_bars_changed + parts[i].bar), only_lost = !changed && lost && lost->changed;
        if (lost) lost->changed = false;
        if (!changed && !only_lost) continue;
        if (only_lost) cost_free_begin();               /* the original wouldn't do it */
        ICOUNT(8);
        screen_copy_rect(g_screen, parts[i].x0, parts[i].y0, parts[i].x1, parts[i].y1);
        if (only_lost) cost_free_end();
        U8(g_bars_changed + parts[i].bar) = 0;
    }
    if (U16(g_redraw_all)) screen_present_all();
    else frame_present();
    anim_table_new_frame(U32(g_anim_table));
    if (I16(g_game_speed) < 8 && !U8(g_net_mode)) read_input(false);
}

/* For the developers (Alt+F+T): the frame number, and frames per second over the last 30 frames and since
   the keys were pressed. */
static void show_fps(struct fight *f) {
    enum { TIMES = 30, Y = 193 };
    ICOUNT(40);
    gptr text = g_message_buffer;
    gmemcpy(g_frame_times, g_frame_times + 4, 4 * (TIMES - 1));
    U32(g_frame_times + 4 * (TIMES - 1)) = (uint32_t)get_ticks();
    if (U32(g_screen + SCREEN_FRAMES) > 10) {
        ICOUNT(35);
        double elapsed = dbl_sub(dbl_from_uint((uint32_t)get_ticks()), f->started);
        int32_t since = dbl_to_int(dbl_div(dbl_mul(dbl_from_uint(U32(g_screen + SCREEN_FRAMES)), 100.0), elapsed));
        int32_t recent = dbl_to_int(dbl_div(100.0 * TIMES, dbl_from_uint((uint32_t)get_ticks() - U32(g_frame_times))));
        call_guest_cdecl(w_sprintf, 5, text, 0x808A6 /* "C:%i  SHORT TERM FPS:%i  LONG TERM FPS:%i\n" */, I16(g_net_frame), recent, since);
    }
    font_draw_text(U32(g_font), text, 0, Y, 0xE7, 0xFF);
    screen_copy_rect(g_screen, 0, Y, (int32_t)strlen(gstr(text)) * 6, Y + 6);
}

/* ---- points at the end of a round ----------------------------------------------------------------- */

static void show_bonus(uint32_t text, int32_t points, bool add) {
    ICOUNT(20);
    har_show_points(U32(g_player1), lang_string((int32_t)text), (uint32_t)points, add ? 0xFF : 0);
}

/* A player who has beaten the computer gets points for not having been hit, for the health left, and for
   scrapping or destroying the robot. One after another each is shown, stays for a while, and is then
   added; meanwhile the round doesn't end. */
static void advance_bonuses(struct fight *f) {
    enum { TEXT_PERFECT = 0xCC, TEXT_VITALITY = 0xCD /* 0xCE scrap, 0xCF destruction */, HOLD = 29 };
    gptr har1 = U32(g_player1), pilot1 = U32(g_pilot1);
    struct bonus *b = &f->bonus;
    ICOUNT(30);
    if (by_computer(har1) || !by_computer(U32(g_player2)) || I32(g_fight_over) > 30 || !U32(g_fight_over) || U8(g_demo)) return;
    if (b->vitality_done && b->perfect_done && !b->finish && !b->wait) return;

    if (pilot_beaten(pilot1)) {
        b->perfect_done = b->vitality_done = b->finish_done = true;
    } else {
        ICOUNT(50);
        int32_t health = I16(pilot1 + PILOT_HEALTH), max = I16(pilot1 + PILOT_HEALTH_MAX), factor = I32(g_points_factor);
        U32(g_fight_over) = HOLD;
        if (max != health) {
            b->perfect_done = true;
        } else if (!b->perfect && !b->perfect_done) {
            b->perfect = 52;
            b->wait = 20;
        }
        if (!health) b->vitality_done = true;
        else if (!b->vitality && !b->vitality_done) b->vitality = 52;

        if (b->perfect == 51) show_bonus(TEXT_PERFECT, factor * 2000, false);
        if (b->vitality == 51) show_bonus(TEXT_VITALITY, health * 100 / max * factor * 20, false);
        if (b->finish == 101) show_bonus(TEXT_VITALITY + b->finish_kind, factor * 1000 * b->finish_kind, false);
        if (b->perfect == 1 && !b->perfect_done) {
            show_bonus(TEXT_PERFECT, factor * 2000, true);
            b->perfect = 0;
            b->perfect_done = true;
            b->wait = 50;
        }
        if (b->vitality == 1 && !b->vitality_done) {
            show_bonus(TEXT_VITALITY, health * 100 / max * factor * 20, true);
            b->vitality = 0;
            b->vitality_done = true;
            b->wait = 30;
        }
        if (b->finish == 51) {
            show_bonus(TEXT_VITALITY + b->finish_kind, factor * 1000 * b->finish_kind, true);
            b->finish = 50;
        }
    }
    if (b->wait) b->wait--;
    else if (b->perfect) b->perfect--;
    else if (b->vitality) b->vitality--;
    else if (b->finish) b->finish--;
}

/* The end of a round: the photo, the points, and the sounds that fade away. */
static void advance_end(struct fight *f) {
    enum { FADE = 32, HOLD = 30, SCRAPPED = 2, DESTROYED = 4 };
    ICOUNT(50);
    if (round_decided()) {
        if (!f->photo_taken && !f->photo_wait && by_computer(U32(g_player2))) {
            loading_begin();                            /* or the robot would stop in the air for a moment */
            fight_photo_take();
            loading_end();
            f->photo_taken = true;
        }
        f->photo_wait--;
    }
    advance_bonuses(f);
    if (U8(g_round_goes_on) && I32(g_fight_over) < HOLD) U32(g_fight_over) = HOLD;
    struct bonus *b = &f->bonus;
    uint32_t finish = U8(U32(g_pilot2) + PILOT_FLAGS) & (SCRAPPED | DESTROYED);
    if (!b->perfect && !b->vitality && b->vitality_done && b->perfect_done && !b->finish && !b->finish_done && !U8(g_round_goes_on) && finish) {
        b->finish_kind = finish & DESTROYED ? 2 : 1;
        b->finish = 102;
        b->finish_done = true;
        U32(g_fight_over) = HOLD;
    }
    U8(g_round_goes_on) = 0;
    if (U8(g_match_kind) == TOURNAMENT || match_won()) {
        int32_t left = I32(g_fight_over);
        if (left && left < FADE) sound_set_level(U32(g_buttons), (int16_t)(left * 2));
    }
}

/* Black, then red from the next retrace on, for the developers. */
static void border_frame_start(void) {
    if (!U16(g_debug_border)) return;
    debug_border(0, 0, 0);
    io_out8(0x3C8, 0);
    while (!(io_in8(0x3DA) & 8)) IRQ_POLL_AT(0x31E4Au);
    while (io_in8(0x3DA) & 8) IRQ_POLL_AT(0x31E58u);
    io_out8(0x3C9, 0x3F);
    io_out8(0x3C9, 0);
    io_out8(0x3C9, 0);
}

static void run_frame(struct fight *f) {
    flash_wait();
    ICOUNT(35);
    gptr controls = U32(g_controls);
    arena_shake(U32(g_buttons), 0, 0);
    border_frame_start();
    U32(controls + 4) = 0;
    if (U8(g_net_mode) == 1) U8(controls + 8) = 0xFF;
    menu_input_poll(controls);

    advance_robots();
    read_input(true);
    apply_input();
    handle_keys(f);
    advance_round(f);
    TEST_POINT(0x1E5C8);
    fight_frame_draw();
    wait_frame();
    show_frame();
    if (f->shows_fps) show_fps(f);
    U16(g_redraw_all) = 0;
    advance_end(f);
}

/* ---- after a round, and the whole fight ----------------------------------------------------------- */

/* If the hidden opponent has been called: Fire comes after a normal fight, Ice after Fire. */
static bool hidden_opponent_comes(void) {
    ICOUNT(10);
    if (!U8(g_hidden_called) || U8(g_match_kind) != MATCH) return false;
    U8(g_hidden_called) = 0;
    uint32_t hidden = U8(g_hidden_opponent);
    if (hidden >= ICE) return false;
    U8(g_hidden_opponent) = (uint8_t)(hidden + 1);
    palette_fade_out(g_screen);
    return true;
}

static bool another_round(void) {
    ICOUNT(20);
    if (U8(g_fight_left) || match_won() || U8(g_match_kind) != MATCH) return false;
    U32(g_fight_over) = 0;
    for (int32_t level = 64; level > 0; level -= 2) ICOUNT(9), palette_set_level(g_screen, (uint32_t)level);
    if (U8(g_arena) == ARENA_DESERT) {                  /* time goes by */
        enum { FIRST = 96, COUNT = 64 };
        ICOUNT(24);
        int32_t won = I16(g_rounds_won1) > I16(g_rounds_won2) ? I16(g_rounds_won1) : I16(g_rounds_won2);
        gmemcpy(g_robot_palette + 3 * FIRST, g_desert_palettes + (uint32_t)won * PALETTE_SIZE + 3 * FIRST, 3 * COUNT);
        palette_build_luminance(g_screen);
        sand_time_goes_by();
    }
    return true;
}

/* Free what the fight has needed. Two new robots take the place of the old ones, as other screens use them. */
static void clean_up(void) {
    ICOUNT(110);
    news_photo_fight_ends(by_computer(U32(g_player2)) && !U8(g_fight_left));
    particles_fight_ends();
    sand_stop();
    copy_palette(g_robot_palette, g_screen + SCREEN_PALETTE_WORK);
    U8(g_pause_allowed) = 0;
    for (uint32_t i = 0; i < 2; i++) {
        gptr har = U32(g_player1 + 4 * i), pilot = U32(g_pilot1 + 4 * i);
        U16(pilot + PILOT_LAST_X) = (uint16_t)(I32(har + HAR_X) >> 8);
        U16(pilot + PILOT_LAST_Y) = (uint16_t)(I32(har + HAR_Y) >> 8);
    }
    U8(U32(g_buttons) + ARENA_FLAGS) |= 2;
    recording_close(g_record_mode);
    U8(U32(g_buttons) + ARENA_FLAGS) &= 0xFD;
    robot_free(U32(g_pilot1));
    U32(U32(g_pilot2) + PILOT_RIVALS) = 0;
    robot_free(U32(g_pilot2));
    robot_delete(g_player1);
    U32(g_player1) = 0;
    robot_delete(g_player2);
    U32(g_player2) = 0;
    if (U32(g_buttons)) call_guest(w_operator_delete, backdrop_free(U32(g_buttons)), 0, 0, 0);
    U32(g_buttons) = 0;
    portraits_free();
    sounds_unload();
    music_unload_all();
    robots_create(0x8B2, 0x808D1 /* "fight.cpp" */);
    U32(g_fight_over) = 0;
    U32(g_fight_wait) = 0;
    voices_stop_all();
    U32(g_net_frame) = 1;
}

/* Run a fight between the two pilots, in the arena chosen, until it is decided or a player leaves. */
uint32_t fight_run(int32_t unused) {
    presence_scene(SCENE_FIGHT);
    (void)unused;                                       /* arena_start got it, which doesn't use it either */
    struct fight f = {0};
    ICOUNT(50);
    sounds_unload();
    U8(g_arena_variation) = 0;
    if (U8(g_arena) == ARENA_DESERT && U8(g_match_kind) == TOURNAMENT) U8(g_arena_variation) = (uint8_t)random_below(4);
    choose_points_factor();
    if (I16(g_player1_input) == INPUT_COMPUTER) {       /* the demo: both computers play alike */
        U32(U32(g_pilot1) + PILOT_WEAR) = U32(U32(g_pilot2) + PILOT_WEAR);
        U32(U32(g_pilot1) + PILOT_RECOVER) = U32(U32(g_pilot2) + PILOT_RECOVER);
    }
    U8(g_hidden_opponent) = 0;
    U16(g_menu_x) = 70;
    U16(g_menu_y) = 5;
    U16(g_menu_width) = 180;
    U16(g_menu_height) = 116;

    bool again;
    do {
        prepare_fight(&f);
        do {
            f.ends = false;
            if (!start_round(&f)) {
                rain_stop();
                wind_stop();
                stadium_stop();
                night_stop();
                plant_stop();
                smoke_stop();
                mirrors_stop();
                shine_stop();
                elements_stop();
                sand_stop();
                return 0;
            }
            while (!f.ends) run_frame(&f);
            players_leave();
            again = hidden_opponent_comes();
        } while (!again && another_round());
    } while (again);
    clean_up();
    return 0;
}
