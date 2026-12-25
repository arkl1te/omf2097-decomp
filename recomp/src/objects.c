/* backdrop.cpp - a frame of the arena: its 200 objects (sparks, scrap, missiles, hazards, texts) and its own
 * animations, rewritten from the recompiled code.
 *
 * screen_collect_drawings() goes through all of them. An object moves, its script runs, the script's tags
 * (tags.h) are done, robots it touches are hit, and its sprite is added to the draw list. As with the robots
 * (animate.c), what changes the fight and what only draws are apart: object_advance and object_draw. */
#include <stdlib.h>

#include "fields.h"
#include "flames.h"
#include "har.h"
#include "icepit.h"
#include "particles.h"
#include "sand.h"
#include "spikes.h"
#include "spotlight.h"
#include "float.h"
#include "tags.h"
#include "trail.h"

enum { GROUND = 190, ANIM = 0x18C /* a button's animation */, BTN_POINTS = 0x37F, BTN_HAZARD = 0x37D };
enum { CASTS_SHADOW = 0x1000, TEXT_SPRITE = 0x2000 };
#define PIXELS(n) ((int32_t)((uint32_t)(n) << 8))

/* What the original keeps from one object to the next, though it belongs to one. */
struct kept {
    uint16_t draw_flags;                /* of the last object with a script */
    float steer_x, steer_y;             /* the direction last steered in; up and down leave x alone, and so on */
    float fly_x, fly_y;                 /* how far its robot is thrown, see HAR_FLY_X */
};

/* How an object is drawn. */
struct shown { uint32_t opacity, extra; int32_t forward; };

static int32_t pixel(int32_t fixed) { return fixed >> 8; }
static bool paused(void) { return U8(g_replay_flags) & 2; }
static uint32_t thing_of(gptr o) { return GLIDE_OBJECT + (o - ARENA_OBJECT_AT(U32(g_buttons), 0)) / 0x44; }
static bool is_new(gptr o) { return U32(o + OBJECT_AGE) <= 1; }
static uint32_t player_of(gptr o) { return U8(o + OBJECT_LAYER) & 3; }          /* 0 = nobody's */
static gptr har_of(uint32_t player) { return U32(g_player1 - 4 + 4 * player); }
static bool is_mirrored(gptr o) { return U8(o + OBJECT_FLAGS) & 0x20; }
static bool is_active(gptr o) { return U8(o + OBJECT_FLAGS) & 1; }
static uint32_t kind_of(gptr o) { return U16(o + OBJECT_KIND) >> 6 & 0xFF; }     /* the screen animation it shows, if it has no move */
static bool has_style(gptr button) { return U8(button + BTN_STYLE) & 0x40; }
static gptr sprite_of(gptr anim) { return anim + 0x0C + (U16(anim + 0x1DC) & 0x1Fu) * 16; }
static void set_bits(gptr address, uint8_t bits, bool on) { U8(address) = (uint8_t)(on ? U8(address) | bits : U8(address) & ~bits); }
static void object_set_place(gptr o, uint32_t place) { U8(o + OBJECT_PLACE) = (uint8_t)((U8(o + OBJECT_PLACE) & 0xC0) | (place & 0x3F)); }

/* The robot that an object of the other one is for. */
static gptr target_of(gptr o) { return player_of(o) == 1 ? U32(g_player2) : player_of(o) == 2 ? U32(g_player1) : 0; }

/* ---- particles --------------------------------------------------------------------------------------- */

/* A fight goes as fast as the emulated CPU allows, so in the original every spark, nut and bolt in the air makes it
   slower. Here the work on them takes no guest time (cost_free_begin): making them (har_scatter,
   arena_spawn_scrap, har_hit_wall), moving and drawing them, showing the cells that only they have changed (frame_present), and
   passing over them in the list of objects. */
bool drawing_fight;                     /* only in fight_frame_draw: elsewhere the numbers mean other animations */

/* Whether an animation is one of a robot's sparks or scrap, or of the arena's dust and debris. `address` is
   anywhere in it: a move, a screen animation or one of its sprites. For fights only. */
