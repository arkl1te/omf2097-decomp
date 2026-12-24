/* Sparks and scrap between the game's frames. Not part of the original.
 *
 * The game moves them with each of its frames, about 48 times per second, by whole pixels; in slow motion that is ten times.
 * Here they aren't drawn into the frame but over it, whenever the picture goes to the window (host_present), on their way
 * from where the game had them in the last frame to where it has them in this one, at fractions of a pixel. So they are as
 * fast as the fight.
 *
 * They also fly away from the screen or towards it, which the game knows nothing of: it says how high they are, when they
 * bounce off the ground and how long they last, and what is sideways and in depth is worked out here (struct flight), in the
 * room that the arena's picture shows (struct room). The fight itself doesn't know: nothing in it may read what is here. */
#include <math.h>
#include <stdlib.h>

#include "finale.h"
#include "gates.h"
#include "dents.h"
#include "glow.h"
#include "har.h"
#include "icepit.h"
#include "mirrors.h"
#include "newsphoto.h"
#include "particles.h"
#include "pearl.h"
#include "rain.h"
#include "runtime.h"
#include "sand.h"
#include "shine.h"
#include "shot.h"
#include "spotlight.h"
#include "tags.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { GROUND = 190, FARTHEST = 60 /* pixels in a frame: more is no movement, as when REIN lets them rain */ };
enum { KINDS = 4 /* sparks, and three sorts of scrap */, SPRITES = 25, SPRITE_MAX = 32 };

/* What a robot's sparks and scrap look like, copied from its moves when the fight starts. */
struct sprite {
    int16_t x, y, width, height;        /* the corner, from the object's place */
    uint8_t color[SPRITE_MAX * SPRITE_MAX], solid[SPRITE_MAX * SPRITE_MAX];
};
static struct sprite sprites[2][KINDS][SPRITES];

/* An arena as its picture shows it. Places in it are in the game's pixels, as big as they are where the robots fight: x from
   the middle of the screen, y as on the screen, and z how far behind the robots, which is negative in front of them. */
struct room {
    double horizon;                     /* the row in which what is far away ends up */
    int corners;                        /* its walls, seen from above and clockwise; 0 = there are none */
    struct { double x, z; } corner[6];
    bool no_back;                       /* between corners 1 and 2 there is nothing: things can fly out there */
};
/* How far the robots are from the eye: in the Power Plant the posts at the sides are then as far apart as those at the back. */
#define DISTANCE 290.0
#define OPEN -1000.0                    /* the walls go on until past the screen, see `nearest` */
static const struct room rooms[] = {
    /* Stadium */ {144, 4, {{-157, OPEN}, {-157, 80}, {157, 80}, {157, OPEN}}},
    /* Danger Room: its far end is in the dark */ {98, 4, {{-166, OPEN}, {-166, 480}, {166, 480}, {166, OPEN}}},
    /* Power Plant: the fence */ {114, 4, {{-145, OPEN}, {-145, 322}, {145, 322}, {145, OPEN}}},
    /* Fire Pit: a hexagon, with the pillars in the three corners at the back */
    {112, 6, {{-165, 0}, {-143, 172}, {0, 261}, {143, 172}, {165, 0}, {0, -95}}},
    /* Desert: the force fields stand on the rods at both sides, are higher than the screen and end where the rods do. These are
       their inner edges, so that nothing comes to lie on a rod; the middle is 7 farther out */
    {97, 4, {{-52, OPEN}, {-159, 125}, {159, 125}, {52, OPEN}}, true},
};
static const struct room *room = &rooms[0];
/* The nearest they come to the screen, as z, and how large they are there and where the robots are. The sprites have their own
   size at the nearest place, and are smaller everywhere else. */
static double nearest, normal_size;

/* The way of an object through the room. */
struct flight {
    bool known;
    double x, y, z, speed_x, speed_y, speed_z;          /* y only counts for what the game lets fall through the ground */
    int32_t game_speed_y;
};
static struct flight flights[ARENA_OBJECTS];

/* One of the game's objects, by its place in the list, as the last frame shows it; and as the next one will, which is being
   drawn. */
struct particle {
    bool there, new;
    const struct sprite *sprite;
    double x, y, z, from_x, from_y, from_z;             /* see struct room; for a new one that is where it was made */
    float shadow;                       /* how far below it its shadow is worked out from */
    uint8_t opacity;
    bool mirrored, casts_shadow, spark;
};
static struct particle particles[ARENA_OBJECTS], next[ARENA_OBJECTS];
static int count, next_count;
static bool next_complete;

