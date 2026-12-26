/* Pictures between two poses of a robot. Not part of the original.
 *
 * The robot is made of stiff parts with joints between them. Where these are in its own pictures says which part each pixel belongs
 * to. For a picture in between, somebody says where the joints are there, and each part is taken from one of the robot's pictures and
 * laid along them. Where another part covers it in that picture, it is taken from another one. */
#include <SDL3/SDL.h>

#include "between.h"

enum { WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum { FINE = 4, SHADES = 16, RAMPS = 256 / SHADES };   /* it looks at so many places in each pixel, across and down */

typedef pose_picture picture;

static struct point pixel_middle(int32_t x, int32_t y) { return (struct point){PICTURE_LEFT + x + 0.5, PICTURE_TOP + y + 0.5}; }

/* How far a point is from the joints of a part and what is between them. */
static double from_joints(struct point p, const struct shape *part, const struct point *j) {
    struct point a = j[part->joints[0]], b = j[part->joints[1]], c = j[part->joints[2]];
    if (part->count == 2 && part->joints[2]) return fmin(from_line(p, a, b), from_line(p, middle(a, b), c));
    if (part->count == 2) return from_line(p, a, b);
    double one = cross(minus(b, a), minus(p, a)), two = cross(minus(c, b), minus(p, b)), three = cross(minus(a, c), minus(p, c));
    if ((one >= 0 && two >= 0 && three >= 0) || (one <= 0 && two <= 0 && three <= 0)) return 0;
    return fmin(from_line(p, a, b), fmin(from_line(p, b, c), from_line(p, c, a)));
}

static bool has_color(const struct shape *part, uint8_t color) { return !part->colors || part->colors >> (color / SHADES % 3) & 1; }

/* Find out which part each pixel belongs to. `reach` grows to how far from its joints each part goes. `unseen` has a bit for each part
   that can't be seen in this picture. */
void body_parts_find(struct body *body, const struct shape *shapes, int32_t count, uint64_t unseen, double *reach) {
    memset(body->parts, 0, sizeof body->parts);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            uint8_t color = body->picture[y][x], *part = &body->parts[y][x];
            double nearest = 1e9, far = 0;
            for (int32_t i = 0; i < count && color; i++) {
                if (unseen >> i & 1 || !has_color(&shapes[i], color)) continue;
                double d = from_joints(pixel_middle(x, y), &shapes[i], body->joints);
                if (d - shapes[i].width < nearest) nearest = d - shapes[i].width, far = d, *part = (uint8_t)(i + 1);
            }
            if (*part) reach[*part - 1] = fmax(reach[*part - 1], far);
        }
}

static struct point place_in_pose(struct point p, const struct shape *part, const struct point *j, const struct point *own) {
    const uint8_t *n = part->joints;
    if (part->count == 2) return place_by_line(p, j[n[0]], j[n[1]], own[n[0]], own[n[1]]);
    const struct point here[3] = {j[n[0]], j[n[1]], j[n[2]]}, there[3] = {own[n[0]], own[n[1]], own[n[2]]};
    return place_by_corners(p, here, there);
}

/* What a picture has at a place; 0 = nothing. */
static uint8_t pixel_at(const picture p, struct point at) {
    double x = floor(at.x - PICTURE_LEFT), y = floor(at.y - PICTURE_TOP);
    return x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT ? p[(int32_t)y][(int32_t)x] : 0;
}

/* Close the narrow gaps between parts that have moved apart. */
static void close_gaps(picture p) {
    static _Thread_local picture old;
    memcpy(old, p, sizeof old);
    for (int32_t y = 1; y < HEIGHT - 1; y++)
        for (int32_t x = 1; x < WIDTH - 1; x++) {
            if (old[y][x] || !picture_ends_at(old, x, y, -1, 0, 2) || !picture_ends_at(old, x, y, 1, 0, 2) ||
                !picture_ends_at(old, x, y, 0, -1, 2) || !picture_ends_at(old, x, y, 0, 1, 2)) continue;
            p[y][x] = old[y + 1][x] ? old[y + 1][x] : old[y][x + 1] ? old[y][x + 1] : old[y][x - 1] ? old[y][x - 1] :
                      old[y - 1][x] ? old[y - 1][x] : old[y + 2][x];
        }
}