bool is_particle(gptr address) {
    enum { DUST = 24, DEBRIS_SMALL = 26 /* 25: large */, MOVE_SIZE = 0x230, BUTTON_SIZE = 0x1F8 };
    for (uint32_t i = 0; i < 2; i++) {
        uint32_t move = (address - MOVE(U32(g_player1 + 4 * i), 0)) / MOVE_SIZE;
        if (move < MOVES) return move == MOVE_SPARKS || (move >= MOVE_SCRAP && move < MOVE_SCRAP + 3);
    }
    uint32_t kind = (address - (U32(g_buttons) + ANIM)) / BUTTON_SIZE;
    return kind >= DUST && kind <= DEBRIS_SMALL;
}

/* The same for an object. Texts and sprites left behind aren't, whatever move they were made with. */
bool object_is_particle(gptr screen, gptr o) {
    if (!is_active(o) || U32(o + OBJECT_SPRITE) || U8(o + OBJECT_TIMING + 1) & 1) return false;
    gptr m = U32(o + OBJECT_SCRIPT);
    return is_particle(m ? m : BUTTON(screen, kind_of(o)) + ANIM);
}

/* Count what it costs to look at an object. */
void object_cost(gptr screen, gptr o, uint32_t instructions) {
    bool particle = object_is_particle(screen, o);
    if (particle) cost_free_begin();
    ICOUNT(instructions);
    if (particle) cost_free_end();
}

/* ---- running its script ---------------------------------------------------------------------------- */

static void set_script_side(gptr o) {
    int8_t side = (int8_t)(player_of(o) - 1);
    U8(0x8726A) = (uint8_t)(side < 0 ? 0 : side);
}

static void set_script_place(int32_t x, int32_t y) { I32(0x84988) = x, I32(0x8498C) = y; }

/* Run the object's script: its move's, or that of a screen animation. False if it has neither. */
static bool run_script(gptr screen, gptr o, struct kept *k) {
    ICOUNT(38);
    gptr m = U32(o + OBJECT_SCRIPT), b = BUTTON(screen, kind_of(o));
    set_script_side(o);
    set_script_place(pixel(I32(o + OBJECT_X)), pixel(I32(o + OBJECT_Y)));
    if (m) {
        move_run_script(m, I16(o + OBJECT_FRAME));
    } else {
        if (!has_style(b)) return true;                  /* the tags of the script before stay */
        if (!kind_of(o)) return false;
        anim_run_script(b + ANIM, I16(o + OBJECT_FRAME));
    }
    k->draw_flags = U16(TAG_DRAW);
    return true;
}

/* While the fight is paused it is run once more, with the place that the animation itself has. */
static void run_script_paused(gptr screen, gptr o) {
    ICOUNT(35);
    gptr m = U32(o + OBJECT_SCRIPT), b = BUTTON(screen, kind_of(o));
    set_script_side(o);
    if (m) {
        set_script_place(pixel(I16(m)), pixel(I16(m + 2)));
        move_run_script(m, I16(o + OBJECT_FRAME));
    } else if (has_style(b)) {
        set_script_place(I16(b + BTN_X), I16(b + BTN_Y));
        anim_run_script(b + ANIM, I16(o + OBJECT_FRAME));
    }
}

/* ---- the tags -------------------------------------------------------------------------------------- */

static void play_sound(gptr screen, gptr o, gptr target, int32_t index) {
    ICOUNT(2);
    if (!U32(TAG_SOUND)) return;
    ICOUNT(42);
    int32_t volume = I16(TAG_SOUND_VOLUME), priority = I16(TAG_SOUND_PRIORITY), pitch = I16(TAG_SOUND_PITCH);
    if (U32(o + OBJECT_SCRIPT)) {
        uint32_t player = player_of(o);
        if (player) har_play_sound(har_of(player), I16(TAG_SOUND), pixel(I32(o + OBJECT_X)), (uint32_t)volume, priority, pitch);
        U8(har_of(player) + 0x52) = (uint8_t)index;
    } else {                                             /* without a place the pan is what ESI holds, see screen_play_sound */
        uint32_t saved = ESI;
        ESI = target;
        screen_play_sound(screen, I16(TAG_SOUND), 0, (uint32_t)volume, priority, pitch);
        ESI = saved;
    }
}

/* smf, smo: stop or start a song. */
static void play_music(void) {
    ICOUNT(2);
    if (!U16(TAG_MUSIC_STOP)) return;                    /* and TAG_MUSIC_START */
    ICOUNT(8);
    if (U8(TAG_MUSIC_STOP)) music_stop((uint32_t)(I8(TAG_MUSIC_STOP) - 1));
    if (U8(TAG_MUSIC_START)) music_play((uint32_t)(I8(TAG_MUSIC_START) - 1));
}