/* The last frame of the fight without them, and which of its pixels are in front of them. The first ones are being drawn,
   the others are on the screen. The game's own one still has the shots that are drawn over it (shot.c). */
static uint8_t drawn[WIDTH * HEIGHT], drawn_front[WIDTH * HEIGHT], before[WIDTH * HEIGHT], drawn_game[WIDTH * HEIGHT];
static uint8_t shown[WIDTH * HEIGHT], shown_front[WIDTH * HEIGHT], shown_game[WIDTH * HEIGHT], shown_before[WIDTH * HEIGHT];
enum { BY_ROBOT = 1, BY_MENU = 2, BY_OTHERS = 4 };       /* what covers a pixel */
static bool taking_photo, fight_ended;
static uint64_t ended_at;

static bool paused(void) { return U8(g_replay_flags) & 2; }     /* also while the photo is taken */

/* Whether they are shown this way at all. */
bool particles_smooth(void) {
    static int on = -1;
    if (on < 0) on = !getenv("OMF_PARTICLE_COST") || !atoi(getenv("OMF_PARTICLE_COST"));
#ifdef OMF_TRACE
    if (run_originals) return false;
#endif
    return on && FIXED;
}

/* The picture for the newspaper is made from the game's own frame: they are drawn into that one. */
void particles_for_photo(bool on) { taking_photo = on; }

void particles_clear(void) {
    memset(particles, 0, sizeof particles);
    memset(next, 0, sizeof next);
    memset(flights, 0, sizeof flights);
    count = next_count = 0;
    next_complete = fight_ended = false;
    glide_clear();
    shots_clear();
}

/* The fight is over, but its picture stays until the next screen has faded it out. */
void particles_fight_ends(void) {
    fight_ended = true;
    ended_at = now_ns();
}

/* ---- their looks --------------------------------------------------------------------------------------- */

static uint32_t kind_move(uint32_t kind) { return kind ? MOVE_SCRAP + kind - 1 : MOVE_SPARKS; }

/* Decode a sprite: see draw_runs in sprite.c. */
static void copy_sprite(struct sprite *to, gptr sprite) {
    gptr data = U32(sprite + SPRITE_DATA);
    memset(to, 0, sizeof *to);
    to->x = I16(sprite + SPRITE_X), to->y = I16(sprite + SPRITE_Y);
    to->width = I16(sprite + SPRITE_WIDTH), to->height = I16(sprite + SPRITE_HEIGHT);
    if (to->width > SPRITE_MAX) to->width = SPRITE_MAX;
    if (to->height > SPRITE_MAX) to->height = SPRITE_MAX;
    uint32_t row = 0, column = 0;
    for (uint32_t at = 0; data && at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at), n = code >> 2;
        at += 2;
        if ((code & 3) == 3) break;
        if ((code & 3) == 0) column = n;
        if ((code & 3) == 2) row = n, column = 0;
        if ((code & 3) != 1) continue;
        for (uint32_t i = 0; i < n; i++)
            if (row < SPRITE_MAX && column + i < SPRITE_MAX) {
                to->color[row * SPRITE_MAX + column + i] = U8(data + at + i);
                to->solid[row * SPRITE_MAX + column + i] = 1;
            }
        at += n;
    }
}

/* ---- the room ------------------------------------------------------------------------------------------ */

/* How large something is at the depth z, compared to where the robots are. */
static double perspective(double z) { return DISTANCE / (DISTANCE + z); }

static void room_prepare(void) {
    enum { LOWEST = 205 /* the row of the ground at the nearest place: what lies there can still be seen */ };
    room = &rooms[arena_base() < sizeof rooms / sizeof *rooms ? arena_base() : 0];
    normal_size = (GROUND - room->horizon) / (LOWEST - room->horizon);
    nearest = DISTANCE * normal_size - DISTANCE;
}

/* ---- the light in the Danger Room ------------------------------------------------------------------------ */

/* Its picture is lit from above and in front, through the open end, and the roof of the tunnel is in the way of that light. So the
   floor gets darker towards the back, and at each depth it is dark above some height: on the walls the edge of the shadow comes
   down with the depth. All numbers here are measured in the picture (ARENA1.BK), where the light on the robots is 1.

   What is in the shadow still gets some of the light around it, such as the blue one below the roof. */
static bool dark_tunnel;
static uint8_t darkness;                /* the colour of the picture where no light gets to */

