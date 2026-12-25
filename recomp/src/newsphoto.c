/* The two pictures of the fight that the news show. Not part of the original.
 *
 * The first one is a part of the last frame, and the second a photo taken when a round is decided. The game makes both from its own frame,
 * which has nothing of what only the window draws, such as sparks, shots, fire, rain and reflections. And it shrinks the photo to 140 x 100
 * pixels by leaving out rows and columns (fight_photo_take in arena.c). It still does both, but the window puts pictures of its own over
 * them, in the same places: what it has shown itself at that moment, with the halos, and with as many points as the window has.
 *
 * As in the original only the robots keep their colours, and everything else is grey. How much of a point is a robot isn't known there, as
 * effects are mixed into it. So the picture is drawn two more times (picture_take), with all robots in white and in black: where these two
 * differ there is a robot, by as much as they do.
 *
 * Nothing of the game reads what is here. */
#include <math.h>

#include "dents.h"
#include "glow.h"
#include "guest.h"
#include "newsphoto.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { ALL_ACROSS = WIDTH * N, ALL_DOWN = HEIGHT * N, ALL = ALL_ACROSS * ALL_DOWN };
enum { ACROSS = PHOTO_WIDTH * N, DOWN = PHOTO_HEIGHT * N };

struct picture {
    bool taken;
    uint32_t all[ALL];                  /* the whole frame, RGBA */
    uint32_t points[ACROSS * DOWN];     /* the part that is shown */
    uint8_t game[PHOTO_WIDTH * PHOTO_HEIGHT];   /* what the game has there */
};
static struct picture photo, last_frame;
static struct { bool wanted; int32_t x, y, scale; uint8_t frame[WIDTH * HEIGHT]; } request;     /* the photo that the next frame makes, see news_photo_develop */

/* What is on the screen: a picture at a place of it, maybe with the rest of the frame around it; and what comes next. */
static const struct picture *there, *coming;
static int32_t place_x, place_y;
static bool with_all, leaving;
static uint8_t rough[WIDTH * HEIGHT];   /* the game's frame, all of it in 16 greys: see turn_grey in newsroom.c */

/* ---- taking a picture ---------------------------------------------------------------------------------------------- */

bool news_photo_finds_robots;           /* the picture is drawn to find out where they are: Fire and Ice are robots, too */

static void robots_paint(uint8_t shade) {
    for (int i = 0; i < PHOTO_ROBOT_COLORS; i++) vga_palette_set(i, shade, shade, shade);
}

static uint32_t mean(uint32_t color) { return ((color & 0xFF) + (color >> 8 & 0xFF) + (color >> 16 & 0xFF)) / 3; }

/* Everything but the robots, which `white` and `black` show, becomes grey. */
static void rest_grey(uint32_t *picture, const uint32_t *white, const uint32_t *black) {
    for (int32_t i = 0; i < ALL; i++) {
        int32_t grey = (int32_t)mean(picture[i]), robot = (int32_t)mean(white[i]) - (int32_t)mean(black[i]);
        uint32_t color = 0xFF000000u;
        robot = robot < 0 ? 0 : robot;
        for (int shift = 0; shift < 24; shift += 8) color |= (uint32_t)(grey + ((int32_t)(picture[i] >> shift & 0xFF) - grey) * robot / 255) << shift;
        picture[i] = color;
    }
}

/* Take what the window shows of the frame that is on the screen, without the texts that `bare` doesn't have, if there is that. */
static bool picture_take(uint32_t *picture, const uint8_t *bare) {
    static uint32_t white[ALL], black[ALL];
    uint8_t colors[256][3];
    loading_begin();                                    /* it takes no time in the fight */
    uint64_t now = now_ns(), ends = glide_frame_ends();
    clock_hold(now > ends ? now : ends);
    for (int i = 0; i < 256; i++) vga_palette_get(i, &colors[i][0], &colors[i][1], &colors[i][2]);
    if (glow_flashes())                                 /* the game's own has no flash either */
        for (uint32_t i = 0; i < 256; i++) vga_palette_set((int)i, U8(g_robot_palette + 3 * i), U8(g_robot_palette + 3 * i + 1), U8(g_robot_palette + 3 * i + 2));

    bool done = glide_picture(picture, bare);
    if (done) {
        host_halos(picture);
        news_photo_finds_robots = true;
        robots_paint(63);
        glide_picture(white, bare);
        robots_paint(0);
        glide_picture(black, bare);
        news_photo_finds_robots = false;
        rest_grey(picture, white, black);
    }
    memset(glow_layer, 0, sizeof glow_layer);           /* the window draws its own anew */
    for (int i = 0; i < 256; i++) vga_palette_set(i, colors[i][0], colors[i][1], colors[i][2]);
    clock_hold(0);
    loading_end();
    return done;
}