/* Its script is over: it goes on with another one, or is gone. */
static void end_if_over(gptr screen, gptr o) {
    ICOUNT(19);
    gptr m = U32(o + OBJECT_SCRIPT), b = BUTTON(screen, kind_of(o));
    if (!m && !has_style(b)) return;
    U8(g_replay_flags) |= 0x10;
    if (I16(o + OBJECT_FRAME) < I16(m ? m + MOVE_TICKS : b + BTN_START_FRAME)) return;
    if (m && U8(o + OBJECT_FLAGS) & 8) U8(o + OBJECT_FLAGS) &= 0xFE;
    else arena_object_end(o);
}

/* "ua": the robot it is for goes on with the move's script for victims. */
static void take_robot_along(gptr o, gptr target) {
    ICOUNT(2);
    if (!tagged(TAG_UA) || !target) return;
    ICOUNT(30);
    gptr script = U32(U32(o + OBJECT_SCRIPT) + MOVE_VICTIM);
    U8(target + HAR_BONUS) = (U8(target + HAR_BONUS) & 0xF9) | 4;
    if (U8(target + HAR_STATE) == STATE_HURT && !strcmp(gstr(U32(MOVE(target, STATE_HURT) + MOVE_SCRIPT)), gstr(script))) return;
    U8(target + HAR_STATE) = STATE_HURT;
    anim_set_script(MOVE(target, STATE_HURT), script);
    I32(target + HAR_TICK) = I16(o + OBJECT_FRAME);
}

/* Flags of the object, and its place. */
static void apply_flags(gptr screen, gptr o, gptr target) {
    ICOUNT(75);
    if (U16(TAG_AT_OPPONENT) && target) {
        ICOUNT(20);
        I32(o + OBJECT_X) = I32(target + HAR_X);
        I32(o + OBJECT_Y) = I32(target + HAR_Y);
        object_mirror(o, !har_faces_left(target));
    }
    if (U16(TAG_GROUND)) {
        I32(o + OBJECT_SPEED_Y) = 0;
        I32(o + OBJECT_Y) = PIXELS(GROUND);
    }
    if (U16(TAG_OBJECT_PLACE)) object_set_place(o, U16(TAG_OBJECT_PLACE));
    if (tagged(TAG_AA) && U32(o + OBJECT_SCRIPT)) U8(U32(o + OBJECT_SCRIPT) + MOVE_HITS) = 0x10;        /* it can hit again */
    if (tagged(TAG_AR)) object_mirror(o, !is_mirrored(o));
    set_bits(o + OBJECT_BOUNCE, 4, tagged(TAG_BN));
    if (tagged(TAG_BY)) U8(o + OBJECT_FLAGS) &= 0x7F;
    take_robot_along(o, target);
    bool quiet = U8(screen + ARENA_FLAGS) & 2;
    if (tagged(TAG_B1) && !quiet) U8(g_hidden_called) = 1;
    if (tagged(TAG_B2) && U8(g_hidden_possible) && !quiet) U8(g_hidden_appears) = 1;
    if (tagged(TAG_UD)) U8(o + OBJECT_LAYER) |= 4;
    if (tagged(TAG_UZ)) U8(o + OBJECT_LAYER) |= 8;
    if (tagged(TAG_AO)) U8(o + OBJECT_BOUNCE) |= 8;
    if (tagged(TAG_AE)) U8(o + OBJECT_FLAGS) |= 8;
    set_bits(o + OBJECT_LAYER + 1, 0x80, U16(TAG_HARMLESS) || U8(o + OBJECT_TIMING) & 0x80);
    if (tagged(TAG_AB)) {
        U8(o + OBJECT_FLAGS) &= 0xBF;
        U8(o + OBJECT_BOUNCE) &= 0xFD;
    }
    if (U16(TAG_STOP)) memset(mem + o + OBJECT_SPEED_X, 0, 16);         /* and OBJECT_MOVE_X, _Y */
}