/* The colours around each place of the picture, 0..63, as means of squares. */
enum { SQUARE = 20, SQUARES_X = WIDTH / SQUARE, SQUARES_Y = HEIGHT / SQUARE };
static float around[SQUARES_Y][SQUARES_X][3];

static void around_prepare(gptr picture) {
    memset(around, 0, sizeof around);
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            for (int k = 0; k < 3; k++)
                around[y / SQUARE][x / SQUARE][k] += U8(g_robot_palette + 3 * U8(picture + y * WIDTH + x) + k) / (float)(SQUARE * SQUARE);
}

/* The colour around the place (x, y) of the picture, evenly between the squares. */
static void color_around(double x, double y, float color[3]) {
    double u = x / SQUARE - 0.5, v = y / SQUARE - 0.5;
    u = fmin(fmax(u, 0), SQUARES_X - 1.001), v = fmin(fmax(v, 0), SQUARES_Y - 1.001);
    int i = (int)u, j = (int)v;
    double a = u - i, b = v - j;
    for (int k = 0; k < 3; k++)
        color[k] = (float)((around[j][i][k] * (1 - a) + around[j][i + 1][k] * a) * (1 - b) + (around[j + 1][i][k] * (1 - a) + around[j + 1][i + 1][k] * a) * b);
}

/* The light on the ground, z behind the robots. */
static double light_on_ground(double z) {
    static const struct { double z, light; } seen_there[] = {{80, 1}, {127, 0.89}, {155, 0.79}, {186, 0.67}, {223, 0.5}, {266, 0.26},
                                                             {316, 0.22}, {377, 0.18}, {451, 0.07}, {544, 0.03}, {660, 0}};
    int last = sizeof seen_there / sizeof *seen_there - 1;
    if (z <= seen_there[0].z) return 1;
    for (int i = 0; i < last; i++)
        if (z < seen_there[i + 1].z)
            return seen_there[i].light + (seen_there[i + 1].light - seen_there[i].light) * (z - seen_there[i].z) / (seen_there[i + 1].z - seen_there[i].z);
    return 0;
}

/* The light on something `height` above the ground there. */
static double light_at(double height, double z) {
    const double SOFT_FROM = 0.45, SOFT_TO = 1.05;      /* the shadow's edge is soft: from here to there, of `edge` */
    const double BEGINS = 60;                           /* robots are never in the shadow, however high they jump */
    if (!dark_tunnel || z <= 0) return 1;
    double edge = 200 * exp(-z / 120), part = (height / edge - SOFT_FROM) / (SOFT_TO - SOFT_FROM);
    part = part < 0 ? 0 : part > 1 ? 1 : part;
    double shadow = part * part * (3 - 2 * part) * (z < BEGINS ? z / BEGINS : 1);
    return light_on_ground(z) * (1 - shadow);
}

static void light_prepare(void) {
    enum { DANGER_ROOM = 1, DARK_AT = 118 * WIDTH + 160 };
    const gptr picture = U32(U32(g_buttons) + 0x14);    /* see screen_collect_drawings */
    dark_tunnel = U8(g_arena) == DANGER_ROOM && picture;
    if (!dark_tunnel) return;
    darkness = U8(picture + DARK_AT);
    around_prepare(picture);
}

/* ---- flying ---------------------------------------------------------------------------------------------- */

/* The depth at which something has just gone through a wall, or its own if it started beyond that. */
static double depth_passed(const struct flight *f, double x, double z, double out_x, double out_z) {
    double beyond = (f->x - x) * out_x + (f->z - z) * out_z, speed = f->speed_x * out_x + f->speed_z * out_z;
    return beyond > 0 && speed >= beyond ? f->z - f->speed_z * beyond / speed : f->z;
}

/* A wall through (x, z), beyond which (out_x, out_z) points. What has got through is put back, and bounces off. */
static void wall(struct flight *f, double x, double z, double out_x, double out_z) {
    const double KEEPS = 0.8;           /* of its speed */
    double beyond = (f->x - x) * out_x + (f->z - z) * out_z, speed = f->speed_x * out_x + f->speed_z * out_z;
    if (beyond <= 0) return;
    f->x -= beyond * out_x;
    f->z -= beyond * out_z;
    if (speed <= 0) return;
    f->speed_x -= (1 + KEEPS) * speed * out_x;
    f->speed_z -= (1 + KEEPS) * speed * out_z;
}