/* Lay a part along the joints `j`. */
static void piece_put(const struct shape *shapes, const struct piece *piece, const struct body *bodies, const struct point *j, double reach, picture result,
                      struct origin (*origins)[PICTURE_WIDTH]) {
    const struct shape *part = &shapes[piece->shape];
    double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    for (int32_t i = 0; i < 2 + (part->joints[2] != 0); i++) {
        struct point at = j[part->joints[i]];
        x0 = fmin(x0, at.x), x1 = fmax(x1, at.x), y0 = fmin(y0, at.y), y1 = fmax(y1, at.y);
    }
    const int32_t left = (int32_t)fmax(0, floor(x0 - reach - 2) - PICTURE_LEFT), right = (int32_t)fmin(WIDTH, ceil(x1 + reach + 2) - PICTURE_LEFT);
    const int32_t top = (int32_t)fmax(0, floor(y0 - reach - 2) - PICTURE_TOP), bottom = (int32_t)fmin(HEIGHT, ceil(y1 + reach + 2) - PICTURE_TOP);
    for (int32_t y = top; y < bottom; y++)
        for (int32_t x = left; x < right; x++) {
            if (from_joints(pixel_middle(x, y), part, j) > reach + 1) continue;
            int32_t counts[RAMPS] = {0}, sums[RAMPS] = {0}, covered = 0, best = 0;
            struct origin origin = {NOWHERE, 0, 0};
            double nearest = 1e9;       /* the place that is looked at closest to the middle of the pixel says where it is from */
            for (int32_t k = 0; k < FINE * FINE; k++) {
                struct point p = {PICTURE_LEFT + x + (k % FINE + 0.5) / FINE, PICTURE_TOP + y + (k / FINE + 0.5) / FINE};
                const struct body *body = &bodies[piece->from];
                struct point at = place_in_pose(p, part, j, body->joints);
                uint8_t there = pixel_at(body->parts, at);
                if (there && there != piece->shape + 1 && piece->other != NOWHERE) {
                    body = &bodies[piece->other];
                    at = place_in_pose(p, part, j, body->joints);
                    there = pixel_at(body->parts, at);
                }
                if (there != piece->shape + 1) continue;
                uint8_t color = pixel_at(body->picture, at);
                double away = hypot(k % FINE - (FINE - 1) / 2.0, k / FINE - (FINE - 1) / 2.0);
                if (away < nearest) nearest = away, origin = (struct origin){(int8_t)(body - bodies), (uint8_t)floor(at.x - PICTURE_LEFT), (uint8_t)floor(at.y - PICTURE_TOP)};
                covered++;
                counts[color / SHADES]++;
                sums[color / SHADES] += color % SHADES;
            }
            if (covered * 2 < FINE * FINE) continue;
            for (int32_t k = 1; k < RAMPS; k++)
                if (counts[k] > counts[best]) best = k;
            int32_t color = best * SHADES + (sums[best] + counts[best] / 2) / counts[best];
            result[y][x] = (uint8_t)(color ? color : 1);
            if (origins) origins[y][x] = origin;
        }
}

/* `pieces` are from the back to the front, and `reach` is by the number of the part. */
void picture_between(const struct shape *shapes, const struct piece *pieces, int32_t count, const struct body *bodies, const struct point *j,
                     const double *reach, picture result) {
    picture_between_from(shapes, pieces, count, bodies, j, reach, result, 0);
}

/* The same, which also says where each pixel is from, unless `origins` is 0. */
void picture_between_from(const struct shape *shapes, const struct piece *pieces, int32_t count, const struct body *bodies, const struct point *j,
                          const double *reach, picture result, struct origin (*origins)[PICTURE_WIDTH]) {
    memset(result, 0, sizeof(picture));
    for (int32_t i = 0; origins && i < WIDTH * HEIGHT; i++) origins[i / WIDTH][i % WIDTH].body = NOWHERE;
    for (int32_t i = 0; i < count; i++) piece_put(shapes, &pieces[i], bodies, j, reach[pieces[i].shape], result, origins);
    close_gaps(result);
    picture_remove_specks(result);
}

/* Do something for all numbers up to `count`, on all cores. */
static struct { void (*make)(int32_t); int32_t count; SDL_AtomicInt next; } work;
static int work_do(void *unused) {
    (void)unused;
    for (int32_t i; (i = SDL_AddAtomicInt(&work.next, 1)) < work.count;) work.make(i);
    return 0;
}
void make_all(void (*make)(int32_t), int32_t count) {
    enum { MOST_THREADS = 16 };
    SDL_Thread *threads[MOST_THREADS];
    int32_t cores = SDL_GetNumLogicalCPUCores() - 1;
    if (cores > MOST_THREADS) cores = MOST_THREADS;
    work.make = make, work.count = count;
    SDL_SetAtomicInt(&work.next, 0);
    for (int32_t i = 0; i < cores; i++) threads[i] = SDL_CreateThread(work_do, "pictures", NULL);
    work_do(0);
    for (int32_t i = 0; i < cores; i++) SDL_WaitThread(threads[i], NULL);       /* does nothing for one that didn't start */
}
