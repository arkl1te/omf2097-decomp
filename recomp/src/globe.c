/* The spheres of the Fire Pit: balls of dark red metal, glowing from the fire below, that really reflect the room. Not part of the original, where they are painted as
 * if they did: dark, with the fire below the floor as a yellow spot at the bottom, wherever they are.
 *
 * From each pixel of a sphere a line of sight bounces off into the room that `rooms` in particles.c describes, and what it meets there is
 * taken from the arena's picture: the walls with the pillars and torches, whose flames are those of the frame, the ceiling and the floor.
 * The half of the room behind the eye isn't in the picture; it is taken for the same as the back. The robots, and what they throw, are
 * flat in the frame: here they are as thick as THICK says.
 *
 * The spheres are only drawn into the window (pearl.c), in the pixels of the game. In its frame they stay as they are painted, as it knows
 * by their colours that a robot touches one. The fight doesn't know of any of this, and nothing in it may read what is here. */
#include <math.h>

#include "dents.h"
#include "globe.h"
#include "glow.h"
#include "guest.h"
#include "icepit.h"
#include "mirrors.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { TORCHES = 4 /* animations 1 to 4 */ };
enum { FIRE_FROM = 152, FIRE_TO = 159 };                /* the holes in the floor: dark red to yellow */

/* How it looks. A sphere has only its own colours, those of the fire below the floor: the brighter what it reflects, the hotter the colour,
   from 0, dark red, over red and orange to HOTTEST, yellow. */
#define HOTTEST 7.0f
#define ROOM_HEAT 5.0f                  /* of something white in the room, */
#define THING_HEAT 5.0f                 /* and of a robot */
#define FLAMES_HEAT 11.0f               /* of the brightest flames */
#define BELOW_HEAT 7.2f                 /* the light from below: red, then orange, and yellow at the bottom */
#define THROUGH 0.86f                   /* how much of that is left where a robot is in the way, 0..1 */
#define EDGE_HEAT 1.0f                  /* the light that its edge catches */
#define OWN_COLOR 0.30f                 /* how much of the colour of what it reflects is left, 0..1 */
#define FIRE_GLOWS 22.0f                /* the light that the reflection of fire gives off, see GLOW_ONE */
#define THICK 17.0f                     /* half of a robot, in pixels */
enum { FINE = 4 };                      /* lines of sight for a pixel, across and down */

/* The room, see `rooms` in particles.c: x from the middle of the screen, y as on the screen where the robots fight, z behind them. */
#define HORIZON 112.0f
#define DISTANCE 290.0f
#define FLOOR 190.0f
#define CEILING -30.0f
#define NEAREST -30.0f                  /* the floor that is nearer than that isn't in the picture */
#define TALL 1.2f                       /* a pixel is so much higher than it is wide */
static const struct { float x, z; } corners[] = {{-165, 0}, {-143, 172}, {0, 261}, {143, 172}, {165, 0}, {0, -95}};
enum { WALLS = 6 };
static const int8_t looks_like[WALLS][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {3, 2}, {2, 1}};      /* the corners of the wall that it is in the picture */

static uint8_t before[WIDTH * HEIGHT];
/* A frame: the arena with its torches, and what is in it, 0 = nothing. */
static struct scene {
    uint8_t room[WIDTH * HEIGHT], things[WIDTH * HEIGHT];
    bool flames[WIDTH * HEIGHT];
    bool reflects[GLIDE_THINGS];
} drawn, shown;
static uint8_t moving[WIDTH * HEIGHT];                  /* the things in slow motion */
static bool in_scene;

static bool there(void) { return U8(g_arena) == ARENA_FIRE_PIT && particles_smooth(); }

/* ---- the frame ------------------------------------------------------------------------------------------------ */

void globes_frame_begin(void) {
    if (!there()) return;
    memcpy(drawn.room, mem + U32(U32(g_buttons) + 0x14), sizeof drawn.room);            /* see frame_save */
    memset(drawn.things, 0, sizeof drawn.things);
    memset(drawn.flames, 0, sizeof drawn.flames);
    memset(drawn.reflects, 0, sizeof drawn.reflects);
}

