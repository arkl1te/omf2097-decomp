/* afover.cpp - what the script of a robot's move makes it do, and drawing the robot, rewritten from the
 * recompiled code.
 *
 * Once per frame har_animate() runs the script up to the robot's tick (script_advance), which moves the
 * robot, makes objects and sounds, and changes the opponent, and then draws it (har_draw). Drawing isn't
 * quite free of side effects: it moves the script on that "bm" shows instead, chooses the sprite of a jump
 * by running its script again, and clears two flags. */
#include <stdlib.h>

#include "chains.h"
#include "gusts.h"
#include "har.h"
#include "particles.h"
#include "poses.h"
#include "sand.h"
#include "spin.h"
#include "float.h"
#include "stadium.h"
#include "tags.h"
#include "trail.h"

enum { WALL_LEFT = 20, WALL_RIGHT = 300, MIDDLE = 160, GROUND = 190 };         /* pixels */
#define PIXELS(n) ((int32_t)((uint32_t)(n) << 8))
#define TARGET_CLOSE 9
enum { SHADOWS = 0x0C };                                /* g_options */
enum { CASTS_SHADOW = 0x1000 };                         /* struct look */
enum { DRAWN_IN_FRONT = 0x04, DRAWN_BEHIND = 0x10 };     /* HAR_FLAGS3 */

/* How to draw the robot this frame. */
struct look {
    int32_t place;              /* in the draw list, from where it looks for a free one */
    uint32_t opacity, extra;    /* extra: bit 12 = casts a shadow */
    int32_t forward;            /* 1, or -1 facing left, as it was at the start of the frame */
};

static int32_t pixel(int32_t fixed) { return fixed >> 8; }
static bool frozen(gptr har) { return U32(har + HAR_FROZEN); }
static int32_t forwards(gptr har, int32_t n) { return har_faces_left(har) ? -n : n; }
static void stop(gptr har) { I32(har + HAR_SPEED_X) = 0, I32(har + HAR_SPEED_Y) = 0; }
static uint32_t current_category(gptr har) { return move_category(har_move(har)); }
static bool is_finisher(uint32_t category) { return category == CAT_SCRAP || category == CAT_DESTRUCTION; }
static bool is_hurt_or_blocks(gptr har) { uint32_t state = U8(har + HAR_STATE); return state == STATE_HURT || state == STATE_BLOCK || state == STATE_BLOCK_LOW; }
static void set_bits(gptr address, uint8_t bits, bool on) { U8(address) = (uint8_t)(on ? U8(address) | bits : U8(address) & ~bits); }
static void no_movement(void) { U16(TAG_MOVE_X) = U16(TAG_MOVE_Y) = 0, U8(TAG_STEER_X) = U8(TAG_STEER_Y) = 0; }

/* ---- running the script --------------------------------------------------------------------------- */

static void run_script(gptr har) {
    ICOUNT(5);
    gptr opponent = U32(har + HAR_OPPONENT);
    if (U16(har + HAR_SOUND_TIME) > U16(g_timer_ticks)) U16(har + HAR_SOUND_TIME) = U16(g_timer_ticks);
    U32(har + HAR_LAND_TICK) = 0;
    U32(TAG_SOUND) = 0;
    U8(har + HAR_JUMP_FLAGS) &= 0xF7;
    U8(g_replay_flags) |= 0x10;
    har_run_move_script(har, U8(har + HAR_STATE), I16(har + HAR_TICK));
    if (tagged(TAG_BJ)) {
        ICOUNT(12);
        U8(har + HAR_STATE) = U8(TAG_BLEND_VALUE);
        U32(har + HAR_TICK) = 0;
        U8(opponent + HAR_BONUS) &= 0xF9;
        U8(har + HAR_FLAGS) &= (uint8_t)~HAR_THROWING;
        har_run_move_script(har, U8(har + HAR_STATE), 0);
    }
    U32(har + HAR_SCRIPT_REST) = U32(SCRIPT_TAIL);
}

/* A robot that is slowed down (bits 4..13 of HAR_FLAGS6: for how many ticks) stands still every other tick,
   as one does that was hit in the air. */
static void slow_down(gptr har) {
    ICOUNT(9);
    uint32_t flags = U16(har + HAR_FLAGS6), left = flags >> 4 & 0x3FF;
    if (left) {
        ICOUNT(30);
        bool still = !(flags & 0x4000);
        U16(har + HAR_FLAGS6) = (uint16_t)((flags & 0x800F) | (uint32_t)still << 14 | ((left - 1) & 0x3FF) << 4);
        if (still) {
            no_movement();
            U32(har + HAR_TICK)--;
        }
    } else {
        U16(har + HAR_FLAGS6) &= 0xBFFF;
    }
    if (U8(har + HAR_AIR_FLAGS) & 0x3E) {
        stop(har);
        no_movement();
    }
}

