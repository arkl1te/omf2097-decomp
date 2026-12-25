/* Thin smoke below the ceiling of the Fire Pit, from its torches. Not part of the original.
 *
 * It is drawn over the game's frame whenever the picture goes to the window, as the clouds of the Power Plant are (plant.c), at the pace of
 * the fight, and only where the frame shows the arena's own picture, so it is behind everything else. The fight doesn't know of it: nothing
 * in it may read what is here.
 *
 * The smoke lies in a flat layer that is seen from below, so farther back, which is lower in the picture, its billows are smaller and
 * slower. It drifts to one side, curls on the way, and hangs down farther in some places than in others. It is as fine as the pixels of the
 * game, and has a colour of the walls, so it gets brighter and darker with them. */
#include <math.h>

#include "elements.h"
#include "guest.h"
#include "icepit.h"
#include "particles.h"
#include "runtime.h"
#include "shared.h"
#include "smoke.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { ROWS = 72, ALL = ROWS * WIDTH };                 /* it never hangs down farther */
enum { COLOR = 127 };                                   /* of the walls where the torches light them */
#define FRAMES 48.0                                     /* of a fight, in a second */

/* How it looks. Lengths are in the game's pixels, at the top of the picture, and times in seconds. */
#define THICK 0.20f                                     /* how much of the ceiling the thickest smoke hides, 0..1 */
#define THIN 0.12f                                      /* how much of that is there everywhere */
#define HANGS 52.0f                                     /* how far down it is seen, */
#define UNEVEN 22.0f                                    /* and how much farther or less far that can be */
#define SPEED 5.0f
#define BILLOW 50.0f                                    /* the size of one */
#define CURLS 0.75f                                     /* how far it is out of its place, in billows */
#define HORIZON 112.0f                                  /* the row where the ceiling would end, see `rooms` in particles.c */

static bool there;
static double clock_from, clock_to, clock_now;          /* frames, as in rain.c */
static double way;                                      /* 1 = to the right, -1 = to the left */
static uint8_t picture[ALL];                            /* the arena without anything in it */
static uint8_t before[ALL], status[ALL];                /* the bars, names and points at the top; 0 = nothing of them */

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

/* ---- the fight ------------------------------------------------------------------------------------------------------------ */

/* A fight is about to begin. While Ice is there the torches are out. */
void smoke_begin(void) {
    smoke_stop();
    if (U8(g_arena) != ARENA_FIRE_PIT || U8(g_hidden_opponent) == OF_ICE || !particles_smooth() || !U32(U32(g_buttons) + 0x14)) return;
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);          /* see frame_save */
    way = now_ns() >> 10 & 1 ? 1 : -1;                  /* not the game's random numbers: they decide the fight */
    there = true;
}

void smoke_stop(void) {
    there = false;
    clock_from = clock_to = clock_now = 0;
    memset(status, 0, sizeof status);
}

bool smoke_there(void) { return there; }

/* Around drawing what is at the top of the screen, which can have the colours of the arena. */
void smoke_status_begin(void) {
    if (there) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void smoke_status_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!there) return;
    for (int32_t i = 0; i < ALL; i++) status[i] = frame[i] != before[i];
}

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void smoke_time_goes_by(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
}

/* ---- the window ------------------------------------------------------------------------------------------------------------ */

/* How much of what is behind it the smoke hides at each pixel, so many seconds after the start. */
static void smoke_move(float *hides, double seconds) {
    enum { MOST = 3200 };                               /* then it jumps once, or the numbers would get too large for the noise */
    float time = (float)fmod(seconds, MOST), moved = (float)way * SPEED * time / BILLOW;
    for (int32_t y = 0; y < ROWS; y++) {
        float near = 1 - (float)y / HORIZON, down = HORIZON / BILLOW / near;
        for (int32_t x = 0; x < WIDTH; x++) {
            float u = (float)(x - WIDTH / 2) / (near * BILLOW) - moved, v = down;
            float lowest = HANGS + UNEVEN * (2 * vapor_noise(u * 0.8f + 31, time * 0.06f) - 1), high = 1 - (float)y / lowest;
            hides[y * WIDTH + x] = 0;
            if (high <= 0) continue;
            float curl_u = vapor_noise(u * 1.3f + 7, v * 1.3f + time * 0.10f) - 0.5f, curl_v = vapor_noise(u * 1.3f + 40, v * 1.3f - time * 0.08f + 19) - 0.5f;
            u += 2 * CURLS * curl_u, v += 2 * CURLS * curl_v;
            float dense = 0.52f * vapor_noise(u, v * 1.4f + time * 0.04f) + 0.30f * vapor_noise(u * 2 + 11, v * 2.8f - time * 0.06f)
                        + 0.18f * vapor_noise(u * 4 + 23, v * 5.6f + time * 0.12f);
            hides[y * WIDTH + x] = THICK * smooth(high * 1.4f) * (THIN + (1 - THIN) * smooth((dense - 0.36f) / 0.30f));
        }
    }
}

/* Put it into the window, where the frame's corner is at (left, top) in steps of 1/N. `covered` says where something else is, or is 0. */
static void smoke_put(uint32_t *window, int32_t left, int32_t top, const uint8_t *covered, int32_t *first, int32_t *last) {
    static float hides[ALL];
    uint8_t rgb[3];
    vga_palette_get(COLOR, &rgb[0], &rgb[1], &rgb[2]);
    const float smoke[4] = {rgb[0] * 255.0f / 63, rgb[1] * 255.0f / 63, rgb[2] * 255.0f / 63, 255};
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    smoke_move(hides, clock_now / FRAMES);
    for (int32_t y = 0; y < ROWS; y++) {
        int32_t v0 = y * N + top < 0 ? 0 : y * N + top, v1 = (y + 1) * N + top > HEIGHT * N ? HEIGHT * N : (y + 1) * N + top;
        if (v0 >= v1) continue;
        for (int32_t x = 0; x < WIDTH; x++) {
            float part = hides[y * WIDTH + x];
            if (part <= 0 || (covered && covered[y * WIDTH + x])) continue;
            int32_t u0 = x * N + left < 0 ? 0 : x * N + left, u1 = (x + 1) * N + left > WIDTH * N ? WIDTH * N : (x + 1) * N + left;
            for (int32_t v = v0; v < v1; v++)
                for (int32_t u = u0; u < u1; u++) {
                    uint32_t *at = &window[v * WIDTH * N + u], color = 0;
                    for (int32_t c = 0; c < 4; c++) {   /* the last one is how much of the frame it hides: the window can still be empty here */
                        float own = (float)(*at >> 8 * c & 0xFF);
                        color |= (uint32_t)(own + (smoke[c] - own) * part + 0.5f) << 8 * c;
                    }
                    *at = color;
                }
        }
        if (v0 < *first) *first = v0;
        if (v1 > *last) *last = v1;
    }
}

/* Draw it as it is at this moment into the window. `menu` says where another picture is over the fight. */
void smoke_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    static uint8_t covered[ALL];
    if (!there) return;
    for (int32_t i = 0; i < ALL; i++) covered[i] = menu[i] || status[i] || frame[i] != picture[i];
    smoke_put(window, left, top, covered, first, last);
}

/* The same into a picture that is put together from its parts (glide.c), of which only the background is there yet. */
void smoke_scene_draw(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (there) smoke_put(window, left, top, 0, &first, &last);
}