/* The same from the game's frame, without what the window adds. */
static void picture_from_frame(uint32_t *picture, const uint8_t *frame) {
    uint32_t colors[256];
    for (uint32_t i = 0; i < 256; i++) {
        gptr rgb = g_robot_palette + 3 * i;
        uint32_t r = U8(rgb) * 255u / 63, g = U8(rgb + 1) * 255u / 63, b = U8(rgb + 2) * 255u / 63;
        if (i >= PHOTO_ROBOT_COLORS) r = g = b = (r + g + b) / 3;
        colors[i] = r | g << 8 | b << 16 | 0xFF000000u;
    }
    for (int32_t i = 0; i < ALL; i++) picture[i] = colors[frame[i / ALL_ACROSS / N * WIDTH + i % ALL_ACROSS / N]];
}

/* ---- the part that is shown ------------------------------------------------------------------------------------------ */

/* What a row or column of the part covers in the whole picture: these points of it, each by so much. */
struct cover { int32_t from, count; float parts[4]; };

static void covers_find(struct cover *covers, int32_t count, int32_t from, int32_t scale) {
    float size = (float)(scale > 0 ? scale : 1) / 256;              /* 0 .. 320 / 140 */
    for (int32_t i = 0; i < count; i++) {
        float begins = (float)(from * N) + (float)i * size, ends = begins + size;
        struct cover *c = &covers[i];
        *c = (struct cover){.from = (int32_t)floorf(begins)};
        for (; c->count < 4 && (float)(c->from + c->count) < ends; c->count++) {
            float at = (float)(c->from + c->count);
            c->parts[c->count] = (fminf(ends, at + 1) - fmaxf(begins, at)) / size;
        }
    }
}

/* Take the part from (x, y) of the frame on, with `scale` / 256 of its pixels for each one of the photo. Outside of the frame it is black. */
static void part_take(struct picture *p, int32_t x, int32_t y, int32_t scale) {
    static struct cover columns[ACROSS], rows[DOWN];
    covers_find(columns, ACROSS, x, scale);
    covers_find(rows, DOWN, y, scale);
    for (int32_t v = 0; v < DOWN; v++)
        for (int32_t u = 0; u < ACROSS; u++) {
            const struct cover *c = &columns[u], *r = &rows[v];
            float sum[3] = {0, 0, 0};
            for (int32_t j = 0; j < r->count; j++)
                for (int32_t i = 0; i < c->count; i++) {
                    int32_t sx = c->from + i, sy = r->from + j;
                    if (sx < 0 || sy < 0 || sx >= ALL_ACROSS || sy >= ALL_DOWN) continue;
                    uint32_t color = p->all[sy * ALL_ACROSS + sx];
                    float part = r->parts[j] * c->parts[i];
                    for (int k = 0; k < 3; k++) sum[k] += (float)(color >> 8 * k & 0xFF) * part;
                }
            p->points[v * ACROSS + u] = (uint32_t)(sum[0] + 0.5f) | (uint32_t)(sum[1] + 0.5f) << 8 | (uint32_t)(sum[2] + 0.5f) << 16 | 0xFF000000u;
        }
}

/* ---- in the fight ---------------------------------------------------------------------------------------------------- */

/* The game has just made its photo, from (x, y) of its frame on. The window still shows the frame before that, which is the same but for
   texts such as the number of hits: it is taken from there, once everything in it has got to its place, when the next frame comes. */