/* What a script changes about the fight as a whole, even while it is paused. */
static void apply_to_fight(gptr har) {
    ICOUNT(9);
    bool quiet = U8(har + HAR_PUSHED) & 8;               /* only tried out, by har_prepare_moves */
    if (tagged(TAG_B1) && !quiet) U8(g_hidden_called) = 1;
    if (tagged(TAG_B2) && U8(g_hidden_possible) && !quiet) U8(g_hidden_appears) = 1;
    if (tagged(TAG_BE) && U32(g_fight_over)) {
        U8(g_round_goes_on) = 1;
        U32(g_fight_over)++;
    }
}

/* ---- objects --------------------------------------------------------------------------------------- */

static double hundredths(uint32_t range, double from) { return dbl_add(dbl_mul(dbl_from_int((int32_t)random_below(range)), 0.01), from); }

/* Sparks fly from a robot that is dizzy, now and then. */
static void dizzy_sparks(gptr har) {
    ICOUNT(4);
    if (I32(har + HAR_STUN) >= 0 || random_below(7) || frozen(har) || pilot_beaten(har_pilot(har))) return;
    ICOUNT(41);
    int32_t y = pixel(I32(har + HAR_Y)) - (int32_t)random_below(60) - 20;
    int32_t x = pixel(I32(har + HAR_X)) + (int32_t)random_below(40) - 20;
    gptr arena = U32(g_buttons);
    int32_t slot = (int16_t)arena_object_add(arena, (int16_t)x, (int16_t)y, 0, MOVE(har, MOVE_SPARKS), 0, 1);
    if (!slot) return;
    ICOUNT(85);
    gptr o = ARENA_OBJECT_AT(arena, slot);
    object_set_player(o, har_side(har) + 1);
    object_mirror(o, !har_faces_left(har));
    object_skip_frames(o, random_below(3) + 1);
    double across = hundredths(1200, -6.0);
    if (!har_faces_left(har)) across = dbl_mul(across, -1.0);
    I32(o + OBJECT_SPEED_X) = dbl_to_fixed(across);
    I32(o + OBJECT_SPEED_Y) = dbl_to_fixed(hundredths(600, -6.5));
    U8(o + OBJECT_GRAVITY) = (uint8_t)(random_below(30) + 40);
}

/* The "m" tags: throw something, or scatter scrap. */
static void make_object(gptr har, int32_t forward) {
    ICOUNT(2);
    if (!U16(TAG_OBJECT) || frozen(har)) return;
    ICOUNT(38);
    int32_t x = pixel(I32(har + HAR_X)) + I16(TAG_OBJECT_X) * forward, y = pixel(I32(har + HAR_Y)) + I16(TAG_OBJECT_Y);
    int32_t move = I16(TAG_OBJECT);
    if (move == MOVE_SCRAP) {
        har_scatter(har, (int16_t)x, (int16_t)y, (uint32_t)(-4 * forward), (uint32_t)-4, har_faces_left(har), I16(TAG_OBJECT_COUNT) + 1, har_side(har));
        return;
    }
    if (!U16(TAG_OBJECT_LAYER)) U16(TAG_OBJECT_LAYER) = 10;
    gptr arena = U32(g_buttons);
    int32_t slot = (int16_t)arena_object_add(arena, (int16_t)x, (int16_t)y, 0, MOVE(har, move), 0, U8(TAG_OBJECT_LAYER));
    if (!slot) return;
    ICOUNT(45);
    gptr o = ARENA_OBJECT_AT(arena, slot);
    U8(o + OBJECT_FLAGS) |= 0x40;
    U8(o + OBJECT_BOUNCE) |= 2;
    object_mirror(o, har_faces_left(har));
    object_set_player(o, har_side(har) + 1);
    if (U16(TAG_OBJECT_PLACE)) U8(o + OBJECT_PLACE) = (uint8_t)((U8(o + OBJECT_PLACE) & 0xC0) | (U8(TAG_OBJECT_PLACE) & 0x3F));
    if (U16(TAG_OBJECT_GRAVITY)) U8(o + OBJECT_GRAVITY) = U8(TAG_OBJECT_GRAVITY);
}

static gptr sprite_shown(gptr m) { return m + 0x0C + (U16(m + MOVE_FLAGS) & 0x1Fu) * 16; }

