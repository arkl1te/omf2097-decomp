/* Sparks and scrap between the game's frames. Not part of the original.
 *
 * The game moves them with each of its frames, about 48 times per second, by whole pixels; in slow motion that is ten times.
 * Here they aren't drawn into the frame but over it, whenever the picture goes to the window (host_present), on their way
 * from where the game had them in the last frame to where it has them in this one, at fractions of a pixel. So they are as
 * fast as the fight, and fly as far as the game says. The fight itself doesn't know: nothing in it may read what is here. */
#include <math.h>
#include <stdlib.h>

#include "gates.h"
#include "har.h"
#include "particles.h"
#include "runtime.h"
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

/* One of the game's objects, by its place in the list, as the last frame shows it; and as the next one will, which is being
   drawn. */
struct particle {
    bool there, new;
    const struct sprite *sprite;
    double x, y, from_x, from_y;        /* pixels; for a new one that is where it was made */
    float shadow;                       /* how far below it its shadow is worked out from */
    uint8_t opacity;
    bool mirrored, casts_shadow;
};
static struct particle particles[ARENA_OBJECTS], next[ARENA_OBJECTS];
static int count, next_count;
static bool next_complete;

/* The last frame of the fight without them, and which of its pixels are in front of them. The first ones are being drawn,
   the others are on the screen. */
static uint8_t drawn[WIDTH * HEIGHT], drawn_front[WIDTH * HEIGHT], before[WIDTH * HEIGHT];
static uint8_t shown[WIDTH * HEIGHT], shown_front[WIDTH * HEIGHT];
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
    count = next_count = 0;
    next_complete = fight_ended = false;
    glide_clear();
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

/* Copy both robots' sprites: the pictures can be shown for a moment longer than the robots are there. */
void particles_prepare(void) {
    particles_clear();
    if (!particles_smooth()) return;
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
    next[index] = (struct particle){.new = true, .from_x = I32(o + OBJECT_X) / 256.0, .from_y = I32(o + OBJECT_Y) / 256.0};
}

/* The game would draw the object now, after its step in this frame. */
void particle_note(uint32_t index, gptr o, uint32_t mode, uint32_t opacity, bool casts_shadow) {
    if (index >= ARENA_OBJECTS || paused()) return;
    gptr m = U32(o + OBJECT_SCRIPT);
    uint32_t letter = U16(m + MOVE_FLAGS) & 0x1F;
    if (U8(m + MOVE_FLAGS) & 0x80 || letter >= SPRITES) return;             /* Z: nothing */
    struct particle *p = &next[index];
    if (!p->there) next_count++;
    p->there = true;
    p->sprite = sprites_of(o) + letter;
    p->x = I32(o + OBJECT_X) / 256.0 + I16(TAG_OFFSET_X);
    p->y = I32(o + OBJECT_Y) / 256.0 + I16(TAG_OFFSET_Y);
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
}

/* Around drawing something that is in front of them: what it changes covers them. */
void particles_front_begin(void) { memcpy(before, mem + U32(g_frame_buffer), sizeof before); }
void particles_front_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    for (uint32_t i = 0; i < sizeof before; i++) drawn_front[i] |= frame[i] != before[i];
}

/* The frame is complete, but for a menu that may be drawn over it. */
void particles_frame_end(void) {
    memcpy(drawn, mem + U32(g_frame_buffer), sizeof drawn);
    if (!paused()) next_complete = true;
    glide_frame_end();
}

/* Where one is seen at the moment. */
static double seen(double from, double to, double part) { return from + (to - from) * part; }

