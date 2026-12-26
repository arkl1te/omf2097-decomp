/* Pictures between two poses of a robot whose limbs are known. Not part of the original.
 *
 * A limb that swings far can't be followed from one sprite to the next by looking at the sprites alone: an arm that is stretched out and one that is raised have
 * nothing in common there. So this knows the robot as boxes that hang on each other, and how each of them is turned in every pose. The boxes are never drawn.
 * They only say where things go: each pixel of a sprite sits on the box that is seen there (sit). When the limbs are on the way from one pose to the next, it
 * goes along with its box, turns with it, and is hidden behind what is nearer to the viewer (side_look). So every limb is there once in each picture.
 *
 * This is done with both sprites, which then show the same limbs in the same places. The outline goes over from that of one to that of the other evenly, the
 * colours and shades faster in the middle of the way (moving_picture). What only one of them shows is taken if the other one can't know of it; otherwise the
 * outline decides. What is hidden in both gets the colours beside it. The sprites have a rim: a pixel that the robot covers only in part is at least as bright
 * as shade 9, or 7 in some moves. The new pictures get one, too. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "limbs.h"

enum { WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT, SHADES = 16, MOST_RAMPS = 256 / SHADES, MOST_SPOTS = WIDTH * HEIGHT / 2, NOBODY = -1 };
enum { MOST_BOXES = 40, FACES = 32 /* the number of a face is that of its box x FACES + its number there */ };
static const float BEHIND = 3;          /* pixels: what is so far behind a box is hidden by it */
enum { FINE = 3, POINTS = 4 };          /* a sprite's pixel is POINTS x POINTS points, which fall on a grid with FINE x FINE places in each pixel */
enum { WIDE = WIDTH * FINE, HIGH = HEIGHT * FINE };

/* The screen of the game has 320 x 200 pixels on 4:3, so they are taller than wide. */
static const float PIXEL_SHAPE = 5 / 6.0f;

typedef float field[HEIGHT][WIDTH];
struct frame { int32_t left, top, right, bottom; };

static float square(float x) { return x * x; }
/* These are much faster than fminf and fmaxf, which are functions. */
static float least(float a, float b) { return a < b ? a : b; }
static float most_of(float a, float b) { return a > b ? a : b; }
static bool is_inside(int32_t x, int32_t y) { return x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT; }

/* ---- where the limbs are ------------------------------------------------------------------------------------ */

struct quaternion { float w, x, y, z; };
typedef float matrix[3][3];

static struct quaternion turn_of(const int16_t *axis) {
    const float x = (float)axis[0] / 1000, y = (float)axis[1] / 1000, z = (float)axis[2] / 1000, angle = sqrtf(x * x + y * y + z * z);
    const float s = angle > 1e-6f ? sinf(angle / 2) / angle : 0.5f;
    return (struct quaternion){cosf(angle / 2), x * s, y * s, z * s};
}
/* On the way from one turn to another, the short way around. */
static struct quaternion turn_between(struct quaternion a, struct quaternion b, float t) {
    float dot = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z, one = 1 - t, two = t;
    if (dot < 0) dot = -dot, b = (struct quaternion){-b.w, -b.x, -b.y, -b.z};
    if (dot < 0.9999f) {
        const float angle = acosf(dot);
        one = sinf((1 - t) * angle) / sinf(angle), two = sinf(t * angle) / sinf(angle);
    }
    const struct quaternion q = {one * a.w + two * b.w, one * a.x + two * b.x, one * a.y + two * b.y, one * a.z + two * b.z};
    const float size = sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    return (struct quaternion){q.w / size, q.x / size, q.y / size, q.z / size};
}
static void turn_to_matrix(struct quaternion q, matrix m) {
    const matrix r = {{1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y - q.z * q.w), 2 * (q.x * q.z + q.y * q.w)},
                      {2 * (q.x * q.y + q.z * q.w), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z - q.x * q.w)},
                      {2 * (q.x * q.z - q.y * q.w), 2 * (q.y * q.z + q.x * q.w), 1 - 2 * (q.x * q.x + q.y * q.y)}};
    memcpy(m, r, sizeof r);
}

/* A corner on the picture, and how near it is to the viewer. */
struct corner { float x, y, near; };

static float box_number(const struct limbs *limbs, int32_t box, const int16_t *numbers, int32_t k) {
    return (float)numbers[k] / 10 * (k == 0 && limbs->boxes[box].mirrors != NOWHERE ? -1 : 1);
}
static const struct box *box_shape(const struct limbs *limbs, int32_t box) {
    const int32_t mirrors = limbs->boxes[box].mirrors;
    return &limbs->boxes[mirrors == NOWHERE ? box : mirrors];
}