/* "ub": leave the sprite shown behind for 50 ticks, not more often than every third. */
static void make_afterimage(gptr har, int32_t forward) {
    ICOUNT(2);
    if (!U16(TAG_AFTERIMAGE) || !U8(g_pause_allowed)) return;
    int32_t x = pixel(I32(har + HAR_X)) + I16(TAG_OFFSET_X) * forward, y = pixel(I32(har + HAR_Y)) + I16(TAG_OFFSET_Y);
    trail_leave(har_side(har), sprite_shown(har_move(har)), x, y, (U16(TAG_DRAW) & 5) ^ har_faces_left(har));
    if (U8(har + HAR_FLAGS6) & 0x0F) return;
    ICOUNT(70);
    /* Without a free place this changes object 0, which is never shown. */
    gptr o = ARENA_OBJECT_AT(U32(g_buttons), (int16_t)arena_object_add(U32(g_buttons), (int16_t)x, (int16_t)y, 0, MOVE(har, MOVE_SPARKS), 0, 6));
    U8(o + OBJECT_TIMING + 1) |= 1;
    U8(o + OBJECT_TIMING) = (U8(o + OBJECT_TIMING) & 0x80) | 50;
    U32(o + OBJECT_SPRITE) = sprite_shown(har_move(har));
    U16(o + OBJECT_DRAW_FLAGS) = (U16(TAG_DRAW) & 5) ^ har_faces_left(har);
    U8(har + HAR_FLAGS6) = (U8(har + HAR_FLAGS6) & 0xF0) | 3;
}

/* ---- what the tags change ------------------------------------------------------------------------- */

/* Flags that last for this frame, of the robot and its opponent. */
static void apply_flags(gptr har, gptr opponent) {
    ICOUNT(75);
    U8(har + HAR_OPEN) = tagged(TAG_UH);
    set_bits(har + HAR_FLAGS3, 0x20, tagged(TAG_UC));
    set_bits(har + HAR_BONUS, 0x01, tagged(TAG_UG));
    set_bits(har + HAR_CHAIN, 0x80, tagged(TAG_AL));
    set_bits(har + HAR_PUSHED, 0x02, tagged(TAG_UR));
    set_bits(opponent + HAR_FACING, 0x80, tagged(TAG_UL));
    set_bits(har + HAR_SIDE, 0x04, tagged(TAG_AX));
    set_bits(har + HAR_SIDE, 0x80, tagged(TAG_AB));
    set_bits(har + HAR_AI_FLAGS, 0x08, U16(TAG_I));
    if (tagged(TAG_US)) {
        gptr victim = har_other_pilot(har);
        uint32_t category = current_category(har);
        ICOUNT(29);
        if (is_finisher(category)) U8(victim + PILOT_FLAGS) |= 2;
        if (category == CAT_DESTRUCTION) U8(victim + PILOT_FLAGS) |= 4;
    }
    if (tagged(TAG_UF)) {
        if (U8(opponent + HAR_FLAGS3) & 0x20) U32(opponent + HAR_TICK) = (uint32_t)I16(har_move(opponent) + MOVE_TICKS);
        if (U32(g_fight_over)) U8(opponent + HAR_BONUS) &= 0xF9;
    }
    if (tagged(TAG_AD) && U8(har + HAR_DIRECTION) >= 6 && U8(har + HAR_DIRECTION) <= 8) har_face(har, !har_faces_left(har));
    if (U16(TAG_GO_TO)) I32(har + HAR_TICK) = I16(TAG_GO_TO);
    U16(har + HAR_MAY_START) = U16(TAG_FLAGS_J);
    set_bits(har + HAR_PUSHED, 0x10, tagged(TAG_AI));
    if (tagged(TAG_AC)) har_face(har, pixel(I32(har + HAR_X)) >= MIDDLE);
    if (tagged(TAG_AA)) U8(har + HAR_SIDE) |= HAR_MOVED;
    set_bits(opponent + HAR_FACING, 0x01, tagged(TAG_BN) && U8(opponent + HAR_STATE) != STATE_BLOCK && U8(opponent + HAR_STATE) != STATE_BLOCK_LOW);
    U16(har + HAR_IMMUNE) = frozen(har) ? 0 : U16(TAG_FLAGS_Z);
    if (U16(TAG_HARMLESS) || frozen(har)) U8(har + HAR_AI_FLAGS) |= 0x10;
    if (tagged(TAG_U)) U8(har + HAR_FLAGS3) |= DRAWN_IN_FRONT;
    if (U16(TAG_BEHIND)) U8(har + HAR_FLAGS3) |= DRAWN_BEHIND;
    uint32_t damage = U16(TAG_DAMAGE) ? ((U16(TAG_DAMAGE) & 0x7F) + 10) & 0x7F : 100;
    U8(har + HAR_DAMAGE_PERCENT) = (uint8_t)((U8(har + HAR_DAMAGE_PERCENT) & 0x80) | damage);
}

static void face_like_thrower(gptr har, gptr opponent) { har_face(har, !har_faces_left(opponent)); }