static void walls(struct flight *f) {
    for (int i = 0; i < room->corners; i++) {
        int j = (i + 1) % room->corners;
        double x = room->corner[j].x - room->corner[i].x, z = room->corner[j].z - room->corner[i].z, length = hypot(x, z);
        if (room->no_back && (i == 1 || depth_passed(f, room->corner[i].x, room->corner[i].z, -z / length, x / length) > room->corner[1].z)) continue;
        wall(f, room->corner[i].x, room->corner[i].z, -z / length, x / length);
    }
    wall(f, 0, nearest, 0, -1);
}

/* A number from -1 to 1 that is the same each time a fight is played again. The game's own random numbers must not be used. */
static double chance(uint32_t *seed) {
    *seed += 0x9E3779B9u;
    uint32_t n = *seed;
    n = (n ^ n >> 16) * 0x85EBCA6Bu;
    n = (n ^ n >> 13) * 0xC2B2AE35u;
    return (n ^ n >> 16) / 2147483647.5 - 1;
}

static double speed_sideways(gptr o) { return (I32(o + OBJECT_SPEED_X) + I32(o + OBJECT_MOVE_X)) / 256.0; }

static void flight_begin(struct flight *f, uint32_t index, gptr o) {
    enum { THICK = 6 /* the robot it comes off */ };
    const double DEEP = 0.75, SLOWEST = 1.5;            /* its speed in depth, compared to the one it has already */
    uint32_t seed = U32(g_net_frame) * 200 + index;
    *f = (struct flight){.known = true, .x = I32(o + OBJECT_X) / 256.0 - WIDTH / 2, .y = I32(o + OBJECT_Y) / 256.0};
    f->speed_x = speed_sideways(o);
    f->speed_y = I32(o + OBJECT_SPEED_Y) / 256.0;
    f->game_speed_y = I32(o + OBJECT_SPEED_Y);
    f->z = chance(&seed) * THICK;
    f->speed_z = chance(&seed) * fmax(hypot(f->speed_x, f->speed_y) * DEEP, SLOWEST);
    walls(f);
}

/* Go on by one of the game's frames. The game has moved the object already. */
static void flight_go_on(struct flight *f, gptr o) {
    enum { FALLS_ONTO_GROUND = 2 };
    int32_t speed_y = I32(o + OBJECT_SPEED_Y);
    bool bounces;
    f->x += f->speed_x;
    f->z += f->speed_z;
    walls(f);
    if (U8(o + OBJECT_BOUNCE) & FALLS_ONTO_GROUND) {    /* scrap */
        f->y = I32(o + OBJECT_Y) / 256.0;
        bounces = f->game_speed_y > 0 && speed_y < 0;
        if (bounces) sand_hit(f->x, f->z, f->game_speed_y / 256.0);
        if (!speed_y && !speed_sideways(o) && !U8(o + OBJECT_GRAVITY)) f->speed_x = f->speed_z = 0;     /* it lies there */
    } else {                                            /* sparks: here they bounce, too */
        f->y += f->speed_y;
        f->speed_y += U8(o + OBJECT_GRAVITY) / 100.0;
        bounces = f->y > GROUND && f->speed_y > 0;
        if (bounces) f->y = GROUND, f->speed_y /= -2;
    }
    if (bounces) f->speed_x /= 2, f->speed_z /= 2;      /* as in arena_object_move */
    f->game_speed_y = speed_y;
}

/* Copy both robots' sprites: the pictures can be shown for a moment longer than the robots are there. */
void particles_prepare(void) {
    particles_clear();
    if (!particles_smooth()) return;
    room_prepare();
    light_prepare();
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t kind = 0; kind < KINDS; kind++)
            for (uint32_t i = 0; i < SPRITES; i++)
                copy_sprite(&sprites[side][kind][i], MOVE(U32(g_player1 + 4 * side), kind_move(kind)) + 0x0C + i * 16);
}

/* The sprites of an object, or 0 if it isn't shown this way: dust and debris of the arena are drawn as before. */
static const struct sprite *sprites_of(gptr o) {
    if (!particles_smooth() || !U32(o + OBJECT_SCRIPT)) return 0;
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t kind = 0; kind < KINDS; kind++)
            if (U32(o + OBJECT_SCRIPT) == MOVE(U32(g_player1 + 4 * side), kind_move(kind))) return sprites[side][kind];
    return 0;
}

/* ---- following the game's objects -------------------------------------------------------------------------- */

