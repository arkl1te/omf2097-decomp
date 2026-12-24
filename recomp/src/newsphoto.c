/* The photo from the fight that the news shows. Not part of the original.
 *
 * The game shrinks the part of the frame with both robots to 140 x 100 pixels (fight_photo_take in arena.c), and for that it
 * leaves out rows and columns: up to every second one, and which ones changes across the photo. When the robots are close
 * together it repeats some instead. It still does, but the window has N times as many points in each direction, which is enough
 * for every pixel of the frame. So it draws the photo from the frame itself, over the game's one and in the same place.
 *
 * Nothing of the game reads what is here. */
#include "dents.h"
#include "guest.h"
#include "newsphoto.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { ACROSS = PHOTO_WIDTH * N, DOWN = PHOTO_HEIGHT * N };
/* In the frame a colour of a robot, or a grey: GREY + 0..63. The game has half as many greys in the photo, each 2 brighter
   than the one before, from the colour PHOTO_ROBOT_COLORS on. */
enum { GREY = 128, GREYS = 64, GAME_GREYS = 32, COLORS = GREY + GREYS };

static struct {
    bool taken;
    int32_t x, y, scale;                /* the corner in the frame, and its pixels for each one of the photo, 24.8 */
    uint8_t frame[WIDTH * HEIGHT];
    uint8_t game[PHOTO_WIDTH * PHOTO_HEIGHT];   /* the game's photo */
} photo;
static enum { GONE, COMING /* not on the screen yet */, THERE } state;
static bool leaving;

/* The game has just made its photo from the frame, from (x, y) on. */
void news_photo_take(int32_t x, int32_t y, int32_t scale) {
    photo.taken = particles_smooth();
    if (!photo.taken) return;
    photo.x = x, photo.y = y, photo.scale = scale;
    memcpy(photo.frame, mem + U32(g_frame_buffer), sizeof photo.frame);
    dents_put(photo.frame);
    for (uint32_t i = 0; i < sizeof photo.frame; i++) {
        uint8_t color = photo.frame[i];
        if (color >= PHOTO_ROBOT_COLORS) photo.frame[i] = (uint8_t)(GREY + (U8(g_shade_table + color) & (GREYS - 1)));
    }
    memcpy(photo.game, mem + U32(g_scores_buffer), sizeof photo.game);
    state = GONE;
}

/* The photo is in the news from the next frame on. */
void news_photo_show(void) {
    bool same = photo.taken && !memcmp(photo.game, mem + U32(g_scores_buffer), sizeof photo.game);
    state = same ? COMING : GONE;
    leaving = false;
}

/* The news are over, but their picture stays until the next screen has faded it out. */
void news_photo_leave(void) {
    leaving = true;
    if (state == COMING) state = GONE;
}

/* ---- drawing it ------------------------------------------------------------------------------------------------- */

/* The colours as they are now, 0..255, as the screen fades in and out. The greys between two of the game's are halfway. */
static void colors_read(uint8_t colors[COLORS][3]) {
    uint8_t game[PHOTO_ROBOT_COLORS + GAME_GREYS][3];
    memset(colors, 0, COLORS * 3);
    for (int i = 0; i < PHOTO_ROBOT_COLORS + GAME_GREYS; i++) vga_palette_get(i, &game[i][0], &game[i][1], &game[i][2]);
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < PHOTO_ROBOT_COLORS; i++) colors[i][k] = (uint8_t)(game[i][k] * 255 / 63);
        for (int i = 0; i < GREYS; i++) {
            const uint8_t (*grey)[3] = &game[PHOTO_ROBOT_COLORS + i / 2];
            int low = grey[0][k], next = i / 2 + 1 < GAME_GREYS ? grey[1][k] : low + (low - grey[-1][k]);
            int twice = i % 2 ? low + next : 2 * low;
            colors[GREY + i][k] = (uint8_t)(twice < 0 ? 0 : twice > 126 ? 255 : twice * 255 / 126);
        }
    }
}

/* What a row or column of points covers in the frame: the pixel `a`, and so much of 256 of the one after it. */
struct cover { int32_t a; uint32_t next; };

static void covers_find(struct cover *covers, int32_t count, int32_t from) {
    enum { ONE = 256 * N };             /* a pixel of the frame. A point covers less: `scale` of these at most, about ONE / 2 */
    for (int32_t i = 0; i < count; i++) {
        int32_t begins = photo.scale * i, rest = begins % ONE + photo.scale - ONE;      /* what reaches into the next one */
        covers[i] = (struct cover){from + begins / ONE, rest > 0 ? (uint32_t)(rest * 256 / photo.scale) : 0};
    }
}