/* "e": the robot is held by its opponent. "g": it stands on the ground. */
static void apply_place(gptr har, gptr opponent) {
    ICOUNT(8);
    if (U16(TAG_AT_OPPONENT) && !tagged(TAG_AM)) {
        ICOUNT(26);
        I32(har + HAR_X) = I32(opponent + HAR_X);
        I32(har + HAR_Y) = I32(opponent + HAR_Y);
        face_like_thrower(har, opponent);
        if (pixel(I32(har + HAR_Y)) >= GROUND) stop(har);
    }
    if (tagged(TAG_AR)) har_face(har, !har_faces_left(har));
    if (U16(TAG_GROUND)) {
        ICOUNT(7);
        I32(har + HAR_SPEED_Y) = 0;
        I32(har + HAR_Y) = PIXELS(GROUND);
        U8(har + HAR_FLAGS) |= HAR_ON_GROUND;
    }
}

/* "x" and "y" with "v": a speed. */
static void apply_speed(gptr har, bool by_weight) {
    ICOUNT(45);
    int32_t x = PIXELS(I16(TAG_MOVE_X)), y = PIXELS(I16(TAG_MOVE_Y));
    uint32_t category = current_category(har);
    I32(har + HAR_SPEED_X) = forwards(har, by_weight ? fixed_mul(x, I32(har + HAR_FLY_X)) : x);
    if (is_finisher(category) || (U32(g_fight_over) && category == CAT_SPECIAL)) I32(har + HAR_SPEED_Y) = fixed_mul(y, I32(har + HAR_GRAVITY));
    else I32(har + HAR_SPEED_Y) = by_weight ? fixed_mul(y, I32(har + HAR_FLY_Y)) : y;
    if (tagged(TAG_BU)) {
        ICOUNT(45);
        float x_now = flt_from_dbl(dbl_mul(dbl_from_int(I32(har + HAR_X)), 1.0 / 256));
        float way = flt_from_dbl(dbl_sub(MIDDLE, dbl_from_flt(x_now)));
        float time = flt_from_dbl(dbl_mul(dbl_from_int(abs(I16(TAG_VELOCITY))), 2.0));
        int32_t speed = flt_to_int(flt_mul(flt_div(way, time), 256.0f));
        I32(har + HAR_SPEED_X) = (int32_t)((int64_t)speed * 256 / PIXELS(18));
    }
    if (har_grounded(har)) I32(har + HAR_Y) -= 256;
}

/* And without: a step. */
static void apply_step(gptr har, gptr opponent, bool by_weight) {
    ICOUNT(38);
    int32_t x = PIXELS(I16(TAG_MOVE_X)), y = PIXELS(I16(TAG_MOVE_Y));
    bool thrown = U8(opponent + HAR_FLAGS) & HAR_THROWING;
    if (thrown || U8(har + HAR_BONUS) & 6) by_weight = false;
    I32(har + HAR_X) += forwards(har, by_weight ? fixed_mul(x, I32(har + HAR_FLY_X)) : x);
    I32(har + HAR_Y) += by_weight ? fixed_mul(y, I32(har + HAR_FLY_Y)) : y;
    if (I32(har + HAR_Y) > PIXELS(GROUND) && !(U8(har + HAR_SIDE) & 4) && thrown) {    /* held too low: lift the thrower */
        ICOUNT(11);
        I32(opponent + HAR_Y) -= I32(har + HAR_Y) - PIXELS(GROUND);
        I32(har + HAR_Y) = PIXELS(GROUND - 1);
    }
}

/* "ua": the opponent goes on with the move's script for victims, in step with this one. */
static void take_opponent_along(gptr har, gptr opponent) {
    ICOUNT(2);
    if (!tagged(TAG_UA) || !opponent || !U32(har_move(har) + MOVE_VICTIM)) return;
    ICOUNT(34);
    U8(opponent + HAR_BONUS) = (U8(opponent + HAR_BONUS) & 0xF9) | 4;
    U8(opponent + HAR_STATE) = STATE_HURT;
    anim_set_script(MOVE(opponent, STATE_HURT), U32(har_move(har) + MOVE_VICTIM));
    U32(opponent + HAR_TICK) = U32(har + HAR_TICK);
    U8(har + HAR_SIDE) |= HAR_BUSY;
}

/* The speed that steering gives: the tag's tenths of a pixel, times the direction, times the robot's own factor. */
static int32_t steering(int32_t tenths, float direction, int32_t factor) {
    double v = dbl_mul(dbl_mul(dbl_from_uint((uint32_t)tenths), 0.1), dbl_from_flt(direction));
    float f = flt_from_dbl(dbl_mul(dbl_from_int(factor), 1.0 / 256));
    return dbl_to_fixed(dbl_mul(v, dbl_from_flt(f)));
}