/* Around drawing any sprite of the fight. */
void globe_part_begin(void) {
    if (there()) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void globe_part_end(uint32_t thing) {
    if (!there() || thing < GLIDE_OBJECT) return;
    const uint8_t *now = mem + U32(g_frame_buffer);
    bool torch = thing > GLIDE_ANIMATION && thing <= GLIDE_ANIMATION + TORCHES;
    if (!torch && (thing >= GLIDE_ANIMATION || (thing < GLIDE_ROBOT && mirrors_is_lamp(thing - GLIDE_OBJECT)))) return;
    drawn.reflects[thing] = !torch;
    for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) {
        if (now[i] == before[i]) continue;
        if (torch) drawn.room[i] = now[i], drawn.flames[i] = true;
        else drawn.things[i] = dents_color(i, now[i]);
    }
}

void globes_frame_shown(void) {
    if (there()) shown = drawn;
}

/* In slow motion the picture is put together from its parts (glide.c). First give all of them, each with its corner at (x, y) in steps
   of 1/N. */
void globes_scene_begin(void) {
    in_scene = there();
    if (in_scene) memset(moving, 0, sizeof moving);
}
void globes_scene_part(uint32_t thing, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    if (!in_scene || !shown.reflects[thing]) return;
    int32_t left = (int32_t)lround((double)x / N), top = (int32_t)lround((double)y / N);
    for (int32_t i = 0; i < width * height; i++) {
        int32_t u = left + i % width, v = top + i / width;
        if (solid[i] && u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) moving[v * WIDTH + u] = colors[i];
    }
}
void globes_scene_end(void) { in_scene = false; }

/* ---- the room ------------------------------------------------------------------------------------------------- */

struct place { float x, y, z; };
static struct place times(struct place a, float by) { return (struct place){a.x * by, a.y * by, a.z * by}; }
static struct place plus(struct place a, struct place b) { return (struct place){a.x + b.x, a.y + b.y, a.z + b.z}; }
static float along(struct place a, struct place b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static struct place of_length_1(struct place a) { return times(a, 1 / sqrtf(along(a, a))); }

static struct { int32_t x0, y0, x1, y1; } around;       /* where the things are */
static const uint8_t *things;

static void things_find(void) {
    things = in_scene ? moving : shown.things;
    around.x0 = WIDTH, around.y0 = HEIGHT, around.x1 = around.y1 = 0;
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            if (!things[y * WIDTH + x]) continue;
            if (x < around.x0) around.x0 = x;
            if (x >= around.x1) around.x1 = x + 1;
            if (y < around.y0) around.y0 = y;
            if (y >= around.y1) around.y1 = y + 1;
        }
}

/* The colour of the robot, or of another thing, that is seen from `from` in the direction `way`, or 0. What is in the frame at (x, y) is
   there from -THICK to THICK. */
static uint8_t thing_seen(struct place from, struct place way) {
    const float ITSELF = GLOBE_WIDTH / 2.0f + 2;
    float fast = fmaxf(fabsf(way.x), fabsf(way.y)), deep = fabsf(way.z);
    if (fast < 0.05f) return 0;
    float step = 1 / fast, last = deep > 0.001f ? THICK / deep : 1000, x = from.x + WIDTH / 2;
    for (float t = ITSELF / hypotf(way.x, way.y * TALL); t < last; t += step) {
        float u = x + way.x * t, v = from.y + way.y * t;
        if ((way.x <= 0 && u < around.x0) || (way.x >= 0 && u >= around.x1) || (way.y <= 0 && v < around.y0) || (way.y >= 0 && v >= around.y1)) return 0;
        if (u < around.x0 || u >= around.x1 || v < around.y0 || v >= around.y1) continue;
        uint8_t color = things[(int32_t)v * WIDTH + (int32_t)u];
        if (!color) continue;
        /* It is round: what is nearer to its middle is farther to the front. */
        for (float in = 1 + deep * t * 0.6f; in > 0; in--) {
            int32_t p = (int32_t)(u + way.x * step * in), q = (int32_t)(v + way.y * step * in);
            if (p >= 0 && p < WIDTH && q >= 0 && q < HEIGHT && things[q * WIDTH + p]) return things[q * WIDTH + p];
        }
        return color;
    }
    return 0;
}