/* The colour of the frame at (x, y); black outside, as in the game's photo. */
static const uint8_t *color_at(uint8_t colors[COLORS][3], int32_t x, int32_t y) {
    static const uint8_t black[3];
    return x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT ? colors[photo.frame[y * WIDTH + x]] : black;
}

/* The photo with the window's points. It is only worked out again when the photo or a colour has changed. */
static const uint32_t *photo_points(void) {
    static uint32_t points[ACROSS * DOWN];
    static uint8_t colors[COLORS][3], colors_before[COLORS][3];
    static uint8_t frame_before[sizeof photo.frame];
    static int32_t place_before[3];
    const int32_t place[3] = {photo.x, photo.y, photo.scale};
    static bool any;
    colors_read(colors);
    if (any && !memcmp(colors, colors_before, sizeof colors) && !memcmp(place, place_before, sizeof place)
        && !memcmp(photo.frame, frame_before, sizeof frame_before)) return points;
    any = true;
    memcpy(colors_before, colors, sizeof colors);
    memcpy(place_before, place, sizeof place);
    memcpy(frame_before, photo.frame, sizeof frame_before);

    struct cover columns[ACROSS], rows[DOWN];
    covers_find(columns, ACROSS, photo.x);
    covers_find(rows, DOWN, photo.y);
    for (int32_t v = 0; v < DOWN; v++)
        for (int32_t u = 0; u < ACROSS; u++) {
            const struct cover *c = &columns[u], *r = &rows[v];
            const uint8_t *p = color_at(colors, c->a, r->a), *right = c->next ? color_at(colors, c->a + 1, r->a) : p;
            const uint8_t *below = r->next ? color_at(colors, c->a, r->a + 1) : p;
            const uint8_t *beyond = !r->next ? right : c->next ? color_at(colors, c->a + 1, r->a + 1) : below;
            uint32_t color = 0xFF000000u;
            for (int k = 0; k < 3; k++) {
                uint32_t upper = p[k] * (256 - c->next) + right[k] * c->next, lower = below[k] * (256 - c->next) + beyond[k] * c->next;
                color |= (upper * (256 - r->next) + lower * r->next + 0x8000) >> 16 << 8 * k;
            }
            points[v * ACROSS + u] = color;
        }
    return points;
}

/* Draw the photo into `window`, where the corner of the game's picture is at (left, top). `screen` is what the game shows:
   what covers its photo stays in front. Returns whether there is anything, and in which rows. */
bool news_photo_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last) {
    enum { ALL = PHOTO_WIDTH * PHOTO_HEIGHT, MOST_COVERED = 4 /* of the pixels around one */ };
    if (state == GONE) return false;
    static uint8_t covered[PHOTO_HEIGHT][PHOTO_WIDTH];
    int32_t others = 0;
    for (int32_t y = 0; y < PHOTO_HEIGHT; y++)
        for (int32_t x = 0; x < PHOTO_WIDTH; x++) {
            covered[y][x] = screen[(PHOTO_Y + y) * WIDTH + PHOTO_X + x] != photo.game[y * PHOTO_WIDTH + x];
            others += covered[y][x];
        }
    if (state == COMING && others) return false;        /* still the picture before, or a part of it */
    state = THERE;
    if (others > ALL / 2) {                             /* another screen */
        if (leaving) state = GONE;
        return false;
    }

    left += PHOTO_X * N, top += PHOTO_Y * N;
    if (left < 0 || top < 0 || left + ACROSS > WIDTH * N || top + DOWN > HEIGHT * N) return false;
    const uint32_t *points = photo_points();
    for (int32_t y = 0; y < PHOTO_HEIGHT; y++)
        for (int32_t x = 0; x < PHOTO_WIDTH; x++) {
            if (covered[y][x]) continue;
            int32_t around = 0;                         /* a menu can have the same colour by chance */
            for (int32_t v = y - 1; others && v <= y + 1; v++)
                for (int32_t u = x - 1; u <= x + 1; u++)
                    if (u >= 0 && v >= 0 && u < PHOTO_WIDTH && v < PHOTO_HEIGHT) around += covered[v][u];
            if (around > MOST_COVERED) continue;
            for (int32_t k = 0; k < N; k++)
                memcpy(window + (top + y * N + k) * WIDTH * N + left + x * N, points + (y * N + k) * ACROSS + x * N, N * sizeof *points);
        }
    *first = top;
    *last = top + DOWN;
    return true;
}