/* "cx" and "cy": the player steers the robot in the air. */
static void steer(gptr har) {
    static const struct { float x, y; } directions[8] = {     /* from up on, clockwise */
        {0, -1.0f}, {0.7f, -0.7f}, {1.0f, 0}, {0.7f, 0.7f}, {0, 1.0f}, {-0.7f, 0.7f}, {-1.0f, 0}, {-0.7f, -0.7f},
    };
    ICOUNT(2);
    if (!U16(TAG_STEER_X)) return;                       /* and TAG_STEER_Y */
    ICOUNT(94);
    uint32_t direction = U8(har + HAR_DIRECTION) - 1u;
    float x = direction < 8 ? directions[direction].x : 0, y = direction < 8 ? directions[direction].y : 0;
    if (har_faces_left(har)) x = flt_mul(x, -1.0f);
    I32(har + HAR_SPEED_X) += steering(I8(TAG_STEER_X), x, I32(har + HAR_FLY_X));
    U16(TAG_MOVE_X) = 0;
    I32(har + HAR_SPEED_Y) += steering(I8(TAG_STEER_Y + !FIXED), y, I32(har + HAR_FLY_Y));
    U16(TAG_MOVE_Y) = 0;
}

/* "at": where the robot appears: at the wall its player holds towards, else behind the opponent. */
static int32_t place_to_appear(gptr har, gptr opponent) {
    enum { FORWARD = 3, BACK = 7 };
    ICOUNT(18);
    uint32_t direction = U8(har + HAR_DIRECTION);
    if (direction == FORWARD || direction == BACK) {
        bool to_left = har_faces_left(har) == (direction == FORWARD);
        int32_t away = (int32_t)random_below(30);
        return to_left ? WALL_LEFT + away : WALL_RIGHT - away;
    }
    return pixel(I32(opponent + HAR_X)) + (har_faces_left(opponent) ? 40 : -40);
}

/* A robot that "cw" throws against a wall bounces off it, and the opponent goes on with its follow-up. */
static void bounce_off_wall(gptr har, gptr opponent) {
    enum { SCRIPT_SIZE = 1200 };
    ICOUNT(8);
    set_bits(opponent + HAR_FLAGS6 + 1, 0x80, tagged(TAG_CW));
    if (!(U8(har + HAR_FLAGS6 + 1) & 0x80)) return;
    int32_t x = pixel(I32(har + HAR_X));
    if (x >= WALL_LEFT && x <= WALL_RIGHT) return;
    U8(har + HAR_FLAGS6 + 1) &= 0x7F;
    stadium_slam(x, 0.8f);
    if (!U8(opponent + HAR_FOLLOW_UP)) return;
    ICOUNT(125 + SCRIPT_SIZE / 4);
    U32(opponent + HAR_TICK) = 0;
    U8(opponent + HAR_STATE) = U8(opponent + HAR_FOLLOW_UP);
    U8(har + HAR_BONUS) &= 0xF9;
    U8(opponent + HAR_FLAGS) &= (uint8_t)~HAR_THROWING;
    I32(har + HAR_Y) = PIXELS(GROUND - 5);
    I32(har + HAR_SPEED_Y) = PIXELS(-2);
    U8(har + HAR_FLAGS) &= (uint8_t)~HAR_ON_GROUND;
    I32(har + HAR_SPEED_X) = fixed_mul(PIXELS(x < WALL_LEFT ? -10 : 10), I32(har + HAR_FLY_X));

    /* Its script now holds the sprite shown for 1000 ticks, still mirrored if it was. */
    gptr script = g_message_buffer;
    memset(mem + script, 0, SCRIPT_SIZE);
    if (U8(TAG_DRAW) & 1) gstrcpy(script, 0x800FB /* "r" */);
    U8(script + (uint32_t)strlen(gstr(script)) - !FIXED) = (uint8_t)('A' + (U16(har_move(har) + MOVE_FLAGS) & 0x1F));
    gstrcpy(script + (uint32_t)strlen(gstr(script)), 0x800FD /* "1000" */);
    anim_set_script(har_move(har), script);
}

/* "cp": the picture stops for a moment as this move, once, hits or is blocked. */
static void stop_picture(gptr har, gptr opponent) {
    ICOUNT(2);
    if (!tagged(TAG_CP) || !is_hurt_or_blocks(opponent)) return;
    ICOUNT(28);
    gptr m = har_move(har);
    if (U8(m + MOVE_STATE) & 1 || !U32(opponent + HAR_HIT_BY) || U32(opponent + HAR_HIT_BY) != m) return;
    I32(g_freeze) = -100;
    U8(m + MOVE_STATE) |= 1;
}