/* Where all corners are when a share t of the way from one pose to another is done. */
static void corners_place(const struct limbs *limbs, const int16_t *from, const int16_t *to, float t, struct corner corners[MOST_BOXES][MOST_CORNERS]) {
    const struct view_of *v = &limbs->view;
    const float cosine = cosf((float)v->tilt), sine = sinf((float)v->tilt);
    const float distance = (float)v->distance, scale = (float)v->scale, height = (float)v->height;
    /* the robot's place is on the ground */
    const float middle = -PICTURE_TOP - scale * PIXEL_SHAPE * height * cosine * distance / (distance + height * sine);
    matrix turned[MOST_BOXES];
    float places[MOST_BOXES][3];
    for (int32_t i = 0; i < limbs->count; i++) {
        const struct box *box = &limbs->boxes[i], *shape = box_shape(limbs, i);
        matrix own = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
        if (box->turn != NOWHERE) turn_to_matrix(turn_between(turn_of(from + 3 + 3 * box->turn), turn_of(to + 3 + 3 * box->turn), t), own);
        if (box->on == NOWHERE) {
            memcpy(turned[i], own, sizeof own);
            for (int32_t k = 0; k < 3; k++) places[i][k] = ((float)from[k] * (1 - t) + (float)to[k] * t) / 10;
        } else {
            const float (*g)[3] = (const float (*)[3])turned[box->on];
            float way[3];
            for (int32_t k = 0; k < 3; k++) way[k] = box_number(limbs, i, shape->pivot, k) - box_number(limbs, box->on, box_shape(limbs, box->on)->pivot, k);
            for (int32_t r = 0; r < 3; r++) {
                places[i][r] = places[box->on][r] + g[r][0] * way[0] + g[r][1] * way[1] + g[r][2] * way[2];
                for (int32_t c = 0; c < 3; c++) turned[i][r][c] = g[r][0] * own[0][c] + g[r][1] * own[1][c] + g[r][2] * own[2][c];
            }
        }
        for (int32_t n = 0; n < 4 * shape->rings; n++) {
            float d[3], p[3];
            for (int32_t k = 0; k < 3; k++) d[k] = box_number(limbs, i, shape->corners[n], k) - box_number(limbs, i, shape->pivot, k);
            for (int32_t r = 0; r < 3; r++) p[r] = places[i][r] + turned[i][r][0] * d[0] + turned[i][r][1] * d[1] + turned[i][r][2] * d[2];
            const float up = p[1] - height, y = up * cosine - p[2] * sine, near = up * sine + p[2] * cosine, larger = distance / (distance - near);
            corners[i][n] = (struct corner){-PICTURE_LEFT + scale * p[0] * larger, middle - scale * PIXEL_SHAPE * y * larger, near};
        }
    }
}

/* Where the robot is on the picture, with some room around it, as sprites don't end exactly where the boxes do. */
static struct frame robot_frame(const struct limbs *limbs, const struct corner corners[MOST_BOXES][MOST_CORNERS]) {
    static const float ROOM = 10;       /* pixels */
    float left = WIDTH, top = HEIGHT, right = 0, bottom = 0;
    for (int32_t i = 0; i < limbs->count; i++)
        for (int32_t n = 0; n < 4 * box_shape(limbs, i)->rings; n++) {
            left = least(left, corners[i][n].x - ROOM), right = most_of(right, corners[i][n].x + ROOM);
            top = least(top, corners[i][n].y - ROOM), bottom = most_of(bottom, corners[i][n].y + ROOM);
        }
    return (struct frame){(int32_t)most_of(left, 0), (int32_t)most_of(top, 0), (int32_t)least(right, WIDTH), (int32_t)least(bottom, HEIGHT)};
}

/* The faces of a box: two triangles on each side between two rings, and two at each end, seen from outside against the clock. In a mirrored box they go the
   other way around. */
static int32_t box_faces(int32_t rings) { return 8 * (rings - 1) + 4; }
static void face_corners(const struct limbs *limbs, int32_t box, int32_t face, int32_t c[3]) {
    const int32_t rings = box_shape(limbs, box)->rings, sides = 8 * (rings - 1), last = 4 * (rings - 1), other = face % 2;
    if (face < sides) {
        const int32_t a = face / 8 * 4 + face % 8 / 2, b = face / 8 * 4 + (face % 8 / 2 + 1) % 4;
        c[0] = a, c[1] = other ? b + 4 : a + 4, c[2] = other ? b : b + 4;
    } else if (face < sides + 2) c[0] = 0, c[1] = 1 + other, c[2] = 2 + other;
    else c[0] = last + 3, c[1] = last + 2 - other, c[2] = last + 1 - other;
    if (limbs->boxes[box].mirrors != NOWHERE) {
        const int32_t swap = c[1];
        c[1] = c[2], c[2] = swap;
    }
}

struct face { struct corner a, b, c; };
static struct face face_at(const struct limbs *limbs, const struct corner corners[MOST_BOXES][MOST_CORNERS], int32_t number) {
    int32_t c[3];
    face_corners(limbs, number / FACES, number % FACES, c);
    return (struct face){corners[number / FACES][c[0]], corners[number / FACES][c[1]], corners[number / FACES][c[2]]};
}

/* Which face is seen in each pixel, and how near to the viewer that is. */
static void faces_find(const struct limbs *limbs, const struct corner corners[MOST_BOXES][MOST_CORNERS], int16_t seen[HEIGHT][WIDTH], field nearest) {
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) nearest[i / WIDTH][i % WIDTH] = -1e9f, seen[i / WIDTH][i % WIDTH] = NOBODY;
    for (int32_t box = 0; box < limbs->count; box++)
        for (int32_t n = 0; n < box_faces(box_shape(limbs, box)->rings); n++) {
            const struct face f = face_at(limbs, corners, box * FACES + n);
            const float area = (f.b.x - f.a.x) * (f.c.y - f.a.y) - (f.b.y - f.a.y) * (f.c.x - f.a.x);
            if (area >= -1e-6f) continue;               /* it faces away: y goes down */
            const int32_t left = (int32_t)most_of(0, least(f.a.x, least(f.b.x, f.c.x))), top = (int32_t)most_of(0, least(f.a.y, least(f.b.y, f.c.y)));
            const int32_t right = (int32_t)least(WIDTH - 1, ceilf(most_of(f.a.x, most_of(f.b.x, f.c.x))));
            const int32_t bottom = (int32_t)least(HEIGHT - 1, ceilf(most_of(f.a.y, most_of(f.b.y, f.c.y))));
            for (int32_t y = top; y <= bottom; y++)
                for (int32_t x = left; x <= right; x++) {
                    const float px = (float)x + 0.5f - f.a.x, py = (float)y + 0.5f - f.a.y;
                    const float b = (px * (f.c.y - f.a.y) - py * (f.c.x - f.a.x)) / area, c = ((f.b.x - f.a.x) * py - (f.b.y - f.a.y) * px) / area;
                    const float near = f.a.near + b * (f.b.near - f.a.near) + c * (f.c.near - f.a.near);
                    if (b < 0 || c < 0 || b + c > 1 || near <= nearest[y][x]) continue;
                    nearest[y][x] = near, seen[y][x] = (int16_t)(box * FACES + n);
                }
        }
}