/* The pixel of the arena's picture that is seen from `from` in the direction `way`, and whether that is on the floor. */
static int32_t room_seen(struct place from, struct place way, bool *floor) {
    float t = way.y > 0 ? (FLOOR - from.y) / way.y : way.y < 0 ? (CEILING - from.y) / way.y : 1e9f, part = 0;
    int wall = -1;
    for (int i = 0; i < WALLS; i++) {
        float ax = corners[i].x, az = corners[i].z, bx = corners[(i + 1) % WALLS].x - ax, bz = corners[(i + 1) % WALLS].z - az;
        float across = way.x * bz - way.z * bx;         /* > 0 or < 0: which side it comes from */
        if (fabsf(across) < 1e-6f) continue;
        float at = ((ax - from.x) * bz - (az - from.z) * bx) / across, p = ((ax - from.x) * way.z - (az - from.z) * way.x) / across;
        if (at > 0 && at < t && p >= 0 && p <= 1) t = at, part = p, wall = i;
    }
    struct place hit = plus(from, times(way, t));
    *floor = wall < 0 && way.y > 0;
    if (wall >= 0) {
        int a = looks_like[wall][0], b = looks_like[wall][1];
        hit.x = corners[a].x + (corners[b].x - corners[a].x) * part, hit.z = corners[a].z + (corners[b].z - corners[a].z) * part;
    } else if (*floor) {
        if (hit.z < NEAREST) hit.z = 2 * NEAREST - hit.z;
    } else {
        const float SEEN_FROM = 78;                     /* nearer than that the ceiling is above the picture */
        if (hit.z < SEEN_FROM) hit.z = 2 * SEEN_FROM - hit.z;
    }
    float size = DISTANCE / (DISTANCE + hit.z);
    int32_t u = (int32_t)(WIDTH / 2 + hit.x * size), v = (int32_t)(HORIZON + (hit.y - HORIZON) * size);
    u = u < 0 ? 0 : u >= WIDTH ? WIDTH - 1 : u, v = v < 0 ? 0 : v >= HEIGHT ? HEIGHT - 1 : v;
    return v * WIDTH + u;
}

/* The fire below the floor, if it is seen through a hole at a pixel of the picture. The picture shows the holes from the side; the steeper
   one looks down, the wider they are, and the hotter is what is seen there. `steep`: 1 = straight down. */
static uint8_t hole_seen(int32_t i, float steep) {
    static const int32_t next_to[] = {0, 1, -1, -WIDTH, WIDTH};
    for (int32_t k = 0; k < (steep > 0.6f ? 5 : 1); k++) {
        int32_t at = i + next_to[k];
        uint8_t color = at < WIDTH * HEIGHT ? shown.room[at] : 0;
        if (color >= FIRE_FROM && color <= FIRE_TO) return (uint8_t)(color + lroundf((FIRE_TO - color) * steep * steep));
    }
    return 0;
}

/* ---- the sphere ----------------------------------------------------------------------------------------------- */

/* Its outline is the original's. */
static bool is_solid(int32_t x, int32_t y) {
    float u = (x + 0.5f) / (GLOBE_WIDTH / 2.0f) - 1, v = (y + 0.5f) / (GLOBE_HEIGHT / 2.0f) - 1;
    return u * u + v * v < 1;
}

static struct ice_color heat_color(const struct ice_color *palette, float heat) {
    int32_t from = heat >= HOTTEST ? (int32_t)HOTTEST - 1 : (int32_t)heat;
    return ice_mix(palette[FIRE_FROM + from], palette[FIRE_FROM + from + 1], heat - (float)from);
}