/* "x" and "y": a step, or with "v" a speed. */
static void apply_movement(gptr o, const struct kept *k) {
    ICOUNT(35);
    int32_t x = PIXELS(is_mirrored(o) ? -I16(TAG_MOVE_X) : I16(TAG_MOVE_X)), y = PIXELS(I16(TAG_MOVE_Y));
    bool speed = U16(TAG_VELOCITY);
    if (U8(o + OBJECT_LAYER) & 0x10) {                   /* "mc": as far as its robot is thrown */
        int32_t step = PIXELS(I16(TAG_MOVE_X)), factor = flt_to_int(k->fly_x);
        if (speed) x = fixed_mul(x, factor);
        else x = is_mirrored(o) ? -fixed_mul(step, factor) : fixed_mul(step, factor);       /* rounds the other way */
        y = fixed_mul(y, flt_to_int(k->fly_y));
    }
    if (speed) {
        I32(o + OBJECT_SPEED_X) = x;
        I32(o + OBJECT_SPEED_Y) = y;
    } else {
        I32(o + OBJECT_X) += x;
        I32(o + OBJECT_Y) += y;
    }
}

/* "m": it makes another object, which looks the same way and stops at the same walls. */
static void make_object(gptr screen, gptr o) {
    ICOUNT(2);
    if (!U16(TAG_OBJECT)) return;
    ICOUNT(38);
    gptr move = 0;
    uint32_t kind = 0, player = player_of(o);
    if (U32(o + OBJECT_SCRIPT)) {
        if (!player) return;
        move = MOVE(har_of(player), I16(TAG_OBJECT));
    } else {
        if (!has_style(BUTTON(screen, (uint32_t)(int32_t)I16(TAG_OBJECT)))) return;
        kind = U8(TAG_OBJECT);
    }
    int32_t x = pixel(I32(o + OBJECT_X)) + (is_mirrored(o) ? -I16(TAG_OBJECT_X) : I16(TAG_OBJECT_X)), y = pixel(I32(o + OBJECT_Y)) + I16(TAG_OBJECT_Y);
    int32_t slot = (int16_t)arena_object_add(U32(g_buttons), (int16_t)x, (int16_t)y, kind, move, 0, U8(TAG_OBJECT_LAYER));
    if (!slot) return;
    ICOUNT(45);
    gptr new = ARENA_OBJECT_AT(screen, slot);
    set_bits(new + OBJECT_FLAGS, 0x40, U8(o + OBJECT_FLAGS) & 0x40);
    set_bits(new + OBJECT_BOUNCE, 2, U8(o + OBJECT_BOUNCE) & 2);
    object_mirror(new, is_mirrored(o));
    object_set_player(new, player_of(o));               /* nobody's if it took the place of its maker */
    if (U16(TAG_OBJECT_PLACE)) object_set_place(new, U16(TAG_OBJECT_PLACE));
    if (U16(TAG_OBJECT_GRAVITY)) U8(new + OBJECT_GRAVITY) = U8(TAG_OBJECT_GRAVITY);
}

/* One direction of steering: what it had plus the tag's tenths of a pixel. */
static int32_t steered(int32_t speed, int32_t tenths, float direction) {
    double v = dbl_from_flt(flt_from_dbl(dbl_mul(dbl_from_int(speed), 1.0 / 256)));
    return dbl_to_fixed(dbl_add(v, dbl_mul(dbl_mul(dbl_from_int(tenths), 0.1), dbl_from_flt(direction))));
}

/* "cx", "cy": the player steers it. */
static void steer(gptr o, struct kept *k) {
    ICOUNT(2);
    if (!U16(TAG_STEER_X) || !player_of(o)) return;      /* and TAG_STEER_Y */
    ICOUNT(98);
    uint32_t direction = U32((player_of(o) == 1 ? U32(g_player1) : U32(g_player2)) + HAR_BUTTONS) >> 4 & 0xF;
    switch (direction) {                                 /* without one the last direction stays, also another object's */
    case 1: k->steer_y = -1.0f; break;
    case 2: k->steer_x = 0.7f, k->steer_y = -0.7f; break;
    case 3: k->steer_x = 1.0f; break;
    case 4: k->steer_x = k->steer_y = 0.7f; break;
    case 5: k->steer_y = 1.0f; break;
    case 6: k->steer_x = -0.7f, k->steer_y = 0.7f; break;
    case 7: k->steer_x = -1.0f; break;
    case 8: k->steer_x = k->steer_y = -0.7f; break;
    }
    I32(o + OBJECT_MOVE_X) = steered(I32(o + OBJECT_MOVE_X), I8(TAG_STEER_X), k->steer_x);
    I32(o + OBJECT_MOVE_Y) = steered(I32(o + OBJECT_MOVE_Y), I8(TAG_STEER_Y), k->steer_y);
}