/* Whether the game leaves an object to be drawn here. */
bool particle_replaces(gptr o) { return !taking_photo && sprites_of(o); }

/* A new object, before its first step. */
void particle_start(uint32_t index, gptr o) {
    if (index >= ARENA_OBJECTS || paused()) return;
    struct flight *f = &flights[index];
    flight_begin(f, index, o);
    next[index] = (struct particle){.new = true, .from_x = f->x, .from_y = f->y, .from_z = f->z};
}

/* The game would draw the object now, after its step in this frame. */
void particle_note(uint32_t index, gptr o, uint32_t mode, uint32_t opacity, bool casts_shadow) {
    if (index >= ARENA_OBJECTS || paused()) return;
    struct flight *f = &flights[index];
    if (f->known) flight_go_on(f, o);
    else flight_begin(f, index, o);
    gptr m = U32(o + OBJECT_SCRIPT);
    uint32_t letter = U16(m + MOVE_FLAGS) & 0x1F;
    if (U8(m + MOVE_FLAGS) & 0x80 || letter >= SPRITES) return;             /* Z: nothing */
    struct particle *p = &next[index];
    if (!p->there) next_count++;
    p->there = true;
    p->sprite = sprites_of(o) + letter;
    p->spark = U32(o + OBJECT_SCRIPT) == MOVE(U32(g_player1), MOVE_SPARKS) || U32(o + OBJECT_SCRIPT) == MOVE(U32(g_player2), MOVE_SPARKS);
    p->x = f->x + I16(TAG_OFFSET_X);
    p->y = f->y + I16(TAG_OFFSET_Y);
    p->z = f->z;
    p->shadow = (float)((int32_t)((uint32_t)U16(o + OBJECT_SHADOW) << 23) >> 23);
    p->opacity = (uint8_t)opacity;
    p->mirrored = mode & 1;
    p->casts_shadow = casts_shadow;
}

/* ---- the frame around them ---------------------------------------------------------------------------------- */

/* The fight's objects are about to be moved, and then everything is drawn. */
void particles_frame_begin(void) {
    if (paused()) return;
    memset(next, 0, sizeof next);
    next_count = 0;
    next_complete = false;
}

/* The drawings come now. */
void particles_drawing_begin(void) {
    memset(drawn_front, 0, sizeof drawn_front);
    glide_frame_begin();
    mirrors_frame_begin();
    pearls_frame_begin();
    shine_frame_begin();
    shots_frame_begin();
}

/* Around drawing something that is in front of them: what it changes covers them, but a robot only those behind it. */
void particles_front_begin(void) { memcpy(before, mem + U32(g_frame_buffer), sizeof before); }
void particles_front_end(bool robot) {
    const uint8_t *frame = mem + U32(g_frame_buffer), by = robot ? BY_ROBOT : BY_OTHERS;
    for (uint32_t i = 0; i < sizeof before; i++)
        if (frame[i] != before[i]) drawn_front[i] |= by;
}

/* The frame is complete, but for a menu that may be drawn over it. */
void particles_frame_end(void) {
    memcpy(drawn, mem + U32(g_frame_buffer), sizeof drawn);
    memcpy(drawn_game, drawn, sizeof drawn_game);
    shots_frame_end(drawn);
    shine_frame_end();
    dents_put(drawn);
    if (!paused()) next_complete = true;
    glide_frame_end();
}

/* Where one is seen at the moment. */
static double seen(double from, double to, double part) { return from + (to - from) * part; }

/* The frame goes to the screen now. They go on from where they are seen, to where the game has them. */
void particles_frame_shown(void) {
    memcpy(shown_before, shown_game, sizeof shown_before);
    memcpy(shown_game, drawn_game, sizeof shown_game);
    memcpy(shown, drawn, sizeof shown);
    memcpy(shown_front, drawn_front, sizeof shown_front);
    mirrors_frame_shown();
    pearls_frame_shown();
    shine_frame_shown();
    shots_frame_shown(shown);
    if (next_complete) {
        double part = glide_progress();
        rain_frame_shown(part);
        for (int i = 0; i < ARENA_OBJECTS; i++) {
            const struct particle *old = &particles[i];
            struct particle *p = &next[i];
            if (!p->there) continue;
            if (!p->new) {
                p->from_x = old->there ? seen(old->from_x, old->x, part) : p->x;
                p->from_y = old->there ? seen(old->from_y, old->y, part) : p->y;
                p->from_z = old->there ? seen(old->from_z, old->z, part) : p->z;
            }
            if (fabs(p->x - p->from_x) > FARTHEST || fabs(p->y - p->from_y) > FARTHEST) p->from_x = p->x, p->from_y = p->y, p->from_z = p->z;
        }
        memcpy(particles, next, sizeof particles);
        count = next_count;
        next_complete = false;
    }
    glide_frame_shown();
}