/* ---- the sprites -------------------------------------------------------------------------------------------- */

/* A pixel of a sprite, also one that has nothing, color 0, where the body is: the face that it sits on, where on it (as parts of the way along two of its
   sides), and how much it is beside that place, as the body doesn't have exactly the outline of the sprite. back: from the picture to those parts. */
struct spot {
    int16_t face, x, y;
    float along, across, beside_x, beside_y, back[2][2];
    uint8_t color, rim;                 /* without the rim, and its shade there if it is on the outline, or 0 */
    bool unknown;                       /* this place on the robot can't be seen in the other sprite */
};
struct side {
    float axes[MOST_BOXES][2];          /* where each box points to in the picture */
    int32_t count, rim /* its shade */;
    struct spot spots[MOST_SPOTS];
};
struct moving { const struct limbs *limbs; int16_t poses[WAY_POSES][POSE_NUMBERS]; struct side sides[2]; };

static bool on_outline(const uint8_t p[HEIGHT][WIDTH], int32_t x, int32_t y) {
    return p[y][x] && (x == 0 || y == 0 || x == WIDTH - 1 || y == HEIGHT - 1 || !p[y][x - 1] || !p[y][x + 1] || !p[y - 1][x] || !p[y + 1][x]);
}

/* The colour of a pixel without the rim: on the outline it gets the shade of the nearest pixel inside, rather one of the same colour. */
static uint8_t color_inside(const pose_picture p, int32_t x, int32_t y) {
    enum { REACH = 3 };
    const int32_t ramp = p[y][x] / SHADES;
    int32_t nearest = 1000, color = p[y][x];
    if (!on_outline(p, x, y)) return p[y][x];
    for (int32_t v = y - REACH; v <= y + REACH; v++)
        for (int32_t u = x - REACH; u <= x + REACH; u++) {
            if (!is_inside(u, v) || !p[v][u] || on_outline(p, u, v)) continue;
            const int32_t away = (u - x) * (u - x) + (v - y) * (v - y) + (p[v][u] / SHADES != ramp ? 3 : 0);
            if (away < nearest) nearest = away, color = ramp * SHADES + p[v][u] % SHADES;
        }
    return (uint8_t)(color ? color : 1);
}

/* The nearest pixel to (x, y), up to `most` pixels away, where a box is seen that can have one of these colours; 0 = any box. */
static bool box_near(const struct limbs *limbs, const int16_t seen[HEIGHT][WIDTH], int32_t x, int32_t y, uint8_t colors, int32_t most, int32_t *u, int32_t *v) {
    int32_t nearest = most * most + 1;
    for (int32_t reach = 0; reach <= most && reach * reach < nearest; reach++)          /* in squares around it */
        for (int32_t b = y - reach; b <= y + reach; b++)
            for (int32_t a = x - reach; a <= x + reach; a += b == y - reach || b == y + reach ? 1 : 2 * reach) {
                const int32_t away = (a - x) * (a - x) + (b - y) * (b - y);
                if (away >= nearest || !is_inside(a, b) || seen[b][a] == NOBODY || (colors && !(limbs->boxes[seen[b][a] / FACES].colors & colors))) continue;
                nearest = away, *u = a, *v = b;
            }
    return nearest <= most * most;
}

/* From the middle of a box's first ring to that of its last one, on the picture. */
static void box_axis(const struct limbs *limbs, int32_t box, const struct corner corners[MOST_BOXES][MOST_CORNERS], float axis[2]) {
    const int32_t last = 4 * (box_shape(limbs, box)->rings - 1);
    axis[0] = axis[1] = 0;
    for (int32_t n = 0; n < 4; n++) axis[0] += (corners[box][last + n].x - corners[box][n].x) / 4, axis[1] += (corners[box][last + n].y - corners[box][n].y) / 4;
}

/* Set the pixels of a sprite on the faces that are seen in its pose. */
static void sit(struct side *s, const struct limbs *limbs, const struct corner corners[MOST_BOXES][MOST_CORNERS], const int16_t seen[HEIGHT][WIDTH],
                const pose_picture p) {
    enum { BESIDE = 3 /* pixels: as far from its place, a box still counts as that of a pixel with its colour */ };
    int32_t shades[SHADES] = {0};
    s->count = 0, s->rim = 0;
    for (int32_t i = 0; i < limbs->count; i++) box_axis(limbs, i, corners, s->axes[i]);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t u, v;
            if ((!p[y][x] && seen[y][x] == NOBODY) || s->count == MOST_SPOTS) continue;
            const uint8_t color = p[y][x] ? (uint8_t)(1 << p[y][x] / SHADES % 3) : 0;
            const bool fits = color && box_near(limbs, seen, x, y, color, color == PART_ORANGE ? WIDTH : BESIDE, &u, &v);
            if (!fits && !box_near(limbs, seen, x, y, 0, WIDTH, &u, &v)) return;
            const struct face f = face_at(limbs, corners, seen[v][u]);
            float m[2][2] = {{f.b.x - f.a.x, f.c.x - f.a.x}, {f.b.y - f.a.y, f.c.y - f.a.y}};
            if (fabsf(m[0][0] * m[1][1] - m[0][1] * m[1][0]) < 1) m[0][0] += 0.7f, m[1][1] += 0.7f;             /* it is seen from its edge */
            const float det = m[0][0] * m[1][1] - m[0][1] * m[1][0], dx = (float)u + 0.5f - f.a.x, dy = (float)v + 0.5f - f.a.y;
            struct spot *spot = &s->spots[s->count++];
            *spot = (struct spot){.face = seen[v][u], .x = (int16_t)x, .y = (int16_t)y, .beside_x = (float)(x - u), .beside_y = (float)(y - v),
                                  .back = {{m[1][1] / det, -m[0][1] / det}, {-m[1][0] / det, m[0][0] / det}}};
            if (p[y][x]) spot->color = color_inside(p, x, y);
            spot->along = least(most_of(spot->back[0][0] * dx + spot->back[0][1] * dy, -0.3f), 1.3f);
            spot->across = least(most_of(spot->back[1][0] * dx + spot->back[1][1] * dy, -0.3f), 1.3f);
            if (on_outline(p, x, y)) spot->rim = p[y][x] % SHADES, shades[spot->rim]++;
        }
    for (int32_t i = 1; i < SHADES; i++)
        if (shades[i] > shades[s->rim]) s->rim = i;
}