/* "as": it circles through the arena, on a path of its own. */
static double orbit(gptr o, int32_t times, double speed, double start, double size, bool cosine) {
    int32_t chance = I8(o + OBJECT_CHANCE);
    double own = dbl_from_flt(flt_add(flt_from_int(chance & 7), 8.0f));
    double turned = dbl_mul(dbl_mul(dbl_from_uint((uint32_t)abs(chance * times) + U32(g_screen + SCREEN_FRAMES)), speed), own);
    double angle = dbl_add(dbl_mul(dbl_from_int(chance), start), turned);
    return dbl_mul(cosine ? dbl_cos(angle) : dbl_sin(angle), size);
}

static void circle(gptr o) {
    ICOUNT(2);
    if (!tagged(TAG_AS)) return;
    ICOUNT(192);
    double x = dbl_add(orbit(o, 4, 0.003574533, 3.0, 65.0, false), 160.0);
    I32(o + OBJECT_X) = dbl_to_fixed(dbl_add(x, orbit(o, 2, 0.004974533, 4.0, 65.0, true)));
    double y = dbl_add(orbit(o, 1, 0.005874533, 6.0, 30.0, true), 60.0);
    I32(o + OBJECT_Y) = dbl_to_fixed(dbl_add(y, orbit(o, 3, 0.004174533, 3.0, 30.0, false)));
    I32(o + OBJECT_SPEED_X) = 0;
    I32(o + OBJECT_SPEED_Y) = 0;
}

/* ---- hitting robots --------------------------------------------------------------------------------- */

/* Note where the object touches a robot, in the other one, which the game takes for the attacker. */
static void note_hit_place(uint32_t victim) {
    gptr attacker = har_of(victim ^ 3);
    I32(attacker + HAR_HIT_X) = I16(0x8E4E4);
    I32(attacker + HAR_HIT_Y) = I16(0x8E4E6);
}

static uint32_t touched_robot(gptr o, gptr anim) {
    ICOUNT(22);
    return (uint32_t)(int32_t)anim_hit_test(anim, (int16_t)pixel(I32(o + OBJECT_X)), (int16_t)pixel(I32(o + OBJECT_Y)), U16(o + OBJECT_FRAME), player_of(o), is_mirrored(o));
}

/* An object of a robot's move hits the other robot like the move. When har_hit says so (100) the object goes on
   with the move's next one, which hits at once too. */
static void hit_with_move(gptr o) {
    enum { GOES_ON = 100, UNBLOCKABLE = 4 };
    gptr m = U32(o + OBJECT_SCRIPT);
    ICOUNT(8);
    if (!U8(m + MOVE_POWER) && !U8(m + MOVE_THEN) && !(U8(o + OBJECT_LAYER) & 0x10)) return;
    uint32_t victim = touched_robot(o, m);
    for (bool again = false; victim == 1 || victim == 2; again = true) {
        ICOUNT(38);
        gptr har = har_of(victim);
        if (U8(o + OBJECT_BOUNCE) & UNBLOCKABLE) U8(har + HAR_FLAGS) &= (uint8_t)~HAR_BLOCKING;
        note_hit_place(victim);
        I32(g_freeze) = 30;
        if (har_immune(har, U32(o + OBJECT_SCRIPT))) return;
        int32_t result = (int16_t)har_hit(har, U32(o + OBJECT_SCRIPT), 1);
        if (again) return;
        if (result != GOES_ON || !player_of(o)) {
            arena_object_end(o);
            return;
        }
        ICOUNT(18);
        m = U32(o + OBJECT_SCRIPT);
        U16(o + OBJECT_FRAME) = 0;
        U32(o + OBJECT_SCRIPT) = MOVE(har_of(player_of(o)), U8(m + MOVE_THEN));
    }
}

/* One of a screen animation: a hazard of the arena. */
static void hit_with_hazard(gptr o) {
    ICOUNT(15);
    gptr b = BUTTON(U32(g_buttons), kind_of(o));
    if (!has_style(b) || (!U8(b + BTN_GROUP) && !U8(b + BTN_HAZARD))) return;
    uint32_t victim = touched_robot(o, b + ANIM);
    if (victim != 1 && victim != 2) return;
    ICOUNT(20);
    note_hit_place(victim);
    hazard_hit(BUTTON(U32(g_buttons), kind_of(o)) + ANIM, har_of(victim));
    arena_object_end(o);
}