/* ---- drawing them ---------------------------------------------------------------------------------------------- */

struct picture {
    uint32_t *pixels;                   /* RGBA with the colours multiplied by the opacity, WIDTH * N by HEIGHT * N */
    int32_t left, top_edge;             /* where the frame's corner is in it, in steps of 1/N, as the screen shakes */
    int32_t top, bottom;                /* the rows drawn into */
};
static uint8_t covered[WIDTH * HEIGHT];     /* BY_ROBOT and so on; a menu is anything that isn't part of the fight */

static void blend(uint32_t *to, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    if (a == 255) {
        *to = r | g << 8 | b << 16 | 0xFF000000u;
        return;
    }
    uint32_t t = *to, rest = 255 - a;
    uint32_t out_r = r * a / 255 + (t & 0xFF) * rest / 255, out_g = g * a / 255 + (t >> 8 & 0xFF) * rest / 255;
    uint32_t out_b = b * a / 255 + (t >> 16 & 0xFF) * rest / 255, out_a = a + (t >> 24) * rest / 255;
    *to = out_r | out_g << 8 | out_b << 16 | out_a << 24;
}

/* Whether a step of the frame is seen: in the frame, in the picture and not `under` something. It is then drawn at `at`. */
static bool step_seen(struct picture *pic, int32_t u, int32_t v, uint8_t under, uint32_t *at) {
    if (u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N || covered[v / N * WIDTH + u / N] & under) return false;
    int32_t sx = u + pic->left, sy = v + pic->top_edge;
    if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) return false;
    if (sy < pic->top) pic->top = sy;
    if (sy >= pic->bottom) pic->bottom = sy + 1;
    *at = (uint32_t)(sy * WIDTH * N + sx);
    return true;
}

/* Darken the frame below as the game's shadows do, by its table of darker colours: so a flash that turns all colours into
   one hides them, too. */
static void put_shadow(struct picture *pic, int32_t u, int32_t v, uint32_t a) {
    const gptr darker = 0x8C37B;                         /* REMAP_SHADOW in sprite.c */
    uint32_t at;
    if (!step_seen(pic, u, v, 0xFF, &at)) return;
    uint8_t r, g, b;
    vga_palette_get(U8(darker + shown[v / N * WIDTH + u / N]), &r, &g, &b);
    blend(&pic->pixels[at], r * 255u / 63, g * 255u / 63, b * 255u / 63, a);
}

/* What falls on something: up to 255, and in the shadow the colour around it. */
struct light { uint32_t level; float shadow[3]; };

/* One of the three colours, 0..63, as it is seen, 0..255. Without light it is the darkness of the picture as this is shown now,
   which a flash lights up, too. */
static uint32_t lit(uint8_t color, uint8_t dark, const struct light *light, int k) {
    const float REFLECTS = 1.5f;        /* a part of medium brightness looks a little darker than what is around it */
    float shadow = dark + color * light->shadow[k] * REFLECTS / 63;
    if (shadow > color) shadow = color > dark ? color : dark;
    return (uint32_t)((color * light->level + shadow * (255 - light->level)) / 63);
}

static void put(struct picture *pic, int32_t u, int32_t v, uint8_t color, const struct light *light, uint32_t a, uint8_t under) {
    uint32_t at;
    if (!step_seen(pic, u, v, under, &at)) return;
    uint8_t r, g, b;
    vga_palette_get(color, &r, &g, &b);
    if (light->level < 255) {
        uint8_t dark_r, dark_g, dark_b;
        vga_palette_get(darkness, &dark_r, &dark_g, &dark_b);
        blend(&pic->pixels[at], lit(r, dark_r, light, 0), lit(g, dark_g, light, 1), lit(b, dark_b, light, 2), a);
    } else {
        blend(&pic->pixels[at], r * 255u / 63, g * 255u / 63, b * 255u / 63, a);
    }
    glow_layer[at] = (uint8_t)(glow_of_spark(color) * light->level / 255);
}

/* A menu or a page of help is over the fight: is it over this one, too? Then none of it is shown, as single pixels of a
   menu can look like the frame below. */