/* Find out which places on the robot can't be seen in the other sprite: they face away in its pose, or something is in front of them. */
static void unknown_find(struct side *s, const struct limbs *limbs, const struct corner corners[MOST_BOXES][MOST_CORNERS], const field nearest) {
    for (int32_t i = 0; i < s->count; i++) {
        struct spot *spot = &s->spots[i];
        const struct face f = face_at(limbs, corners, spot->face);
        const float along = least(most_of(spot->along, 0), 1), across = least(most_of(spot->across, 0), 1);
        const int32_t x = (int32_t)(f.a.x + (f.b.x - f.a.x) * along + (f.c.x - f.a.x) * across);
        const int32_t y = (int32_t)(f.a.y + (f.b.y - f.a.y) * along + (f.c.y - f.a.y) * across);
        const float near = f.a.near + (f.b.near - f.a.near) * along + (f.c.near - f.a.near) * across;
        const bool away = (f.b.x - f.a.x) * (f.c.y - f.a.y) - (f.b.y - f.a.y) * (f.c.x - f.a.x) >= 0;
        spot->unknown = away || !is_inside(x, y) || near < nearest[y][x] - BEHIND;
    }
}

/* 0 = there is no room. poses: that of the first sprite, those on the way, and that of the second one. */
struct moving *moving_new(const struct limbs *limbs, const pose_picture from, const pose_picture to, const limb_pose *poses[WAY_POSES]) {
    struct placed { struct corner corners[MOST_BOXES][MOST_CORNERS]; int16_t seen[HEIGHT][WIDTH]; field nearest; } *placed = malloc(2 * sizeof *placed);
    struct moving *m = malloc(sizeof *m);
    if (!m || !placed) {
        free(m), free(placed);
        return 0;
    }
    m->limbs = limbs;
    for (int32_t i = 0; i < WAY_POSES; i++) memcpy(m->poses[i], poses[i], sizeof m->poses[i]);
    for (int32_t k = 0; k < 2; k++) {
        const int16_t *pose = m->poses[k ? WAY_POSES - 1 : 0];
        corners_place(limbs, pose, pose, 0, placed[k].corners);
        faces_find(limbs, placed[k].corners, placed[k].seen, placed[k].nearest);
        sit(&m->sides[k], limbs, placed[k].corners, placed[k].seen, k ? to : from);
    }
    for (int32_t k = 0; k < 2; k++) unknown_find(&m->sides[k], limbs, placed[!k].corners, placed[!k].nearest);
    free(placed);
    return m;
}
void moving_free(struct moving *m) { free(m); }

/* What is seen of a sprite when its limbs are somewhere else: the colour of each pixel, 0 = nothing, how much of it is covered, which of its pixels that is, and
   how well that was to be seen there: less than 1 if it had to be stretched, as it was seen from the side. empty: the sprite has nothing there, although the
   body is there. */
struct look { uint8_t color[HEIGHT][WIDTH]; field covered, sharp; int16_t from[HEIGHT][WIDTH]; bool empty[HEIGHT][WIDTH]; };

/* What it takes to make a picture: too much for the stack, or for every thread to have it all the time. */
struct work {
    struct corner corners[MOST_BOXES][MOST_CORNERS];
    int16_t seen[HEIGHT][WIDTH];        /* the face of the body that is seen in each pixel, and how near that is */
    field nearest;
    float near[HIGH][WIDE], sharp[MOST_SPOTS];          /* for side_look */
    int16_t spot[HIGH][WIDE], old_spot[HIGH][WIDE];
    struct look looks[2];
    uint8_t body[HEIGHT][WIDTH], colors[2][HEIGHT][WIDTH], old[HEIGHT][WIDTH], plain[HEIGHT][WIDTH];
    int16_t sources[2][HEIGHT][WIDTH], old_sources[HEIGHT][WIDTH];
    field inside[2], deep[2], area, core;
    float ways[2][HEIGHT + 2][WIDTH + 2];               /* for depths */
    bool passed[HEIGHT][WIDTH], own[HEIGHT][WIDTH];     /* for the pieces of a picture */
    int32_t piece[WIDTH * HEIGHT];
};

/* Turn and stretch, but don't stretch anything to more than twice its size: `m` changes. Returns how much it would be stretched. */
static float stretch_limit(float m[2][2]) {
    static const float MOST = 2;
    const float e = (m[0][0] + m[1][1]) / 2, f = (m[0][0] - m[1][1]) / 2, g = (m[1][0] + m[0][1]) / 2, h = (m[1][0] - m[0][1]) / 2;
    const float q = hypotf(e, h), r = hypotf(f, g), larger = q + r, smaller = q - r;                      /* how much it stretches along two axes */
    if (larger <= MOST) return larger;
    const float one = atan2f(g, f), two = atan2f(h, e), left = (two + one) / 2, right = (two - one) / 2;
    const float a = MOST, b = smaller < -MOST ? -MOST : least(smaller, MOST), cl = cosf(left), sl = sinf(left), cr = cosf(right), sr = sinf(right);
    m[0][0] = cl * a * cr - sl * b * sr, m[0][1] = -cl * a * sr - sl * b * cr;
    m[1][0] = sl * a * cr + cl * b * sr, m[1][1] = -sl * a * sr + cl * b * cr;
    return larger;
}