/* Do what the script asks for, unless the fight is paused. */
static void apply_tags(gptr har, struct look *look) {
    ICOUNT(25);
    gptr opponent = U32(har + HAR_OPPONENT);
    bool by_weight = !tagged(TAG_BH);
    if (tagged(TAG_UJ) && opponent) U8(opponent + HAR_JUMP_FLAGS) |= 0x10;
    if (tagged(TAG_CL)) U8(har + HAR_JUMP_FLAGS) |= 8;
    if (tagged(TAG_CG)) {
        I32(har + HAR_LAND_TICK) = I16(TAG_GO_TO);
        U16(TAG_GO_TO) = 0;
    }
    dizzy_sparks(har);
    U8(har + HAR_FOLLOW_UP) = U8(TAG_FOLLOW_UP);
    make_object(har, look->forward);
    if (U16(TAG_OBJECT_END)) arena_objects_disable(U32(g_buttons), 0, MOVE(har, I16(TAG_OBJECT_END)));
    apply_flags(har, opponent);
    apply_place(har, opponent);
    if (U32(TAG_SOUND) && !frozen(har))
        har_play_sound(har, I16(TAG_SOUND), 0, (uint32_t)(int32_t)I16(TAG_SOUND_VOLUME), I16(TAG_SOUND_PRIORITY), I16(TAG_SOUND_PITCH));
    if (!frozen(har) && !tagged(TAG_AM)) {
        if (U16(TAG_VELOCITY)) apply_speed(har, by_weight);
        else apply_step(har, opponent, by_weight);
    }
    if (U16(TAG_STOP)) stop(har);
    take_opponent_along(har, opponent);
    steer(har);
    set_bits(har + HAR_PUSHED, 0x20, tagged(TAG_AW));
    if (tagged(TAG_AT)) I32(har + HAR_X) = PIXELS(place_to_appear(har, opponent));
    if (tagged(TAG_BU) && !U16(TAG_VELOCITY)) I32(har + HAR_X) = PIXELS(MIDDLE);
    make_afterimage(har, look->forward);
    bounce_off_wall(har, opponent);
    if (tagged(TAG_BK)) I32(har + HAR_TICK) = I16(har_move(har) + MOVE_TICKS) + 1;
    stop_picture(har, opponent);
}

/* "am": walk to a place. The ticks of the move don't go on until the robot is there. */
static void choose_target(gptr har, gptr opponent) {
    ICOUNT(50);
    I32(har + HAR_TARGET_X) = 0;
    I32(har + HAR_TARGET_Y) = U16(TAG_GROUND) ? GROUND : 0;
    if (U16(TAG_AT_OPPONENT)) {
        I32(har + HAR_TARGET_X) = pixel(I32(opponent + HAR_X));
        I32(har + HAR_TARGET_Y) = GROUND;
    }
    if (tagged(TAG_CF)) {
        I32(har + HAR_TARGET_X) = pixel(I32(opponent + HAR_X)) > MIDDLE ? WALL_LEFT + I16(TAG_MOVE_X) : WALL_RIGHT - I16(TAG_MOVE_X);
        U16(TAG_MOVE_X) = 0;
    }
    I32(har + HAR_TARGET_X) += har_faces_left(opponent) ? -I16(TAG_MOVE_X) : I16(TAG_MOVE_X);
    I32(har + HAR_TARGET_Y) += I16(TAG_MOVE_Y);
    U16(TAG_MOVE_X) = 0;
    U16(TAG_MOVE_Y) = 0;
    har_face(har, pixel(I32(har + HAR_X)) >= I32(har + HAR_TARGET_X));
}

static void walk_to_target(gptr har, gptr opponent) {
    ICOUNT(4);
    if (!U32(har + HAR_TARGET_X) && !U32(har + HAR_TARGET_Y)) return;
    ICOUNT(40);
    if (har_grounded(har)) I32(har + HAR_X) += forwards(har, I32(har + HAR_WALK_FORWARD));
    U32(har + HAR_TICK)--;
    if (U8(opponent + HAR_BONUS) & 6 && U32(g_fight_over)) U32(opponent + HAR_TICK) = U32(har + HAR_TICK);
    int32_t x = pixel(I32(har + HAR_X)), y = pixel(I32(har + HAR_Y));
    bool there = abs(x - I32(har + HAR_TARGET_X)) < TARGET_CLOSE && abs(y - I32(har + HAR_TARGET_Y)) < TARGET_CLOSE;
    if (!there && x >= WALL_LEFT && x <= WALL_RIGHT) return;
    ICOUNT(35);
    I32(har + HAR_X) = PIXELS(I32(har + HAR_TARGET_X));
    I32(har + HAR_Y) = PIXELS(I32(har + HAR_TARGET_Y));
    I32(har + HAR_TARGET_X) = 0;
    I32(har + HAR_TARGET_Y) = 0;
    U32(har + HAR_TICK)++;
    if (U16(TAG_AT_OPPONENT)) face_like_thrower(har, opponent);
    if (tagged(TAG_CF)) har_face(har, pixel(I32(har + HAR_X)) <= MIDDLE);
    U8(har + HAR_SHOWN_MOVE) = 0;
}