static bool under_menu(int32_t left, int32_t top, int32_t width, int32_t height) {
    for (int32_t y = top; y < top + height; y++)
        for (int32_t x = left; x < left + width; x++)
            if (x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && covered[y * WIDTH + x] & BY_MENU) return true;
    return false;
}

static void particle_draw(struct picture *pic, const struct particle *p, double part, bool shadow) {
    enum { SHADOW = 200, SHADOW_UP = 12, FLAT = 4 };
    const struct sprite *s = p->sprite;
    double z = seen(p->from_z, p->z, part), near = perspective(z), size = near * normal_size;
    double row_there = seen(p->from_y, p->y, part);
    double x = WIDTH / 2 + seen(p->from_x, p->x, part) * near, y = room->horizon + (row_there - room->horizon) * near;
    struct light light = {255};                         /* sparks give off their own */
    if (!p->spark) light.level = (uint32_t)lround(255 * light_at(GROUND - row_there, z));
    if (light.level < 255) color_around(x, y, light.shadow);
    double left = x + (p->mirrored ? 1 - s->x - s->width : s->x) * size, top = y + s->y * size;
    double width = s->width * size, height = s->height * size;
    if (!s->width || under_menu((int32_t)floor(left), (int32_t)floor(top), (int32_t)width + 2, (int32_t)height + 2)) return;
    if (shadow) {                                       /* flat on the ground below it: a quarter as high */
        top = room->horizon + (GROUND - room->horizon) * near - (SHADOW_UP - p->shadow - s->y) / FLAT * size;
        height /= FLAT;
    }

    int32_t u0 = (int32_t)lround(left * N), v0 = (int32_t)lround(top * N);
    int32_t across = (int32_t)lround(width * N), down = (int32_t)lround(height * N);
    if (across < 1) across = 1;
    if (down < 1) down = 1;
    uint8_t under = z < 0 ? (uint8_t)~BY_ROBOT : 0xFF;
    for (int32_t v = 0; v < down; v++)
        for (int32_t u = 0; u < across; u++) {
            int32_t row = (2 * v + 1) * s->height / (2 * down), column = (2 * u + 1) * s->width / (2 * across);
            int32_t i = row * SPRITE_MAX + (p->mirrored ? s->width - 1 - column : column);
            if (!s->solid[i]) continue;
            if (shadow) put_shadow(pic, u0 + u, v0 + v, SHADOW * p->opacity / 255u);
            else put(pic, u0 + u, v0 + v, s->color[i], &light, p->opacity, under);
        }
}

/* Draw those `behind` the robots and all shadows, or those in front, the ones far away first. */
static void draw_some(struct picture *pic, bool behind) {
    double part = glide_progress(), depth[ARENA_OBJECTS];
    int order[ARENA_OBJECTS], n = 0;
    for (int i = 0; i < ARENA_OBJECTS; i++) {
        if (!particles[i].there) continue;
        if (behind && particles[i].casts_shadow) particle_draw(pic, &particles[i], part, true);
        double z = seen(particles[i].from_z, particles[i].z, part);
        if ((z >= 0) != behind) continue;
        int at = n++;
        for (; at > 0 && depth[at - 1] < z; at--) depth[at] = depth[at - 1], order[at] = order[at - 1];
        depth[at] = z, order[at] = i;
    }
    for (int i = 0; i < n; i++) particle_draw(pic, &particles[order[i]], part, false);
}

/* Draw those behind the robots, or those in front of them, into a picture that is put together from its parts (glide.c), where
   nothing covers them yet. */
void particles_into(uint32_t *window, int32_t left, int32_t top, bool behind) {
    if (!count) return;
    memset(covered, 0, sizeof covered);
    struct picture pic = {window, left, top, HEIGHT * N, 0};
    draw_some(&pic, behind);
}

/* The same for the rain, once everything else is there. */
void particles_rain_into(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    rain_draw(window, left, top, shown, shown_front, 0, &first, &last);
}

/* Whether the game's frame has a shot next to `i` or there, which the window draws in another place. */
static bool near_shot(int32_t i) {
    int32_t x = i % WIDTH, y = i / WIDTH;
    for (int32_t v = y ? y - 1 : 0; v <= y + 1 && v < HEIGHT; v++)
        for (int32_t u = x ? x - 1 : 0; u <= x + 1 && u < WIDTH; u++)
            if (shown[v * WIDTH + u] != shown_game[v * WIDTH + u]) return true;
    return false;
}