/* f: where the robot is; nothing else is looked at. */
static void side_look(struct work *w, const struct side *s, const struct limbs *limbs, const struct frame *f, struct look *look) {
    const int32_t left = f->left * FINE, right = f->right * FINE, top = f->top * FINE, bottom = f->bottom * FINE;
    memset(look, 0, sizeof *look);
    for (int32_t y = top; y < bottom; y++) for (int32_t x = left; x < right; x++) w->near[y][x] = -1e9f, w->spot[y][x] = NOBODY;
    float turns[MOST_BOXES][2];         /* how each box has turned on the picture: cosine and sine */
    for (int32_t i = 0; i < limbs->count; i++) {
        static const float SHORT = 3;   /* pixels: it points to the viewer, or away */
        float now[2];
        box_axis(limbs, i, w->corners, now);
        const float *then = s->axes[i], size = hypotf(now[0], now[1]) * hypotf(then[0], then[1]);
        const bool known = hypotf(now[0], now[1]) > SHORT && hypotf(then[0], then[1]) > SHORT;
        turns[i][0] = known ? (now[0] * then[0] + now[1] * then[1]) / size : 1, turns[i][1] = known ? (then[0] * now[1] - then[1] * now[0]) / size : 0;
    }
    for (int32_t i = 0; i < s->count; i++) {
        const struct spot *spot = &s->spots[i];
        const struct face on = face_at(limbs, w->corners, spot->face);
        const float m[2][2] = {{on.b.x - on.a.x, on.c.x - on.a.x}, {on.b.y - on.a.y, on.c.y - on.a.y}};
        const float *turn = turns[spot->face / FACES];
        const float x = on.a.x + m[0][0] * spot->along + m[0][1] * spot->across + turn[0] * spot->beside_x - turn[1] * spot->beside_y;
        const float y = on.a.y + m[1][0] * spot->along + m[1][1] * spot->across + turn[1] * spot->beside_x + turn[0] * spot->beside_y;
        const float near = on.a.near + (on.b.near - on.a.near) * spot->along + (on.c.near - on.a.near) * spot->across;
        float turned[2][2];
        for (int32_t r = 0; r < 2; r++) for (int32_t c = 0; c < 2; c++) turned[r][c] = m[r][0] * spot->back[0][c] + m[r][1] * spot->back[1][c];
        w->sharp[i] = 1 / most_of(1, stretch_limit(turned));
        for (int32_t k = 0; k < POINTS * POINTS; k++) {
            const float dx = ((float)(k % POINTS) + 0.5f) / POINTS - 0.5f, dy = ((float)(k / POINTS) + 0.5f) / POINTS - 0.5f;
            /* rounded down, also below 0 */
            const int32_t u = (int32_t)((x + turned[0][0] * dx + turned[0][1] * dy) * FINE + WIDE) - WIDE;
            const int32_t v = (int32_t)((y + turned[1][0] * dx + turned[1][1] * dy) * FINE + HIGH) - HIGH;
            if (u < left || v < top || u >= right || v >= bottom || near < w->near[v][u] || near < w->nearest[v / FINE][u / FINE] - BEHIND) continue;
            w->near[v][u] = near, w->spot[v][u] = (int16_t)i;
        }
    }
    for (int32_t y = top; y < bottom; y++) for (int32_t x = left; x < right; x++) w->old_spot[y][x] = w->spot[y][x];
    for (int32_t y = top + 1; y < bottom - 1; y++)      /* what was stretched has narrow gaps */
        for (int32_t x = left + 1; x < right - 1; x++) {
            const int16_t (*old)[WIDE] = (const int16_t (*)[WIDE])w->old_spot;
            if (old[y][x] != NOBODY) continue;
            if (old[y][x - 1] != NOBODY && old[y][x + 1] != NOBODY) w->spot[y][x] = old[y][x - 1];
            else if (old[y - 1][x] != NOBODY && old[y + 1][x] != NOBODY) w->spot[y][x] = old[y - 1][x];
        }
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) look->from[i / WIDTH][i % WIDTH] = NOBODY;
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            int32_t counts[MOST_RAMPS] = {0}, sums[MOST_RAMPS] = {0}, covered = 0, empty = 0, best = 0;
            look->sharp[y][x] = 1;
            for (int32_t k = 0; k < FINE * FINE; k++) {
                const int32_t i = w->spot[y * FINE + k / FINE][x * FINE + k % FINE];
                if (i == NOBODY) continue;
                if (!s->spots[i].color) { empty++; continue; }
                covered++, counts[s->spots[i].color / SHADES]++, sums[s->spots[i].color / SHADES] += s->spots[i].color % SHADES;
            }
            look->covered[y][x] = (float)covered / (FINE * FINE), look->empty[y][x] = empty * 2 > FINE * FINE;
            if (covered * 2 < FINE * FINE) continue;
            for (int32_t r = 1; r < MOST_RAMPS; r++) if (counts[r] > counts[best]) best = r;
            const int32_t color = best * SHADES + (sums[best] + counts[best] / 2) / counts[best];
            look->color[y][x] = (uint8_t)(color ? color : 1);
            for (int32_t k = 0; k < FINE * FINE; k++) { /* the one in the middle, or one of that colour */
                const int32_t n = (k + FINE * FINE / 2) % (FINE * FINE), i = w->spot[y * FINE + n / FINE][x * FINE + n % FINE];
                if (i == NOBODY || !s->spots[i].color || s->spots[i].color / SHADES != best) continue;
                look->from[y][x] = (int16_t)i, look->sharp[y][x] = w->sharp[i];
                break;
            }
        }
}

/* ---- a picture in between ----------------------------------------------------------------------------------- */