/* Run the robot's script for this frame and do what it asks for. */
static void script_advance(gptr har, struct look *look) {
    ICOUNT(38);
    gptr opponent = U32(har + HAR_OPPONENT);
    run_script(har);
    slow_down(har);
    apply_to_fight(har);
    if (!(U8(g_replay_flags) & 2)) apply_tags(har, look);

    if (is_hurt_or_blocks(har) && !(U8(opponent + HAR_FLAGS) & HAR_THROWING) && !is_finisher(current_category(opponent)))
        U8(har + HAR_FLAGS3) |= DRAWN_BEHIND;
    if (tagged(TAG_BF)) look->opacity = U8(TAG_BLEND_VALUE);
    if (tagged(TAG_BM)) {
        U8(har + HAR_SHOWN_MOVE) = U8(TAG_BLEND_VALUE);
        if (!U32(har + HAR_TARGET_X) && !U32(har + HAR_TARGET_Y)) U16(har + HAR_SHOWN_TICK) = 0;
    }
    if (tagged(TAG_BB)) arena_shake(U32(g_buttons), 0, I16(TAG_BLEND_VALUE));
    if (tagged(TAG_BL)) arena_shake(U32(g_buttons), I16(TAG_BLEND_VALUE), 0);
    set_bits(opponent + HAR_SIDE, 0x40, tagged(TAG_AG));
    if (tagged(TAG_AM)) choose_target(har, opponent);
    if (tagged(TAG_BX)) U8(har + HAR_SHOWN_MOVE) = 0;
    walk_to_target(har, opponent);
}

/* ---- drawing --------------------------------------------------------------------------------------- */

/* A script has just been run: what else changes how its sprite is drawn. */
static void add_draw_flags(gptr har) {
    ICOUNT(9);
    if (frozen(har)) U16(TAG_DRAW) |= 0x400;
    U16(TAG_DRAW) |= U16(har_pilot(har) + PILOT_DRAW_FLAGS);
}

/* Add a move's sprite to the draw list. */
static void draw_move(gptr har, struct look *look, gptr m, int32_t x, int32_t y) {
    enum { MIRRORED = 1, UPSIDE_DOWN = 4 };              /* TAG_DRAW */
    ICOUNT(45);
    sand_robot(har, sprite_shown(m), pixel(I32(har + HAR_X)) + x, pixel(I32(har + HAR_Y)) + y);
    gusts_robot(har, sprite_shown(m), pixel(I32(har + HAR_X)) + x, pixel(I32(har + HAR_Y)) + y, U16(TAG_DRAW) ^ har_faces_left(har));
    look->place = (int16_t)draw_list_add(U32(g_anim_table), look->place, pixel(I32(har + HAR_X)) + x, pixel(I32(har + HAR_Y)) + y, sprite_shown(m),
                                         U16(TAG_DRAW) ^ har_faces_left(har), U8(TAG_POS_X), U8(TAG_POS_Y), look->opacity, 0xFF, 0xFF, 15, look->extra);
    draw_list_thing(look->place, GLIDE_ROBOT + (uint32_t)har_side(har), false);
    gptr pose = poses_picture(har, m);
    const uint32_t flags = (poses_upright(har_side(har)) ? U16(TAG_DRAW) & ~(MIRRORED | UPSIDE_DOWN) : U16(TAG_DRAW)) ^ (uint32_t)har_faces_left(har);
    draw_list_pose(look->place, pose, flags);
    chains_robot(har, pixel(I32(har + HAR_X)) + x, pixel(I32(har + HAR_Y)) + y, U16(TAG_DRAW) ^ har_faces_left(har));
    if (m == har_move(har))
        trail_shown_as(har_side(har), pose ? pose : sprite_shown(m), pixel(I32(har + HAR_X)) + x, pixel(I32(har + HAR_Y)) + y, flags);
}

#define JUMP_LIFT 60                                    /* jumping robots are drawn this much higher */