static void hit_robots(gptr o) {
    ICOUNT(14);
    if (U8(o + OBJECT_LAYER + 1) & 0x80) return;
    if ((U8(U32(g_player1) + HAR_FLAGS) | U8(U32(g_player2) + HAR_FLAGS)) & HAR_THROWING) return;
    if (U32(o + OBJECT_SCRIPT) && is_active(o)) hit_with_move(o);
    else hit_with_hazard(o);
}

/* ---- an object -------------------------------------------------------------------------------------- */

/* Run the object's script for this frame and do what it asks for. */
static void object_advance(gptr screen, gptr o, int32_t index, struct kept *k) {
    ICOUNT(22);
    gptr target = target_of(o);
    if (tagged(TAG_UJ) && player_of(o)) U8(U32(har_of(player_of(o)) + HAR_OPPONENT) + HAR_JUMP_FLAGS) |= 0x10;
    play_sound(screen, o, target, index);
    end_if_over(screen, o);
    play_music();
    apply_flags(screen, o, target);
    apply_movement(o, k);
    if (U16(TAG_OBJECT_END)) arena_objects_disable(screen, U8(TAG_OBJECT_END), 0);
    make_object(screen, o);
    steer(o, k);
    circle(o);
    hit_robots(o);
    if (U16(TAG_GO_TO)) U16(o + OBJECT_FRAME) = U16(TAG_GO_TO);
}

static void object_draw(gptr screen, gptr table, gptr o, const struct shown *shown, uint16_t draw_flags) {
    ICOUNT(20);
    gptr m = U32(o + OBJECT_SCRIPT), b = BUTTON(screen, kind_of(o)), sprite;
    int32_t x = pixel(I32(o + OBJECT_X)) + I16(TAG_OFFSET_X) * shown->forward, y = pixel(I32(o + OBJECT_Y)) + I16(TAG_OFFSET_Y);
    if (m && !(U8(m + MOVE_FLAGS) & 0x80)) {
        sprite = sprite_of(m);
    } else {
        if (!has_style(b) || U8(b + BTN_STYLE) & 0x80 || !kind_of(o)) return;
        ICOUNT(24);
        sprite = sprite_of(b + ANIM);
        x += I16(b + BTN_X) * shown->forward;
        y += I16(b + BTN_Y);
    }
    ICOUNT(64);
    uint32_t mode = draw_flags ^ U16(o + OBJECT_DRAW_FLAGS) ^ is_mirrored(o), layer = U16(o + OBJECT_LAYER) >> 5 & 0xF;
    uint32_t entry = (uint16_t)draw_list_add(table, 2 + (U8(o + OBJECT_PLACE) & 0x3F), x, y, sprite, mode, U8(TAG_POS_X), U8(TAG_POS_Y), shown->opacity, 0xFF, 0xFF, layer, shown->extra);
    draw_list_thing((int32_t)entry, thing_of(o), is_new(o));
    if (entry) I32(U32(g_anim_table) + entry * 0x54 + 0x10) = (int32_t)((uint32_t)U16(o + OBJECT_SHADOW) << 23) >> 23;
}

/* An object with a script, for one frame. */
static void object_frame(gptr screen, gptr table, gptr o, int32_t index, struct kept *k) {
    ICOUNT(75);
    struct shown shown = {.opacity = 0xFF};
    arena_object_move(o);
    if (ice_pit_waits(o, target_of(o))) U16(o + OBJECT_FRAME) = 0;
    if (U8(o + OBJECT_FLAGS) & 0x80 && (U16(g_options) >> 2 & 3) > 1) shown.extra = CASTS_SHADOW;
    if (player_of(o)) {
        k->fly_x = flt_from_int(I32(har_of(player_of(o)) + HAR_FLY_X));
        k->fly_y = flt_from_int(I32(har_of(player_of(o)) + HAR_FLY_Y));
    }
    shown.forward = is_mirrored(o) ? -1 : 1;
    if (!run_script(screen, o, k)) return;
    if (U16(TAG_BEHIND)) object_set_place(o, 1);
    if (paused()) run_script_paused(screen, o);
    else object_advance(screen, o, index, k);
    if (tagged(TAG_BW)) U8(o + OBJECT_FLAGS) |= 0x80;
    if (U16(TAG_SHADOW_OFFSET)) U16(o + OBJECT_SHADOW) = (uint16_t)((U16(o + OBJECT_SHADOW) & 0xFE00) | (U16(TAG_SHADOW_OFFSET) & 0x1FF));
    if (tagged(TAG_BF)) shown.opacity = U8(TAG_BLEND_VALUE);
    if (tagged(TAG_MC)) U8(o + OBJECT_LAYER) |= 0x10;
    if (!is_active(o)) return;
    if (drawing_fight && particle_replaces(o)) particle_note((uint32_t)index, o, k->draw_flags ^ U16(o + OBJECT_DRAW_FLAGS) ^ is_mirrored(o), shown.opacity, shown.extra);
    else object_draw(screen, table, o, &shown, k->draw_flags);
}