/* The window can be drawn while the game is still copying the frame to the screen. What is left there of the one before isn't a
   menu: draw the new frame over it, or the reflections and spheres of the Ice Pit would have holes there. The same for what is
   below the game's own picture of a shot, and one pixel around it, as the picture may be stretched a little differently. */
static void complete_frame(struct picture *pic, const uint8_t *screen) {
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        bool left_over = screen[i] != shown_game[i] && screen[i] == shown_before[i];
        if (!left_over && (screen[i] != shown_game[i] || !shots_there() || !near_shot(i))) continue;
        covered[i] &= (uint8_t)~BY_MENU;
        uint8_t r, g, b, glow = shots_there() ? shots_glow_below((uint32_t)i, shown[i]) : 0;
        vga_palette_get(shown[i], &r, &g, &b);
        for (int32_t k = 0; k < N * N; k++) {
            uint32_t at;
            if (!step_seen(pic, i % WIDTH * N + k % N, i / WIDTH * N + k / N, 0, &at)) continue;
            blend(&pic->pixels[at], r * 255u / 63, g * 255u / 63, b * 255u / 63, 255);
            glow_layer[at] = glow;
        }
    }
}

/* Draw what the window shows over the game's picture into `pixels`, which is empty: them, or in slow motion all of it. The window shows the screen's memory from `origin` on, which moves when the
   screen shakes. Returns whether there is anything, and which rows. */
bool particles_draw(uint32_t *pixels, uint32_t origin, int32_t *top, int32_t *bottom) {
    if (!particles_smooth()) return false;
    const uint8_t *screen = mem + U32(g_screen + SCREEN_PIXELS2);           /* where the frame is */
    int32_t from = (int32_t)(origin - U32(g_screen + SCREEN_PIXELS2)), dy = (from + (from < 0 ? -WIDTH / 2 : WIDTH / 2)) / WIDTH;
    int32_t dx = from - dy * WIDTH;
    if (gates_draw(pixels, screen) || finale_draw(pixels, screen) || glide_draw(pixels, screen, dx, dy)) {
        *top = 0;
        *bottom = HEIGHT * N;
        return true;
    }
    if (spotlight_draw(pixels, screen, -dx * N, -dy * N, top, bottom)) return true;
    if (news_photo_draw(pixels, screen, -dx * N, -dy * N, top, bottom)) return true;
    if (!count && !rain_falls() && !mirrors_there() && !shots_there() && !shine_there()) return false;
    uint32_t changed = 0;
    for (uint32_t i = 0; i < sizeof covered; i++) {
        bool other = screen[i] != shown_game[i];
        changed += other;
        covered[i] = (uint8_t)(shown_front[i] | (other ? BY_MENU : 0));
    }
    bool dark = true;
    for (int i = 0; i < 256 && dark; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        dark = !(r | g | b);
    }
    bool another_screen = changed > sizeof covered / 2 && !paused();                  /* menus are large, too */
    if (fight_ended && (dark || another_screen || now_ns() - ended_at > 2000000000ull)) particles_clear(), rain_stop(), mirrors_stop(), shine_stop();
    if ((!count && !rain_falls() && !mirrors_there() && !shots_there() && !shine_there()) || another_screen || dark) return false;

    struct picture pic = {pixels, -dx * N, -dy * N, HEIGHT * N, 0};
    if (mirrors_there() || shots_there() || shine_there()) complete_frame(&pic, screen);
    static uint8_t menu[WIDTH * HEIGHT];
    for (uint32_t i = 0; i < sizeof menu; i++) menu[i] = covered[i] & BY_MENU;
    mirrors_draw(pixels, pic.left, pic.top_edge, shown, menu, &pic.top, &pic.bottom);
    pearls_draw(pixels, pic.left, pic.top_edge, shown, menu, &pic.top, &pic.bottom);
    shine_draw(pixels, pic.left, pic.top_edge, menu, &pic.top, &pic.bottom);
    if (rain_falls()) {
        rain_robots_seen(shown);
        rain_draw(pixels, pic.left, pic.top_edge, shown, shown_front, menu, &pic.top, &pic.bottom);
    }
    draw_some(&pic, true);
    shots_draw(pixels, pic.left, pic.top_edge, menu, &pic.top, &pic.bottom);
    draw_some(&pic, false);
    *top = pic.top;
    *bottom = pic.bottom;
    return pic.top < pic.bottom;
}
