/* The fence of the Power Plant, as sparks and scrap meet it. Not part of the original, where they fly out at the sides.
 *
 * It is a box of posts at equal distances, with seven chains that hang between each two of them and a rail on top. What flies hits one of
 * these, or goes through between them, below the lowest chain or over the rail. Outside there is as much floor, so it lies there or
 * bounces back against the fence from the other side, and it is seen behind the posts and the chains.
 *
 * Only the window shows this: nothing in the fight may read what is here. */
#include <math.h>
#include <string.h>

#include "fence.h"
#include "guest.h"
#include "icepit.h"
#include "painted.h"
#include "plant.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, GROUND = 190, POWER_PLANT = 2 };

/* Measured in the picture (ARENA2.BK), in the units of `rooms` (particles.c): pixels, as large as they are where the robots fight. */
#define SIDE 136.0                      /* from the middle to the posts at each side, on the ground */
#define LEANS 0.035                     /* and so much less for each pixel above it, as the picture shows them */
#define BACK 322.0                      /* from the robots to the posts at the back */
#define APART 54.0                      /* a post from the next one; there is one in each corner at the back */
#define POST 3.0                        /* half as thick as a post, */
#define FOOT 5.0                        /* and as its foot, */
#define FOOT_HIGH 10.0                  /* which is so high */
#define LOWEST_CHAIN 32.0               /* how high it hangs on the posts, */
#define NEXT_CHAIN 31.3                 /* and how much higher the next one does */
#define SAGS 6.5
#define CHAIN 1.2                       /* half as thick as a chain */
#define RAIL 232.0
#define RAIL_THICK 5.0
enum { CHAINS = 7 };

static bool there, marked;
static uint8_t pixels[WIDTH * HEIGHT];  /* where the picture shows any of it */

/* A fight is about to begin. */
void fence_prepare(void) {
    there = U8(g_arena) == POWER_PLANT;
    marked = false;
}
bool fence_there(void) { return there; }

static double side_at(double height) { return SIDE - LEANS * height; }

/* ---- hitting it --------------------------------------------------------------------------------------------- */

/* Bounce off something round, whose middle is `off` away from the way of what hits it, of `reach` at which they touch. `through` is the
   speed through the fence, `along` the one in the direction of `off`. */
static void bounce(double *through, double *along, double off, double reach, double keeps) {
    double sideways = off / reach, against = sqrt(1 - sideways * sideways) * (*through > 0 ? -1 : 1);
    double speed = *through * against + *along * sideways;
    if (speed >= 0) return;
    *through -= (1 + keeps) * speed * against;
    *along -= (1 + keeps) * speed * sideways;
}

/* Something goes through the fence, at `at` along it, from the corner at the back, and so high. The three speeds are through it, along it and
   up. Returns whether it has hit anything. */
static bool hits(double at, double height, double radius, double *through, double *along, double *up) {
    const double POST_KEEPS = 0.6, CHAIN_KEEPS = 0.35;  /* of the speed; chains give way */
    if (height > RAIL + RAIL_THICK + radius) return false;
    double off = at - APART * round(at / APART), reach = radius + (height < FOOT_HIGH ? FOOT : POST);
    if (fabs(off) < reach) {
        bounce(through, along, off, reach, POST_KEEPS);
        return true;
    }
    off = height - RAIL, reach = radius + RAIL_THICK;
    if (fabs(off) < reach) {
        bounce(through, up, off, reach, POST_KEEPS);
        return true;
    }
    double part = at / APART - floor(at / APART), hangs = SAGS * 4 * part * (1 - part);
    double chain = round((height + hangs - LOWEST_CHAIN) / NEXT_CHAIN);
    if (chain < 0 || chain >= CHAINS) return false;
    off = height + hangs - LOWEST_CHAIN - NEXT_CHAIN * chain, reach = radius + CHAIN;
    if (fabs(off) >= reach) return false;
    bounce(through, up, off, reach, CHAIN_KEEPS);
    return true;
}

/* What comes off a robot at the fence begins inside of it. */
void fence_keep_in(struct flying *f, double radius) {
    if (!there) return;
    double most = side_at(GROUND - f->y) - POST - radius;
    if (fabs(f->x) > most) f->x = f->x < 0 ? -most : most;
}

/* Something has flown from one place to another in a frame. If it has met the fence on its way, it stays there and has another speed. */
void fence_meet(struct flying *f, double from_x, double from_y, double from_z, double radius) {
    const double NEXT_TO_IT = 0.1;
    if (!there) return;
    double height = GROUND - f->y, from_height = GROUND - from_y, up = -f->speed_y;
    for (int side = -1; side <= 1; side += 2) {
        double before = from_x * side - side_at(from_height), after = f->x * side - side_at(height);
        if ((before < 0) == (after < 0)) continue;
        double part = before / (before - after), z = from_z + (f->z - from_z) * part, high = from_height + (height - from_height) * part;
        if (z > BACK) continue;                         /* around it, behind the corner */
        double through = f->speed_x * side, along = -f->speed_z;
        if (!hits(BACK - z, high, radius, &through, &along, &up)) continue;
        f->speed_x = through * side, f->speed_z = -along, f->speed_y = -up;
        f->x = (side_at(height) + (through < 0 ? -NEXT_TO_IT : NEXT_TO_IT)) * side, f->z = z;
        return;
    }
    if ((from_z < BACK) == (f->z < BACK)) return;
    double part = (BACK - from_z) / (f->z - from_z), x = from_x + (f->x - from_x) * part, high = from_height + (height - from_height) * part;
    if (fabs(x) > side_at(high)) return;
    double through = f->speed_z, along = f->speed_x;
    if (!hits(x + SIDE, high, radius, &through, &along, &up)) return;
    f->speed_z = through, f->speed_x = along, f->speed_y = -up;
    f->z = BACK + (through < 0 ? -NEXT_TO_IT : NEXT_TO_IT), f->x = x;
}

/* ---- being seen behind it ------------------------------------------------------------------------------------- */

bool fence_outside(double x, double y, double z) { return there && (z > BACK || fabs(x) > side_at(GROUND - y)); }

/* Find it in the arena's picture. Before the sky it has the same colours, see `posts` in painted.c. Before the floor it is blue, but for the
   chains on the right, which are nearly black, as in rain.c. */
static void pixels_mark(void) {
    enum { FLOOR = 123, BLUE_FROM = 128, BLUE_TO = 146, DARK_TO = 106, CHAINS_FROM = 222, CHAINS_END = 176 };
    gptr picture = U32(U32(g_buttons) + 0x14);          /* see frame_save */
    marked = true;
    memset(pixels, 0, sizeof pixels);
    memcpy(pixels, painted_fence(), FLOOR * WIDTH);
    for (int32_t i = FLOOR * WIDTH; picture && i < WIDTH * HEIGHT; i++) {
        uint8_t color = plant_unshadowed((uint32_t)i, U8(picture + (uint32_t)i));
        pixels[i] = (color >= BLUE_FROM && color <= BLUE_TO) || (color <= DARK_TO && i % WIDTH >= CHAINS_FROM && i / WIDTH < CHAINS_END);
    }
}

/* Whether a post or a chain is in front of what is outside, at a pixel of the frame. */
bool fence_hides(int32_t x, int32_t y) {
    if (!marked) pixels_mark();
    return x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && pixels[y * WIDTH + x];
}