void news_photo_take(int32_t x, int32_t y, int32_t scale) {
    if (!(photo.taken = request.wanted = particles_smooth())) return;
    request.x = x, request.y = y, request.scale = scale;
    memcpy(request.frame, mem + U32(g_frame_buffer), sizeof request.frame);
    memcpy(photo.game, mem + U32(g_scores_buffer), sizeof photo.game);
}

/* The next frame is about to go to the screen. */
void news_photo_develop(void) {
    if (!request.wanted) return;
    request.wanted = false;
    if (!picture_take(photo.all, request.frame)) {
        static uint8_t frame[WIDTH * HEIGHT];
        memcpy(frame, request.frame, sizeof frame);
        dents_put(frame);
        picture_from_frame(photo.all, frame);
    }
    part_take(&photo, request.x, request.y, request.scale);
}

/* The fight is over, and its last frame still on the screen. */
void news_photo_fight_ends(bool news) {
    news_photo_develop();
    last_frame.taken = news && particles_smooth() && picture_take(last_frame.all, 0);
}

/* ---- in the news ----------------------------------------------------------------------------------------------------- */

/* The game's frame buffer has the last frame in grey, but for the robots in the part from (left, top) on, and goes to the screen now: at
   first all of it with 16 greys, and then that part with more. */
void news_photo_all_grey(int32_t left, int32_t top) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!last_frame.taken) {
        there = coming = 0;
        return;
    }
    if (!there || leaving) {
        memcpy(rough, frame, sizeof rough);
        part_take(&last_frame, left, top, 256);
        with_all = true, leaving = false;
        place_x = left, place_y = top;
        there = &last_frame, coming = 0;
    }
    for (int32_t y = 0; y < PHOTO_HEIGHT; y++) memcpy(last_frame.game + y * PHOTO_WIDTH, frame + (y + top) * WIDTH + left, PHOTO_WIDTH);
}

/* That part of it is now at (x, y) of the screen, and the rest of the frame is gone. */
void news_photo_moved(int32_t x, int32_t y) {
    with_all = false;
    place_x = x, place_y = y;
}

/* The photo comes in its place with the next frame. */
void news_photo_show(void) {
    bool same = photo.taken && !request.wanted && !memcmp(photo.game, mem + U32(g_scores_buffer), sizeof photo.game);
    coming = same ? &photo : 0;
    leaving = false;
}

/* The news are over, but their picture stays until the next screen has faded it out. */
void news_photo_leave(void) {
    leaving = true;
    coming = 0;
}

/* ---- the window --------------------------------------------------------------------------------------------------------- */

enum { GREYS_FINE = 96, GREYS_ROUGH = 0xD0 };           /* where the news have 32 and 16 greys in the palette, see newsroom.c */

/* How bright the picture is as the screen fades, 0..256: by the greys that the game has for it, each 2 brighter than the one before. */
static uint32_t brightness(void) {
    enum { COUNT = 32, FULL = COUNT * (COUNT - 1) };
    uint32_t sum = 0;
    for (int i = 0; i < COUNT; i++) {
        uint8_t r, g, b;
        vga_palette_get(GREYS_FINE + i, &r, &g, &b);
        sum += g;
    }
    return sum >= FULL ? 256 : sum * 256 / FULL;
}

/* How many of the picture's pixels the screen doesn't have at (x, y): something covers them, or it isn't there yet. */
static uint8_t covered[PHOTO_HEIGHT][PHOTO_WIDTH];
static int32_t covered_find(const struct picture *p, const uint8_t *screen, int32_t x, int32_t y) {
    int32_t others = 0;
    for (int32_t v = 0; v < PHOTO_HEIGHT; v++)
        for (int32_t u = 0; u < PHOTO_WIDTH; u++) {
            int32_t i = (y + v) * WIDTH + x + u;
            bool outside = x + u < 0 || x + u >= WIDTH || y + v < 0 || y + v >= HEIGHT;
            covered[v][u] = outside || (screen[i] != p->game[v * PHOTO_WIDTH + u] && !(with_all && screen[i] == rough[i]));
            others += covered[v][u];
        }
    return others;
}