/* How deep inside an area each pixel is, or how far outside if it is less than 0, up to `most` pixels. ramp: only the area of this colour; NOBODY = all. */
static void depths(struct work *work, const uint8_t p[HEIGHT][WIDTH], int32_t ramp, const struct frame *f, float most, field result) {
    for (int32_t k = 0; k < 2; k++) {
        float (*w)[WIDTH + 2] = work->ways[k];
        for (int32_t y = f->top; y < f->bottom + 2; y++)
            for (int32_t x = f->left; x < f->right + 2; x++) {
                const bool edge = y == f->top || x == f->left || y == f->bottom + 1 || x == f->right + 1;
                const uint8_t color = edge ? 0 : p[y - 1][x - 1];
                const bool in = color && (ramp == NOBODY || color / SHADES == ramp);
                w[y][x] = in == (k == 0) ? 99 : 0;      /* how far it is to the nearest pixel outside, and to the nearest one inside */
            }
        for (int32_t y = f->top + 1; y <= f->bottom; y++)
            for (int32_t x = f->left + 1; x <= f->right; x++)
                w[y][x] = least(w[y][x], least(least(w[y][x - 1], w[y - 1][x]) + 1, least(w[y - 1][x - 1], w[y - 1][x + 1]) + 1.414f));
        for (int32_t y = f->bottom; y > f->top; y--)
            for (int32_t x = f->right; x > f->left; x--)
                w[y][x] = least(w[y][x], least(least(w[y][x + 1], w[y + 1][x]) + 1, least(w[y + 1][x + 1], w[y + 1][x - 1]) + 1.414f));
    }
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            const float in = work->ways[0][y + 1][x + 1], out = work->ways[1][y + 1][x + 1];
            result[y][x] = in > 0 ? least(in - 0.5f, most) : -least(out - 0.5f, most);
        }
}

/* Pixels without a colour get that of the nearest one that has one, up to REACH pixels away, and its source with it. */
static void colors_spread(struct work *w, uint8_t p[HEIGHT][WIDTH], int16_t sources[HEIGHT][WIDTH], const struct frame *f) {
    enum { REACH = 6 };
    static const int8_t sides[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (int32_t round = 0; round < REACH; round++) {
        memcpy(w->old, p, sizeof w->old), memcpy(w->old_sources, sources, sizeof w->old_sources);
        for (int32_t y = f->top; y < f->bottom; y++)
            for (int32_t x = f->left; x < f->right; x++)
                for (int32_t k = 0; k < 4 && !p[y][x]; k++) {
                    const int32_t u = x + sides[k][0], v = y + sides[k][1];
                    if (is_inside(u, v) && w->old[v][u]) p[y][x] = w->old[v][u], sources[y][x] = w->old_sources[v][u];
                }
    }
}

/* Go through a piece of the picture from one of its pixels on, or through a hole in it, and write down its pixels. touches: it reaches the edge of the frame. */
static int32_t piece_find(struct work *w, const uint8_t p[HEIGHT][WIDTH], int32_t x, int32_t y, const struct frame *f, bool *touches) {
    const bool hole = !p[y][x];
    int32_t end = 0;
    *touches = false;
    w->passed[y][x] = true, w->piece[end++] = y * WIDTH + x;
    for (int32_t next = 0; next < end; next++)
        for (int32_t k = 0; k < 9; k++) {
            const int32_t dx = k % 3 - 1, dy = k / 3 - 1, u = w->piece[next] % WIDTH + dx, v = w->piece[next] / WIDTH + dy;
            if (hole && dx && dy) continue;
            if (u < f->left || v < f->top || u >= f->right || v >= f->bottom) { *touches = true; continue; }
            if (w->passed[v][u] || !p[v][u] != hole) continue;
            w->passed[v][u] = true, w->piece[end++] = v * WIDTH + u;
        }
    return end;
}

/* Whether there is something of the picture up to `reach` pixels away that is part of the piece, or not. */
static bool is_near(const struct work *w, const uint8_t p[HEIGHT][WIDTH], int32_t x, int32_t y, int32_t reach, bool own) {
    for (int32_t v = y - reach; v <= y + reach; v++)
        for (int32_t u = x - reach; u <= x + reach; u++)
            if (is_inside(u, v) && p[v][u] && w->own[v][u] == own) return true;
    return false;
}

/* Take away small pieces that fly around alone, join larger ones to what is close to them, and fill small holes. */
static void tidy(struct work *w, uint8_t p[HEIGHT][WIDTH], const uint8_t colors[HEIGHT][WIDTH], const struct frame *f) {
    enum { SPECK = 12, FAR_SPECK = 60, HOLE = 3 /* pixels, at most */, NEAR = 3, GAP = 3 };
    int32_t largest = 0;
    bool touches;
    memset(w->passed, 0, sizeof w->passed), memset(w->own, 0, sizeof w->own);
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            if (!p[y][x] || w->passed[y][x]) continue;
            const int32_t count = piece_find(w, p, x, y, f, &touches);
            if (count > largest) largest = count;
        }
    memset(w->passed, 0, sizeof w->passed);
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            if (!p[y][x] || w->passed[y][x]) continue;
            const int32_t count = piece_find(w, p, x, y, f, &touches);
            bool far = true;
            if (count == largest) continue;
            for (int32_t k = 0; k < count; k++) w->own[w->piece[k] / WIDTH][w->piece[k] % WIDTH] = true;
            for (int32_t k = 0; k < count && far; k++) far = !is_near(w, p, w->piece[k] % WIDTH, w->piece[k] / WIDTH, NEAR, false);
            if (count < SPECK || (count < FAR_SPECK && far))
                for (int32_t k = 0; k < count; k++) p[w->piece[k] / WIDTH][w->piece[k] % WIDTH] = 0;
            else if (!far)
                for (int32_t round = 0; round < GAP; round++) {                 /* from the piece on, where something else is close */
                    int32_t new = 0;
                    for (int32_t v = f->top; v < f->bottom; v++)
                        for (int32_t u = f->left; u < f->right; u++)
                            if (!p[v][u] && is_near(w, p, u, v, 1, true) && is_near(w, p, u, v, GAP - round, false)) w->piece[new++] = v * WIDTH + u;
                    bool joined = false;
                    for (int32_t k = 0; k < new; k++) joined |= is_near(w, p, w->piece[k] % WIDTH, w->piece[k] / WIDTH, 1, false);
                    for (int32_t k = 0; k < new; k++) {
                        const int32_t v = w->piece[k] / WIDTH, u = w->piece[k] % WIDTH;
                        if (joined && !is_near(w, p, u, v, 1, false)) continue;
                        p[v][u] = colors[v][u], w->own[v][u] = w->passed[v][u] = true;
                    }
                    if (joined) break;
                }
            memset(w->own, 0, sizeof w->own);
        }
    memset(w->passed, 0, sizeof w->passed);
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            if (p[y][x] || w->passed[y][x]) continue;
            const int32_t count = piece_find(w, p, x, y, f, &touches);
            for (int32_t k = 0; k < count && !touches && count <= HOLE; k++) {
                const int32_t v = w->piece[k] / WIDTH, u = w->piece[k] % WIDTH;
                p[v][u] = colors[v][u];
            }
        }
}