/* The frame goes to the screen now. They go on from where they are seen, to where the game has them. */
void particles_frame_shown(void) {
    memcpy(shown, drawn, sizeof shown);
    memcpy(shown_front, drawn_front, sizeof shown_front);
    if (next_complete) {
        double part = glide_progress();
        for (int i = 0; i < ARENA_OBJECTS; i++) {
            const struct particle *old = &particles[i];
            struct particle *p = &next[i];
            if (!p->there) continue;
            if (!p->new) {
                p->from_x = old->there ? seen(old->from_x, old->x, part) : p->x;
                p->from_y = old->there ? seen(old->from_y, old->y, part) : p->y;
            }
            if (fabs(p->x - p->from_x) > FARTHEST || fabs(p->y - p->from_y) > FARTHEST) p->from_x = p->x, p->from_y = p->y;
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
static uint8_t covered[WIDTH * HEIGHT];     /* 1: by the robots, 2: by something that isn't part of the fight */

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

/* Darken the frame below as the game's shadows do, by its table of darker colours: so a flash that turns all colours into
   one hides them, too. A pixel of the game's size wide, and one step high. */
static void put_shadow(struct picture *pic, int32_t x, int32_t y, uint32_t a) {
    const gptr darker = 0x8C37B;                         /* REMAP_SHADOW in sprite.c */
    for (int32_t u = x; u < x + N; u++) {
        if (u < 0 || y < 0 || u >= WIDTH * N || y >= HEIGHT * N || covered[y / N * WIDTH + u / N]) continue;
        int32_t sx = u + pic->left, sy = y + pic->top_edge;
        if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) continue;
        uint8_t r, g, b;
        vga_palette_get(U8(darker + shown[y / N * WIDTH + u / N]), &r, &g, &b);
        blend(&pic->pixels[sy * WIDTH * N + sx], r * 255u / 63, g * 255u / 63, b * 255u / 63, a);
        if (sy < pic->top) pic->top = sy;
        if (sy >= pic->bottom) pic->bottom = sy + 1;
    }
}

/* Fill a pixel of the game's size, whose corner is at (x, y) in steps of 1/N. */
static void put(struct picture *pic, int32_t x, int32_t y, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    for (int32_t v = y; v < y + N; v++)
        for (int32_t u = x; u < x + N; u++) {
            if (u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N || covered[v / N * WIDTH + u / N]) continue;
            int32_t sx = u + pic->left, sy = v + pic->top_edge;
            if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) continue;
            blend(&pic->pixels[sy * WIDTH * N + sx], r, g, b, a);
            if (sy < pic->top) pic->top = sy;
            if (sy >= pic->bottom) pic->bottom = sy + 1;
        }
}

/* A menu or a page of help is over the fight: is it over this one, too? Then none of it is shown, as single pixels of a
   menu can look like the frame below. */
static bool under_menu(int32_t left, int32_t top, int32_t width, int32_t height) {
    for (int32_t y = top; y < top + height; y++)
        for (int32_t x = left; x < left + width; x++)
            if (x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && covered[y * WIDTH + x] & 2) return true;
    return false;
}

static void particle_draw(struct picture *pic, const struct particle *p, double part, bool shadow) {
    enum { SHADOW = 200, SHADOW_UP = 12 };
    const struct sprite *s = p->sprite;
    double x = seen(p->from_x, p->x, part), y = seen(p->from_y, p->y, part);
    double left = p->mirrored ? x + 1 - s->x - s->width : x + s->x, top = y + s->y;
    if (!s->width || under_menu((int32_t)floor(left), (int32_t)floor(top), s->width + 1, s->height + 1)) return;

    int32_t x0 = (int32_t)lround(left * N), y0 = (int32_t)lround(top * N);
    for (int32_t row = 0; row < s->height; row++)
        for (int32_t column = 0; column < s->width; column++) {
            int32_t i = row * SPRITE_MAX + (p->mirrored ? s->width - 1 - column : column);
            if (!s->solid[i]) continue;
            if (shadow) {                               /* flat on the ground: a quarter as high, wherever the scrap is */
                double v = GROUND - (SHADOW_UP - p->shadow - s->y - row) / 4.0;
                put_shadow(pic, x0 + column * N, (int32_t)lround(v * N), SHADOW * p->opacity / 255u);
            } else {
                uint8_t r, g, b;
                vga_palette_get(s->color[i], &r, &g, &b);
                put(pic, x0 + column * N, y0 + row * N, r * 255u / 63, g * 255u / 63, b * 255u / 63, p->opacity);
            }
        }
}

static void draw_all(struct picture *pic) {
    double part = glide_progress();
    for (int i = 0; i < ARENA_OBJECTS; i++)
        if (particles[i].there && particles[i].casts_shadow) particle_draw(pic, &particles[i], part, true);
    for (int i = 0; i < ARENA_OBJECTS; i++)
        if (particles[i].there) particle_draw(pic, &particles[i], part, false);
}

/* Draw them into a picture that is put together from its parts (glide.c), where nothing covers them yet. */
void particles_into(uint32_t *window, int32_t left, int32_t top) {
    if (!count) return;
    memset(covered, 0, sizeof covered);
    struct picture pic = {window, left, top, HEIGHT * N, 0};
    draw_all(&pic);
}

/* Draw what the window shows over the game's picture into `pixels`, which is empty: them, or in slow motion all of it. The window shows the screen's memory from `origin` on, which moves when the
   screen shakes. Returns whether there is anything, and which rows. */
bool particles_draw(uint32_t *pixels, uint32_t origin, int32_t *top, int32_t *bottom) {
    if (!particles_smooth()) return false;
    const uint8_t *screen = mem + U32(g_screen + SCREEN_PIXELS2);           /* where the frame is */
    int32_t from = (int32_t)(origin - U32(g_screen + SCREEN_PIXELS2)), dy = (from + (from < 0 ? -WIDTH / 2 : WIDTH / 2)) / WIDTH;
    int32_t dx = from - dy * WIDTH;
    if (gates_draw(pixels, screen) || glide_draw(pixels, screen, dx, dy)) {
        *top = 0;
        *bottom = HEIGHT * N;
        return true;
    }
    if (!count) return false;
    uint32_t changed = 0;
    for (uint32_t i = 0; i < sizeof covered; i++) {
        bool other = screen[i] != shown[i];
        changed += other;
        covered[i] = (uint8_t)(shown_front[i] | other << 1);
    }
    bool dark = true;
    for (int i = 0; i < 256 && dark; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        dark = !(r | g | b);
    }
    bool another_screen = changed > sizeof covered / 2 && !paused();                  /* menus are large, too */
    if (fight_ended && (dark || another_screen || now_ns() - ended_at > 2000000000ull)) particles_clear();
    if (!count || another_screen || dark) return false;

    struct picture pic = {pixels, -dx * N, -dy * N, HEIGHT * N, 0};
    draw_all(&pic);
    *top = pic.top;
    *bottom = pic.bottom;
    return pic.top < pic.bottom;
}