/* A sprite left behind (make_afterimage): it fades in up to eight steps, bits 4..6 of OBJECT_TIMING, of as many
   ticks as bits 0..3 say. It is only shown with the best shadows. The window shows others instead (trail.c). */
static void afterimage_frame(gptr table, gptr o) {
    ICOUNT(38);
    if (!paused()) U16(o + OBJECT_FRAME)++;
    uint32_t step = U16(o + OBJECT_TIMING) >> 4 & 7;
    if ((U16(g_options) >> 2 & 3) == 3)
        draw_list_left_behind(draw_list_add(table, 2, pixel(I32(o + OBJECT_X)), pixel(I32(o + OBJECT_Y)), U32(o + OBJECT_SPRITE), (step + 1) << 5 | U16(o + OBJECT_DRAW_FLAGS), 100, 100, 0xFF, 0xFF, 0xFF, 0, 10));
    if (paused() || I16(o + OBJECT_FRAME) <= (U16(o + OBJECT_TIMING) & 0xF)) return;
    ICOUNT(16);
    U16(o + OBJECT_FRAME) = 0;
    if (step) {
        U8(o + OBJECT_TIMING) = (uint8_t)((U8(o + OBJECT_TIMING) & 0x8F) | (step - 1) << 4);
    } else {
        U32(o + OBJECT_SPRITE) = 0;
        U8(o + OBJECT_FLAGS) &= 0xFE;
        U16(o + OBJECT_TIMING) &= 0xFE8F;
    }
}

static void text_frame(gptr table, gptr o) {
    ICOUNT(31);
    arena_object_move(o);
    int32_t entry = draw_list_add(table, 2 + (U8(o + OBJECT_PLACE) & 0x3F), pixel(I32(o + OBJECT_X)), pixel(I32(o + OBJECT_Y)), U32(o + OBJECT_SPRITE), TEXT_SPRITE, 100, 100, 0xFF,
                                  0xFF, 0xFF, U16(o + OBJECT_LAYER) >> 5 & 0xF, 10);
    draw_list_thing(entry, thing_of(o), is_new(o));
}

/* ---- the arena's own animations ---------------------------------------------------------------------- */

static void make_arena_object(gptr screen, gptr b) {
    ICOUNT(15);
    int32_t slot = (int16_t)arena_object_add(screen, I16(TAG_OBJECT_X), I16(TAG_OBJECT_Y), U8(TAG_OBJECT), 0, 0, U8(TAG_OBJECT_LAYER));
    if (!slot) return;
    ICOUNT(23);
    gptr o = ARENA_OBJECT_AT(screen, slot);
    U8(o + OBJECT_KIND) = (uint8_t)((U8(o + OBJECT_KIND) & 0xC0) | (U8(b + BTN_POINTS) * U8(g_points_factor) & 0x3F));
    /* The original takes "m" here too, not "mn". It is gone if the new object took the place of one with a script. */
    if (U16(TAG_OBJECT)) object_set_place(o, U16(TAG_OBJECT));
}