/* Take away flat bumps on straight edges, and fill such notches in them: there the two sprites are one pixel apart, and chance decides. after: the part of the way
   that is done. What a sprite has itself stays near its own pose. */
static void outline_smooth(struct work *w, uint8_t p[HEIGHT][WIDTH], const uint8_t colors[HEIGHT][WIDTH], const struct frame *f, float after) {
    enum { LONG = 2 /* pixels, at most */ };
    static const int8_t sides[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    static const float WHOLE = 0.9f, NEAR = 0.85f;
    memcpy(w->old, p, sizeof w->old);
    #define THERE(x, y) (is_inside(x, y) && w->old[y][x])
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++)
            for (int32_t k = 0; k < 4; k++) {
                const int32_t dx = sides[k][0], dy = sides[k][1], ax = dy ? 1 : 0, ay = dx ? 1 : 0;             /* to the outside, and along the edge */
                const bool bump = THERE(x, y);
                int32_t count = 0;
                if (THERE(x - ax, y - ay) == bump) continue;            /* not at the start of it */
                while (count <= LONG && THERE(x + ax * count, y + ay * count) == bump) count++;
                bool flat = count <= LONG;
                for (int32_t n = -1; n <= count && flat; n++) flat = !THERE(x + ax * n + dx, y + ay * n + dy) && THERE(x + ax * n - dx, y + ay * n - dy);
                for (int32_t n = 0; n < count && flat; n++)
                    for (int32_t c = 0; c < 2; c++) {
                        const float covered = w->looks[c].covered[y + ay * n][x + ax * n];
                        if ((c ? after : 1 - after) > NEAR && (bump ? covered > WHOLE : covered < 1 - WHOLE)) flat = false;
                    }
                for (int32_t n = 0; n < count && flat; n++) p[y + ay * n][x + ax * n] = bump ? 0 : colors[y + ay * n][x + ax * n];
            }
    #undef THERE
}

/* The picture after the part t of the way, 0 < t < 1. origins: which of the two sprites each pixel is from, 0 or 1, and where; or 0. Returns whether there was
   room to make it, and anything to see. */