/* Jumping: the sprite depends on how fast the robot rises or falls. */
static void draw_jumping(gptr har, struct look *look) {
    ICOUNT(35);
    gptr m = MOVE(har, STATE_JUMP);
    bool super = U8(har + HAR_JUMP_FLAGS + 1) & 1;
    double speed = dbl_from_int(pixel(I32(har + HAR_SPEED_Y)));
    if (!super) speed = dbl_mul(speed, -1.0);
    har_run_move_script(har, STATE_JUMP, dbl_to_int(dbl_mul(dbl_add(speed, 20.0), 10.0)));
    if (!(U8(har + HAR_JUMP_FLAGS) & 0x80) && !super && (U16(m + MOVE_FLAGS) & 0x1F) > U8(har + HAR_JUMP_SPRITE)) {
        ICOUNT(25);
        U8(m + MOVE_FLAGS) = (uint8_t)((U8(m + MOVE_FLAGS) & 0xE0) | (U8(har + HAR_JUMP_SPRITE) & 0x1F));
        U16(TAG_DRAW) = 0;
    }
    add_draw_flags(har);
    draw_move(har, look, m, 0, -JUMP_LIFT);
}

/* How far below the sprite its shadow is worked out from. A robot that is thrown has the thrower's. */
static int32_t shadow_offset(gptr har, gptr opponent) {
    ICOUNT(18);
    uint32_t state = U8(har + HAR_STATE), category = current_category(opponent);
    if (state == STATE_JUMP) return I16(TAG_OFFSET_Y) - JUMP_LIFT;
    bool thrown = U8(opponent + HAR_FLAGS) & HAR_THROWING ||
                  (U8(har + HAR_BONUS) & 6 && (is_finisher(category) || category == CAT_SPECIAL || category == CAT_THROW));
    if (state != STATE_HURT || !thrown) return I16(TAG_OFFSET_Y);
    return I16(TAG_OFFSET_Y) + pixel(I32(har + HAR_Y) - I32(opponent + HAR_Y));
}

static void har_draw(gptr har, struct look *look) {
    enum { IN_FRONT = 60, BEHIND = 17, BEFORE_BOTH = 32 /* of the places that fight_frame_draw gives them */ };
    ICOUNT(30);
    gptr opponent = U32(har + HAR_OPPONENT), m = har_move(har);
    uint32_t shown = U8(har + HAR_SHOWN_MOVE);
    if (U8(opponent + HAR_FACING) & 0x7C && !(U8(har + HAR_FLAGS) & HAR_THROWING) && !U32(g_fight_over)) look->place = (int16_t)(look->place + 5);
    if (U8(har + HAR_FLAGS3) & DRAWN_IN_FRONT) look->place = IN_FRONT;
    if (U8(har + HAR_FLAGS3) & DRAWN_BEHIND) look->place = BEHIND;
    int32_t round = FIXED ? spin_place(har, BEHIND, BEFORE_BOTH) : 0;
    if (round) look->place = round;
    add_draw_flags(har);
    if (tagged(TAG_BY)) look->extra &= ~(uint32_t)CASTS_SHADOW;
    if (U8(m + MOVE_FLAGS) & 0x80) return;               /* the letter Z: nothing */

    if (shown) {
        ICOUNT(40);
        m = MOVE(har, shown);
        har_run_move_script(har, (int32_t)shown, I16(har + HAR_SHOWN_TICK));
        add_draw_flags(har);
        if (!(U8(m + MOVE_FLAGS) & 0x80)) draw_move(har, look, m, I16(TAG_OFFSET_X) * look->forward, I16(TAG_OFFSET_Y));
        U16(har + HAR_SHOWN_TICK)++;
        if (I16(har + HAR_SHOWN_TICK) >= I16(m + MOVE_TICKS)) U16(har + HAR_SHOWN_TICK) = 0;
    } else if (U8(har + HAR_STATE) == STATE_JUMP) {
        draw_jumping(har, look);
    } else {
        if (U8(har + HAR_FLAGS3) & 0x80 && !pilot_beaten(har_other_pilot(har)) && U8(har + HAR_STATE) == STATE_STAND) {
            ICOUNT(10);
            m = MOVE(har, STATE_WALK);
            har_run_move_script(har, STATE_WALK, I16(har + HAR_TICK));
            add_draw_flags(har);
        }
        draw_move(har, look, m, I16(TAG_OFFSET_X) * look->forward, I16(TAG_OFFSET_Y));
    }
    if (U8(g_options) & SHADOWS) I32(U32(g_anim_table) + (uint32_t)look->place * 0x54 + 0x10) = shadow_offset(har, opponent);
    U8(har + HAR_FLAGS3) &= (uint8_t)~(DRAWN_IN_FRONT | DRAWN_BEHIND);
}

/* Animate a robot for a frame of the fight, and draw it at `place` in the draw list. */
void har_animate(gptr har, int32_t place) {
    struct look look = {.place = (int16_t)place, .opacity = 0xFF, .extra = U8(g_options) & SHADOWS ? CASTS_SHADOW : 0, .forward = har_faces_left(har) ? -1 : 1};
    script_advance(har, &look);
    har_draw(har, &look);
}