static void animation_frame(gptr screen, gptr table, int32_t i) {
    enum { MARK = 0x20, LETTERS = 25 };
    ICOUNT(26);
    gptr b = BUTTON(screen, i), anim = b + ANIM;
    int32_t place = i;
    uint32_t opacity = 0xFF;
    U8(g_replay_flags) |= 0x10;
    set_script_place(I16(b + BTN_X), I16(b + BTN_Y));
    int32_t tick = I16(b + BTN_FRAME);
    anim_run_script(anim, tick);
    if (U16(TAG_BEHIND)) place = 2;
    if (!paused()) {
        ICOUNT(24);
        play_music();
        if (U16(TAG_OBJECT_END)) arena_objects_disable(screen, U8(TAG_OBJECT_END), 0);
        if (I16(TAG_OBJECT_LAYER) == -1) {               /* the colours mx to my touch robots in a special way, see anim_hit_test */
            for (int16_t c = I16(TAG_OBJECT_X); c < I16(TAG_OBJECT_Y); c++) ICOUNT(7), U8(screen + MARK + (uint32_t)(int32_t)c) = U8(TAG_OBJECT);
        } else if (U16(TAG_OBJECT)) {
            make_arena_object(screen, b);
        }
        U16(b + BTN_X) += U16(TAG_MOVE_X);
        U16(b + BTN_Y) += U16(TAG_MOVE_Y);
        if (U16(TAG_GO_TO)) U16(b + BTN_FRAME) = U16(TAG_GO_TO);
        if (U32(TAG_SOUND)) screen_play_sound(screen, I16(TAG_SOUND), 160, (uint32_t)(int32_t)I16(TAG_SOUND_VOLUME), I16(TAG_SOUND_PRIORITY), I16(TAG_SOUND_PITCH));
    }
    if (tagged(TAG_BF)) opacity = U8(TAG_BLEND_VALUE);
    if (U8(b + BTN_STYLE) & 0x80 || (U8(b + BTN_STYLE) & 0x1F) >= LETTERS) return;
    ICOUNT(46);
    int32_t entry = draw_list_add(table, place, I16(b + BTN_X) + I16(TAG_OFFSET_X), I16(b + BTN_Y) + I16(TAG_OFFSET_Y), sprite_of(anim), U16(TAG_DRAW), U8(TAG_POS_X), U8(TAG_POS_Y), opacity, 0xFF, 0xFF, 12, 0);
    draw_list_thing(entry, GLIDE_ANIMATION + (uint32_t)i, I16(b + BTN_FRAME) <= 1);
    spotlight_note(i, sprite_of(anim));
    gptr instead = flames_picture(i, tick, sprite_of(anim));
    if (!instead) instead = spikes_picture(i, tick, sprite_of(anim));
    draw_list_instead(entry, instead ? instead : fields_picture(i, tick, sprite_of(anim)));
}

/* A frame of a screen's objects and animations: move them, do what their scripts ask for, and add their sprites
   to the draw list `table`. */
void screen_collect_drawings(gptr screen, gptr table) {
    struct kept kept = {0};
    ICOUNT(40);
    for (int32_t i = 0; i < ARENA_OBJECTS; i++) {
        gptr o = ARENA_OBJECT_AT(screen, i);
        ICOUNT(33);
        if (I16(o + OBJECT_LIFE) != -1 && !paused()) {
            ICOUNT(5);
            U16(o + OBJECT_LIFE)--;
            if (I16(o + OBJECT_LIFE) <= 0) arena_object_end(o);
        }
        if (!U32(o + OBJECT_SCRIPT) && !kind_of(o) && !U32(o + OBJECT_SPRITE)) U8(o + OBJECT_FLAGS) &= 0xFE;
        if (is_active(o) && !U32(o + OBJECT_SPRITE) && !(U8(o + OBJECT_TIMING + 1) & 1)) {
            bool particle = drawing_fight && object_is_particle(screen, o);
            if (particle) cost_free_begin();
            if (particle && !U32(o + OBJECT_AGE)) particle_start((uint32_t)i, o);
            if (drawing_fight && !U32(o + OBJECT_AGE)) sand_object(o);
            object_frame(screen, table, o, i, &kept);
            if (particle) cost_free_end();
        }
        if (U8(o + OBJECT_TIMING + 1) & 1) afterimage_frame(table, o);
        else if (U32(o + OBJECT_SPRITE)) text_frame(table, o);
    }
    if (U32(screen + 0x14)) {                            /* what the screen has drawn on its background since it was loaded */
        ICOUNT(11 + FRAME_SIZE / 4);
        gmemcpy(U32(g_frame_buffer), U32(screen + 0x14), FRAME_SIZE);
    }
    for (int32_t i = 0; i < BUTTONS; i++) {
        ICOUNT(19);
        if (U8(BUTTON(screen, i) + BTN_FLAGS) & 1) animation_frame(screen, table, i);
    }
}