/* A pixel of the game, from a picture that is `pitch` points wide. */
static void pixel_put(uint32_t *window, int32_t x, int32_t y, const uint32_t *from, int32_t pitch, const uint32_t *shades, uint32_t bright) {
    for (int32_t k = 0; k < N * N; k++) {
        int32_t u = x + k % N, v = y + k / N;
        if (u < 0 || v < 0 || u >= ALL_ACROSS || v >= ALL_DOWN) continue;
        uint32_t c = from[k / N * pitch + k % N];
        if (shades) c = shades[mean(c)];
        else if (bright < 256) c = (c & 0xFF00FF) * bright >> 8 & 0xFF00FF | (c >> 8 & 0xFF) * bright & 0xFF00 | 0xFF000000u;
        window[v * ALL_ACROSS + u] = c;
    }
}

/* The rest of the last frame, in the greys that the game has for it and fades out, but with those in between, too. */
static void rest_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top) {
    enum { COUNT = 16 };
    uint32_t shades[256];
    for (int i = 0; i < 256; i++) {
        float at = (float)i / 255 * 63 / 4 - 0.375f;    /* a grey of the game stands for four */
        int below = at <= 0 ? 0 : (int)at >= COUNT - 1 ? COUNT - 2 : (int)at;
        uint8_t a[3], b[3];
        vga_palette_get(GREYS_ROUGH + below, &a[0], &a[1], &a[2]);
        vga_palette_get(GREYS_ROUGH + below + 1, &b[0], &b[1], &b[2]);
        float part = at - (float)below;
        shades[i] = 0xFF000000u;
        for (int k = 0; k < 3; k++) {
            float c = ((float)a[k] + (float)(b[k] - a[k]) * part) * 255 / 63;
            shades[i] |= (uint32_t)(c < 0 ? 0 : c > 255 ? 255 : c) << 8 * k;
        }
    }
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        int32_t x = i % WIDTH, y = i / WIDTH;
        if (screen[i] != rough[i] || (x >= place_x && x < place_x + PHOTO_WIDTH && y >= place_y && y < place_y + PHOTO_HEIGHT)) continue;
        pixel_put(window, left + x * N, top + y * N, last_frame.all + y * N * ALL_ACROSS + x * N, ALL_ACROSS, shades, 256);
    }
}

/* Draw the picture into `window`, where the corner of the game's picture is at (left, top). `screen` is what the game shows:
   what covers its own one stays in front. Returns whether there is anything, and in which rows. */
bool news_photo_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last) {
    enum { MOST_COVERED = 4 /* of the pixels around one */ };
    if (coming && !covered_find(coming, screen, PHOTO_X, PHOTO_Y)) {                    /* until all of it is there the one before stays */
        there = coming, coming = 0;
        news_photo_moved(PHOTO_X, PHOTO_Y);
    }
    if (!there) return false;
    int32_t others = covered_find(there, screen, place_x, place_y);
    if (others > PHOTO_WIDTH * PHOTO_HEIGHT / 2) {      /* another screen */
        if (leaving) there = 0;
        return false;
    }

    uint32_t bright = with_all ? 256 : brightness();
    if (with_all) rest_draw(window, screen, left, top);
    for (int32_t y = 0; y < PHOTO_HEIGHT; y++)
        for (int32_t x = 0; x < PHOTO_WIDTH; x++) {
            if (covered[y][x]) continue;
            int32_t around = 0;                         /* a menu can have the same colour by chance */
            for (int32_t v = y - 1; others && v <= y + 1; v++)
                for (int32_t u = x - 1; u <= x + 1; u++)
                    if (u >= 0 && v >= 0 && u < PHOTO_WIDTH && v < PHOTO_HEIGHT) around += covered[v][u];
            if (around > MOST_COVERED) continue;
            pixel_put(window, left + (place_x + x) * N, top + (place_y + y) * N, there->points + y * N * ACROSS + x * N, ACROSS, 0, bright);
        }
    *first = with_all ? 0 : top + place_y * N;
    *last = with_all ? ALL_DOWN : *first + DOWN;
    if (*first < 0) *first = 0;
    if (*last > ALL_DOWN) *last = ALL_DOWN;
    return *first < *last;
}