/* What each pixel of a sphere shows whose middle is at this place of the frame. */
void globe_look(const struct ice_color *palette, float middle_x, float middle_y, struct globe_pixel to[GLOBE_HEIGHT][GLOBE_WIDTH]) {
    const float MOST = 150;                             /* it is always in the room */
    struct place middle = {middle_x - WIDTH / 2, middle_y, 0};
    middle.x = middle.x < -MOST ? -MOST : middle.x > MOST ? MOST : middle.x;
    if (middle.y > FLOOR - 1) middle.y = FLOOR - 1;
    things_find();

    /* the way from the eye to it, and what is to the right and down from there; here all lengths are as they really are */
    struct place way = of_length_1((struct place){middle.x, (middle.y - HORIZON) * TALL, DISTANCE});
    struct place right = of_length_1((struct place){way.z, 0, -way.x});
    struct place down = {way.y * right.z - way.z * right.y, way.z * right.x - way.x * right.z, way.x * right.y - way.y * right.x};
    if (down.y < 0) down = times(down, -1);

    float bright[256];                                  /* 0..1 */
    for (int i = 0; i < 256; i++) bright[i] = powf(0.35f * palette[i].r + 0.45f * palette[i].g + 0.2f * palette[i].b, 1.5f);         /* more contrast */

    for (int32_t y = 0; y < GLOBE_HEIGHT; y++)
        for (int32_t x = 0; x < GLOBE_WIDTH; x++) {
            struct globe_pixel *pixel = &to[y][x];
            *pixel = (struct globe_pixel){is_solid(x, y), {0, 0, 0}, 0};
            if (!pixel->there) continue;
            struct ice_color sum = {0, 0, 0};
            float heat = 0, fire = 0;
            int32_t count = 0;
            for (int32_t k = 0; k < FINE * FINE; k++) {
                float u = (x + (k % FINE + 0.5f) / FINE) / (GLOBE_WIDTH / 2.0f) - 1, v = (y + (k / FINE + 0.5f) / FINE) / (GLOBE_HEIGHT / 2.0f) - 1;
                float rest = 1 - u * u - v * v;
                if (rest <= 0) continue;
                float w = sqrtf(rest);
                struct place out = plus(plus(times(right, u), times(down, v)), times(way, -w));
                struct place then = plus(way, times(out, 2 * w));               /* `way` and `out` make an angle whose cosine is -w */
                float steep = then.y;
                then.y /= TALL;

                bool floor = false;
                float hot;
                uint8_t color = thing_seen(middle, then);
                float down_there = steep < 0.35f ? 0 : (steep - 0.35f) / 0.65f, below = BELOW_HEAT * down_there * (2 - down_there);
                bool thing = color;
                if (thing) hot = fmaxf(THING_HEAT * bright[color], (float)THROUGH * below);
                else {
                    int32_t i = room_seen(middle, then, &floor);
                    color = shown.room[i];
                    uint8_t hole = floor ? hole_seen(i, steep) : 0;
                    if (hole) color = hole, hot = (float)(hole - FIRE_FROM);
                    else hot = (shown.flames[i] ? FLAMES_HEAT : ROOM_HEAT) * bright[color];
                    hot = fmaxf(hot, below);
                    if (hole || shown.flames[i]) fire += fminf(hot / HOTTEST, 1);
                }
                hot = fminf(hot + EDGE_HEAT * (1 - w) * (1 - w), HOTTEST);
                heat += hot;
                struct ice_color seen = floor || (thing && below > 0) ? heat_color(palette, hot) : palette[color];
                sum.r += seen.r, sum.g += seen.g, sum.b += seen.b;
                count++;
            }
            if (!count) continue;
            heat /= (float)count;
            pixel->color = ice_mix(heat_color(palette, heat), (struct ice_color){sum.r / (float)count, sum.g / (float)count, sum.b / (float)count}, OWN_COLOR);
            pixel->glow = (uint8_t)(FIRE_GLOWS * fire / (float)count);
        }
}