bool moving_picture(const struct moving *m, double t, pose_picture result, struct origin (*origins)[PICTURE_WIDTH]) {
    static const float FADES = 6;       /* pixels: what is as deep inside in one look and outside in the other is gone at half the way */
    static const float CORE = 1.1f;     /* pixels: what is as deep inside the body is there, even if neither sprite shows it */
    static const float BESIDE = 1.5f;   /* pixels: what is so far beside its box is a detail that the boxes don't know */
    static const float IN_FRONT = 6;    /* what is in front, as the boxes say, counts so much more */
    static const float SOONER = 1.7f;   /* the colours go over so much faster than the outline, in the middle of the way, as details of both look dirty */
    const float after = (float)t, before = 1 - after, turned = least(most_of((after - 0.5f) * SOONER + 0.5f, 0), 1);
    const int32_t half = after < 0.5f ? 0 : 1, rim = (int32_t)lroundf(before * (float)m->sides[0].rim + after * (float)m->sides[1].rim);
    struct frame f = {WIDTH, HEIGHT, 0, 0};
    uint32_t there = 0;
    memset(result, 0, sizeof(pose_picture));
    for (int32_t i = 0; origins && i < WIDTH * HEIGHT; i++) origins[i / WIDTH][i % WIDTH] = (struct origin){NOWHERE, 0, 0};
    struct work *w = malloc(sizeof *w);
    if (!w) return false;
    const float way = after * (WAY_POSES - 1);
    const int32_t last = way < WAY_POSES - 2 ? (int32_t)way : WAY_POSES - 2;                /* the last of the poses that it has gone through */
    corners_place(m->limbs, m->poses[last], m->poses[last + 1], way - (float)last, w->corners);
    faces_find(m->limbs, w->corners, w->seen, w->nearest);
    const struct frame all = robot_frame(m->limbs, w->corners);
    struct look *looks = w->looks;
    for (int32_t k = 0; k < 2; k++) side_look(w, &m->sides[k], m->limbs, &all, &looks[k]);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            w->body[y][x] = w->seen[y][x] != NOBODY;
            if (!w->body[y][x] && !looks[0].color[y][x] && !looks[1].color[y][x]) continue;
            f = (struct frame){x < f.left ? x : f.left, y < f.top ? y : f.top, x >= f.right ? x + 1 : f.right, y >= f.bottom ? y + 1 : f.bottom};
            for (int32_t k = 0; k < 2; k++) if (looks[k].color[y][x]) there |= 1u << looks[k].color[y][x] / SHADES;
        }
    if (f.left >= f.right) {
        free(w);
        return false;
    }
    depths(w, w->body, NOBODY, &f, FADES, w->core);
    for (int32_t k = 0; k < 2; k++) {
        depths(w, looks[k].color, NOBODY, &f, FADES, w->inside[k]);
        for (int32_t r = 0; r < MOST_RAMPS; r++) {      /* deep: the square root of how far a pixel is from the edge of the area of its colour */
            if (!(there >> r & 1)) continue;
            depths(w, looks[k].color, r, &f, FADES, w->area);
            for (int32_t y = f.top; y < f.bottom; y++)
                for (int32_t x = f.left; x < f.right; x++)
                    if (w->area[y][x] > 0) w->deep[k][y][x] = sqrtf(w->area[y][x]);
                    else if (!looks[k].color[y][x]) w->deep[k][y][x] = 0;
        }
        for (int32_t y = f.top; y < f.bottom; y++)      /* on the edge it counts how much of the pixel is covered */
            for (int32_t x = f.left; x < f.right; x++)
                if (fabsf(w->inside[k][y][x]) <= 0.51f) w->inside[k][y][x] = looks[k].covered[y][x] - 0.5f;
        memcpy(w->colors[k], looks[k].color, sizeof w->colors[k]), memcpy(w->sources[k], looks[k].from, sizeof w->sources[k]);
        colors_spread(w, w->colors[k], w->sources[k], &f);
    }
    for (int32_t y = f.top; y < f.bottom; y++)
        for (int32_t x = f.left; x < f.right; x++) {
            const struct box *box = w->body[y][x] ? &m->limbs->boxes[w->seen[y][x] / FACES] : 0;
            const struct spot *spots[2];
            /* whether each sprite shows something here, something that isn't mixed, and something that the other one can't know of */
            bool has[2], whole[2], knows[2];
            for (int32_t k = 0; k < 2; k++) {
                const int32_t i = looks[k].from[y][x];
                spots[k] = i == NOBODY ? 0 : &m->sides[k].spots[i], has[k] = spots[k];
                whole[k] = has[k] && (m->limbs->boxes[spots[k]->face / FACES].whole || square(spots[k]->beside_x) + square(spots[k]->beside_y) > square(BESIDE));
                knows[k] = has[k] && spots[k]->unknown;
            }
            const bool mixed = before * w->inside[0][y][x] + after * w->inside[1][y][x] > 0, empty = looks[0].empty[y][x] || looks[1].empty[y][x];
            bool is_there = has[0] && has[1];
            /* the body is there, and neither sprite says that there is a gap */
            is_there |= box && !empty && (w->core[y][x] > CORE || box->colors == PART_BLUE);
            if (!has[0] && !has[1]) is_there |= mixed;
            for (int32_t k = 0; k < 2; k++)
                if (has[k] && !has[!k]) is_there |= (knows[k] && (box || whole[k]) && !looks[!k].empty[y][x]) || (whole[k] ? k == half : mixed);
            if (!is_there) continue;
            const int32_t one = has[0] || !has[1] ? w->colors[0][y][x] : 0, two = has[1] || !has[0] ? w->colors[1][y][x] : 0;
            if (!one && !two) continue;
            float weight_one = (1 - turned) * square(looks[0].sharp[y][x]) + 1e-6f, weight_two = turned * square(looks[1].sharp[y][x]) + 1e-6f;
            if (has[0] && has[1]) {
                const int32_t front = box ? w->seen[y][x] / FACES : NOBODY, first = spots[0]->face / FACES, second = spots[1]->face / FACES;
                if (first != second && first == front) weight_one *= IN_FRONT;                  /* they show different parts of the robot */
                if (first != second && second == front) weight_two *= IN_FRONT;
                if (whole[0] || whole[1] || first != second) *(weight_one < weight_two ? &weight_one : &weight_two) = 0;
            }
            const float share = weight_two / (weight_one + weight_two);
            const bool first = !two || (one && weight_one * (w->deep[0][y][x] + 0.1f) >= weight_two * (w->deep[1][y][x] + 0.1f));
            const float shade = !one ? (float)(two % SHADES) : !two ? (float)(one % SHADES) : (1 - share) * (float)(one % SHADES) + share * (float)(two % SHADES);
            const int32_t color = (first ? one : two) / SHADES * SHADES + (int32_t)lroundf(shade);
            result[y][x] = (uint8_t)(color ? color : 1);
        }
    for (int32_t y = f.top; y < f.bottom; y++)          /* for the holes */
        for (int32_t x = f.left; x < f.right; x++) if (!w->colors[0][y][x]) w->colors[0][y][x] = w->colors[1][y][x] ? w->colors[1][y][x] : 1;
    outline_smooth(w, result, w->colors[0], &f, after);
    tidy(w, result, w->colors[0], &f);
    memcpy(w->plain, result, sizeof w->plain);
    for (int32_t y = f.top; y < f.bottom; y++)
        for (int32_t x = f.left; x < f.right; x++) {
            if (!w->plain[y][x]) continue;
            /* it is from the nearer sprite, or from the other one if that has nothing there, or it goes with what is beside it */
            const int32_t k = looks[half].from[y][x] != NOBODY || (looks[!half].from[y][x] == NOBODY && w->sources[half][y][x] != NOBODY) ? half : !half;
            const int32_t from = w->sources[k][y][x], shade = looks[k].from[y][x] == NOBODY ? 0 : m->sides[k].spots[from].rim;
            if (rim && on_outline(w->plain, x, y)) result[y][x] = (uint8_t)(w->plain[y][x] / SHADES * SHADES + (shade ? shade : rim));
            if (origins && from != NOBODY) origins[y][x] = (struct origin){(int8_t)k, (uint8_t)m->sides[k].spots[from].x, (uint8_t)m->sides[k].spots[from].y};
        }
    free(w);
    return true;
}
