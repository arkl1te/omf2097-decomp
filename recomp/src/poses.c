/* Smoother scrap and destruction moves for Jaguar. Not part of the original.
 *
 * Both moves go through a few poses that are far apart. When Jaguar is loaded, one picture is made between each pose and the next
 * one in the script, and shown at the end of the time of the first. So a move takes as long as before, and each of its own poses
 * comes at the same moment, with its sounds and with what it does to the opponent.
 *
 * The robot is made of stiff parts with joints between them. `poses` says where the joints are in each picture. From that follows
 * which part each pixel belongs to. In between, the joints are halfway, and each part is taken from one of the two pictures and laid
 * along them.
 *
 * Only the window shows these pictures (draw_list_pose): the game finds out what touches a robot from the frame, so its frame keeps
 * the original's poses, and fights, recordings and network games don't change. */
#include <math.h>
#include <stdlib.h>

#include "har.h"
#include "poses.h"

enum { JAGUAR = 0, SIDES = 2 };                         /* HAR_MODEL */
enum { LEFT = -60, TOP = -105, WIDTH = 120, HEIGHT = 125 };     /* the room for a picture, around the robot's place */

enum joint {
    CROWN, NECK, WAIST,
    SHOULDER_L, ELBOW_L, WRIST_L, FINGERS_L, SHOULDER_R, ELBOW_R, WRIST_R, FINGERS_R,       /* left and right on the picture */
    HIP_L, KNEE_L, ANKLE_L, TOES_L, HIP_R, KNEE_R, ANKLE_R, TOES_R,
    SPIKE_L, SPIKE_R,                                   /* the ends of those on the shoulders; {0, 0} = not seen */
    JOINTS
};
enum part { HEAD, CHEST, BELLY, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R, THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, PARTS };

struct point { double x, y; };

/* The pictures of the two moves, which are the same in both: the box each has in the file, and its joints. */
enum { A, B, C, D, E, F, G, H, I, POSES };
static const struct pose { int16_t x, y, width, height; struct point joints[JOINTS]; } poses[POSES] = {
    [A] = {-22, -81, 56, 85, {
        {7, -81}, {4.6, -72}, {3, -54},
        {-9, -67}, {-19, -53}, {-10, -53}, {-5, -51}, {17, -66}, {23, -55}, {28, -48}, {33, -47},
        {1.5, -41}, {-.4, -21}, {-13.8, -5.6}, {-6, 2}, {6.5, -41.5}, {15.4, -23}, {10, -6}, {21, -1}, {-9, -76}, {26, -76}}},
    [B] = {-25, -80, 59, 83, {
        {5, -80}, {4, -70}, {2.5, -53.5},
        {-12, -66}, {-17, -52}, {-20, -41}, {-20, -37}, {19.5, -66}, {24, -52}, {27.5, -40}, {29, -37},
        {-1, -41}, {-.4, -21}, {-10, -8.4}, {-7, 1}, {6.7, -41}, {13, -22}, {10, -8}, {17, -1}, {-15, -74}, {27, -73}}},
    [C] = {-29, -63, 54, 69, {
        {-1, -61}, {-1, -59}, {0, -47},
        {-16, -56.5}, {-19.5, -40.5}, {-24.6, -24}, {-25.5, -19}, {16, -54}, {20.5, -38}, {19, -22}, {19, -17},
        {-3, -35}, {-10.4, -22}, {-14.4, -2}, {-18, 4}, {4.7, -35}, {8.8, -16.6}, {15, -8.6}, {13, -1}, {-24, -56}, {0, 0}}},
    [D] = {-30, -49, 53, 54, {
        {-1, -48}, {-1, -46}, {0, -37},
        {-17.4, -45.8}, {-21, -29.5}, {-25.6, -12.8}, {-27, -8}, {15, -43}, {18.7, -26.4}, {17.2, -10}, {17, -6},
        {-3, -32}, {-10.5, -21.8}, {-13.7, -.5}, {-18, 4}, {5.5, -31}, {10.6, -15}, {16, -8}, {16.5, -1}, {-25, -40}, {0, 0}}},
    [E] = {-35, -72, 61, 80, {
        {0, -72}, {0, -62.3}, {.7, -44.5},
        {-13, -58}, {-18, -56}, {-29.6, -61}, {-34, -61}, {14, -58}, {17, -54}, {20.4, -59.3}, {25, -57},
        {-3, -34}, {-10.5, -20}, {-11.5, -1}, {-16, 6}, {5.3, -32.6}, {11, -15.4}, {17.8, -6}, {17, 0}, {-22, -65}, {21, -64}}},
    [F] = {-24, -96, 55, 101, {
        {2, -72}, {1.5, -65}, {.9, -49.8},
        {-13, -60}, {-17.8, -74.7}, {-20, -90}, {-20, -94}, {17, -59.5}, {20.6, -74.8}, {25.3, -91}, {26, -95},
        {-3.5, -37}, {-10.5, -21}, {-9.8, -6}, {-14, 3}, {5, -36}, {10.5, -17.5}, {15.8, -5}, {16, 0}, {0, 0}, {0, 0}}},
    [G] = {-41, -76, 75, 81, {
        {1.5, -76}, {1.5, -67}, {.9, -49},
        {-12, -61}, {-22, -61.5}, {-36, -70}, {-41, -70}, {14, -61}, {19, -61}, {28.8, -64.7}, {33, -62},
        {-3, -36.5}, {-9.8, -20}, {-9.3, -4}, {-14, 4}, {5.5, -35.5}, {12.2, -17.4}, {18, -4.6}, {18, 0}, {-18, -73}, {22, -73}}},
    [H] = {-41, -76, 76, 81, {
        {1.5, -76}, {1.5, -67}, {.8, -48.5},
        {-14, -62}, {-24.5, -48.5}, {-37.4, -36}, {-40, -34}, {17, -61.5}, {23, -46.5}, {30.3, -30.7}, {32, -27},
        {-3, -36}, {-9.5, -20}, {-8.8, -1.7}, {-14, 4}, {5.5, -35}, {13, -17}, {19, -4}, {20, 0}, {-19, -72}, {22, -72}}},
    [I] = {-30, -97, 61, 112, {
        {2, -75}, {1.5, -67}, {.8, -49.3},
        {-13.9, -60}, {-20.5, -75}, {-25, -91.5}, {-26, -96}, {16.8, -59.6}, {20.7, -75.6}, {25.2, -92}, {27, -96},
        {-3.7, -35.7}, {-5.5, -15}, {-6.5, 4.4}, {-6.5, 14}, {5, -35}, {17, -49}, {13.6, -27}, {12, -16}, {0, 0}, {0, 0}}},
};

/* What follows what in the two scripts. `next` has a bit for each part that is taken from the second picture, not the first. */
#define BIT(part) (1u << (part))
#define LEFT_ARM (BIT(ARM_L) | BIT(FOREARM_L) | BIT(HAND_L))
#define RIGHT_ARM (BIT(ARM_R) | BIT(FOREARM_R) | BIT(HAND_R))
#define LEFT_LEG (BIT(THIGH_L) | BIT(SHIN_L) | BIT(FOOT_L))
#define RIGHT_LEG (BIT(THIGH_R) | BIT(SHIN_R) | BIT(FOOT_R))
static const struct change { uint8_t from, to; uint16_t next; bool bows; /* the head is behind the chest */ } changes[] = {
    {A, B, LEFT_ARM | RIGHT_ARM | BIT(HEAD) | BIT(CHEST), false},
    {B, C, LEFT_ARM | RIGHT_ARM | LEFT_LEG | RIGHT_LEG, true},
    {C, D, 0, true},
    {D, E, BIT(HEAD) | BIT(CHEST) | BIT(BELLY) | LEFT_LEG | RIGHT_LEG, true},
    {E, F, LEFT_ARM | RIGHT_ARM, false},
    {F, G, BIT(HEAD) | BIT(CHEST) | BIT(BELLY), false},
    {G, H, LEFT_ARM | RIGHT_ARM, false},
    {F, I, BIT(HEAD) | RIGHT_LEG, false},
    {I, G, BIT(HEAD) | BIT(CHEST) | BIT(BELLY), false},
};
enum { CHANGES = sizeof changes / sizeof *changes };

typedef uint8_t picture[HEIGHT][WIDTH];

/* ---- which part a pixel belongs to -------------------------------------------------------------------------- */

static struct point plus(struct point a, struct point b) { return (struct point){a.x + b.x, a.y + b.y}; }
static struct point minus(struct point a, struct point b) { return (struct point){a.x - b.x, a.y - b.y}; }
static struct point times(struct point a, double n) { return (struct point){a.x * n, a.y * n}; }
static double dot(struct point a, struct point b) { return a.x * b.x + a.y * b.y; }
static double cross(struct point a, struct point b) { return a.x * b.y - a.y * b.x; }
static double length(struct point a) { return sqrt(dot(a, a)); }
static struct point middle(struct point a, struct point b) { return times(plus(a, b), 0.5); }

static double from_line(struct point p, struct point a, struct point b) {
    struct point way = minus(b, a);
    double part = dot(minus(p, a), way) / fmax(dot(way, way), 1e-9);
    return length(minus(p, plus(a, times(way, fmin(1, fmax(0, part))))));
}

/* How far a point is from a shape with four corners, given clockwise; below 0 inside. */
static double from_shape(struct point p, const struct point corners[4]) {
    double nearest = 1e9;
    bool inside = true;
    for (int32_t i = 0; i < 4; i++) {
        struct point a = corners[i], b = corners[(i + 1) % 4];
        nearest = fmin(nearest, from_line(p, a, b));
        if (cross(minus(b, a), minus(p, a)) < 0) inside = false;
    }
    return inside ? -nearest : nearest;
}

/* The two joints of a part that has the shape of a stick, and half of its width. */
static const struct { uint8_t from, to; double width; } sticks[PARTS] = {
    [HEAD] = {NECK, CROWN, 0},
    [ARM_L] = {SHOULDER_L, ELBOW_L, 3.5}, [FOREARM_L] = {ELBOW_L, WRIST_L, 3}, [HAND_L] = {WRIST_L, FINGERS_L, 3},
    [ARM_R] = {SHOULDER_R, ELBOW_R, 3.5}, [FOREARM_R] = {ELBOW_R, WRIST_R, 3}, [HAND_R] = {WRIST_R, FINGERS_R, 3},
    [THIGH_L] = {HIP_L, KNEE_L, 4}, [SHIN_L] = {KNEE_L, ANKLE_L, 3}, [FOOT_L] = {ANKLE_L, TOES_L, 2.5},
    [THIGH_R] = {HIP_R, KNEE_R, 4}, [SHIN_R] = {KNEE_R, ANKLE_R, 3}, [FOOT_R] = {ANKLE_R, TOES_R, 2.5},
};

static double from_part(struct point p, const struct point *j, enum part part) {
    if (part == HEAD) {
        struct point crown = j[CROWN], neck = j[NECK];
        if (neck.y - crown.y < 5) return 1e9;           /* not seen */
        return from_shape(p, (struct point[4]){{crown.x - 10, crown.y}, {crown.x + 10, crown.y}, {neck.x + 4, neck.y + 1}, {neck.x - 4, neck.y + 1}});
    }
    if (part == CHEST) {
        struct point l = j[SHOULDER_L], r = j[SHOULDER_R], w = j[WAIST];
        double d = from_shape(p, (struct point[4]){{l.x + 3, l.y - 4}, {r.x - 3, r.y - 4}, {w.x + 9, w.y - 1}, {w.x - 9, w.y - 1}});
        if (j[SPIKE_L].x != 0) d = fmin(d, from_line(p, plus(l, (struct point){2, -2}), j[SPIKE_L]) - 1.5);
        if (j[SPIKE_R].x != 0) d = fmin(d, from_line(p, plus(r, (struct point){-2, -2}), j[SPIKE_R]) - 1.5);
        return d;
    }
    if (part == BELLY) {
        struct point l = j[HIP_L], r = j[HIP_R], w = j[WAIST];
        return from_shape(p, (struct point[4]){{w.x - 8, w.y}, {w.x + 9, w.y}, {r.x + 4, r.y - 1}, {l.x - 4, l.y - 1}});
    }
    return from_line(p, j[sticks[part].from], j[sticks[part].to]) - sticks[part].width;
}

static struct point pixel_middle(int32_t x, int32_t y) { return (struct point){LEFT + x + 0.5, TOP + y + 0.5}; }

/* PARTS where there is nothing. */
static void parts_find(picture p, const struct pose *pose, picture parts) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            double nearest = 1e9;
            parts[y][x] = PARTS;
            for (enum part part = 0; part < PARTS && p[y][x]; part++) {
                double d = from_part(pixel_middle(x, y), pose->joints, part);
                if (d < nearest) nearest = d, parts[y][x] = (uint8_t)part;
            }
        }
}

/* ---- the picture in between --------------------------------------------------------------------------------- */

/* An arm swings: where its next joint is, from how it lies in the two pictures. */
static struct point swing(struct point start, struct point one, struct point two) {
    double angle = atan2(one.y, one.x), turn = atan2(cross(one, two), dot(one, two)), size = (length(one) + length(two)) / 2;
    return plus(start, (struct point){size * cos(angle + turn / 2), size * sin(angle + turn / 2)});
}

static void joints_between(const struct point *a, const struct point *b, struct point *j) {
    for (int32_t i = 0; i < JOINTS; i++) j[i] = middle(a[i], b[i]);
    for (int32_t arm = SHOULDER_L; arm <= SHOULDER_R; arm += SHOULDER_R - SHOULDER_L)
        for (int32_t i = arm; i < arm + 3; i++) j[i + 1] = swing(j[i], minus(a[i + 1], a[i]), minus(b[i + 1], b[i]));
}

/* The place in a part's own picture (`own` joints) of what is seen at `p` in between (`j`). */
static struct point place_in_part(struct point p, enum part part, const struct point *j, const struct point *own) {
    if (part == CHEST || part == BELLY) {               /* it can turn and bow, so three joints say where it is */
        int32_t l = part == CHEST ? SHOULDER_L : HIP_L, r = part == CHEST ? SHOULDER_R : HIP_R;
        struct point across = minus(j[r], j[l]), down = minus(j[WAIST], j[l]), at = minus(p, j[l]);
        double area = cross(across, down), u = cross(at, down) / area, v = cross(across, at) / area;
        return plus(own[l], plus(times(minus(own[r], own[l]), u), times(minus(own[WAIST], own[l]), v)));
    }
    int32_t from = sticks[part].from, to = sticks[part].to;
    struct point way = minus(j[to], j[from]), own_way = minus(own[to], own[from]), at = minus(p, j[from]);
    double along = dot(at, way) / dot(way, way), beside = cross(way, at) / length(way);
    struct point side = times((struct point){-own_way.y, own_way.x}, 1 / length(own_way));
    return plus(own[from], plus(times(own_way, along), times(side, beside)));
}

/* From the back to the front. */
static const uint8_t order[] = {THIGH_L, SHIN_L, FOOT_L, BELLY, THIGH_R, SHIN_R, FOOT_R, CHEST, HEAD, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R};
static const uint8_t order_bowing[] = {THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, BELLY, HEAD, CHEST, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R};

/* Whether there is something within `reach` pixels in one direction. */
static bool ends_at(picture p, int32_t x, int32_t y, int32_t dx, int32_t dy, int32_t reach) {
    for (int32_t i = 1; i <= reach; i++) {
        int32_t u = x + i * dx, v = y + i * dy;
        if (u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT && p[v][u]) return true;
    }
    return false;
}

/* Close the narrow gaps that open where parts have moved apart, or where one was hidden behind another, such as the chest behind the
   chin. */
static void close_gaps(picture p, const struct point *j) {
    static picture old;
    memcpy(old, p, sizeof old);
    for (int32_t y = 1; y < HEIGHT - 1; y++)
        for (int32_t x = 1; x < WIDTH - 1; x++) {
            struct point at = pixel_middle(x, y);
            bool below_head = fabs(at.x - j[NECK].x) < 9 && at.y > j[NECK].y - 4 && at.y < j[WAIST].y - 4;
            bool across = ends_at(old, x, y, -1, 0, 2) && ends_at(old, x, y, 1, 0, 2);
            bool down = ends_at(old, x, y, 0, -1, below_head ? 3 : 2) && ends_at(old, x, y, 0, 1, below_head ? 3 : 2);
            if (old[y][x] || !down || !(across || below_head)) continue;
            for (int32_t reach = 1; !p[y][x]; reach++)  /* like what is nearest, below or beside it if possible */
                p[y][x] = ends_at(old, x, y, 0, 1, reach) ? old[y + reach][x] : ends_at(old, x, y, 1, 0, reach) ? old[y][x + reach] :
                          ends_at(old, x, y, -1, 0, reach) ? old[y][x - reach] : ends_at(old, x, y, 0, -1, reach) ? old[y - reach][x] : 0;
        }
}

/* Take away the specks that aren't connected with the robot. */
static void remove_specks(picture p) {
    enum { SPECK = 8 /* pixels */ };
    static bool seen[HEIGHT][WIDTH];
    static struct { int16_t x, y; } found[HEIGHT * WIDTH];
    memset(seen, 0, sizeof seen);
    for (int32_t start = 0; start < WIDTH * HEIGHT; start++) {
        int32_t count = 0;
        if (!p[start / WIDTH][start % WIDTH] || seen[start / WIDTH][start % WIDTH]) continue;
        seen[start / WIDTH][start % WIDTH] = true;
        found[count].x = (int16_t)(start % WIDTH), found[count++].y = (int16_t)(start / WIDTH);
        for (int32_t i = 0; i < count; i++)
            for (int32_t k = 0; k < 9; k++) {
                int32_t x = found[i].x + k % 3 - 1, y = found[i].y + k / 3 - 1;
                if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT || !p[y][x] || seen[y][x]) continue;
                seen[y][x] = true;
                found[count].x = (int16_t)x, found[count++].y = (int16_t)y;
            }
        for (int32_t i = 0; i < count && count < SPECK; i++) p[found[i].y][found[i].x] = 0;
    }
}

static void picture_between(const struct change *change, picture pictures[POSES], picture parts[POSES], picture result) {
    const double WIDEST = 16;           /* no part goes farther from the line between its joints */
    enum { FINE = 4, SHADES = 16, RAMPS = 256 / SHADES };       /* looks at so many places in each pixel, across and down */
    struct point j[JOINTS];
    joints_between(poses[change->from].joints, poses[change->to].joints, j);
    memset(result, 0, sizeof(picture));
    for (int32_t k = 0; k < PARTS; k++) {
        enum part part = change->bows ? order_bowing[k] : order[k];
        int32_t which = change->next & BIT(part) ? change->to : change->from;
        const struct point *own = poses[which].joints;
        bool stick = part != CHEST && part != BELLY;
        for (int32_t y = 0; y < HEIGHT; y++)
            for (int32_t x = 0; x < WIDTH; x++) {
                if (stick && from_line(pixel_middle(x, y), j[sticks[part].from], j[sticks[part].to]) > WIDEST) continue;
                int32_t counts[RAMPS] = {0}, sums[RAMPS] = {0}, covered = 0, best = 0;
                for (int32_t i = 0; i < FINE * FINE; i++) {
                    struct point p = {LEFT + x + (i % FINE + 0.5) / FINE, TOP + y + (i / FINE + 0.5) / FINE};
                    struct point at = place_in_part(p, part, j, own);
                    double u = floor(at.x - LEFT), v = floor(at.y - TOP);
                    if (!(u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) || parts[which][(int32_t)v][(int32_t)u] != part) continue;
                    uint8_t color = pictures[which][(int32_t)v][(int32_t)u];
                    covered++;
                    counts[color / SHADES]++;
                    sums[color / SHADES] += color % SHADES;
                }
                if (covered * 2 < FINE * FINE) continue;
                for (int32_t r = 1; r < RAMPS; r++)
                    if (counts[r] > counts[best]) best = r;
                int32_t color = best * SHADES + (sums[best] + counts[best] / 2) / counts[best];
                result[y][x] = (uint8_t)(color ? color : 1);
            }
    }
    close_gaps(result, j);
    remove_specks(result);
}

/* ---- when they are shown ------------------------------------------------------------------------------------ */

enum { FINISHERS = 2, MOST_TICKS = 200 };
static gptr sprites[SIDES];             /* CHANGES of them for each player, whose robots have colours of their own; made once and kept */
static struct {
    uint8_t move;                       /* 0 = none */
    int32_t ticks;                      /* the length of its script */
    uint8_t change[MOST_TICKS];         /* 1 more than the number of the picture to show at this tick, 0 = the pose itself */
} finishers[SIDES][FINISHERS];

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }

static bool are_the_poses(gptr m) {
    if (U8(m + 0x0A) != POSES) return false;
    for (uint32_t i = 0; i < POSES; i++) {
        gptr s = move_sprite(m, i);
        if (!U32(s + SPRITE_DATA) || I16(s + SPRITE_X) != poses[i].x || I16(s + SPRITE_Y) != poses[i].y ||
            I16(s + SPRITE_WIDTH) != poses[i].width || I16(s + SPRITE_HEIGHT) != poses[i].height) return false;
    }
    return true;
}

static void picture_read(gptr sprite, picture p) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t x = 0, y = 0;
    memset(p, 0, sizeof(picture));
    for (uint32_t at = 0; at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) x = (int32_t)n;
        if (code == ROW) y = (int32_t)n, x = 0;
        if (code != PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = I16(sprite + SPRITE_X) - LEFT + x + (int32_t)i, v = I16(sprite + SPRITE_Y) - TOP + y;
            if (u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) p[v][u] = U8(data + at + i);
        }
        at += n;
    }
}

static void make_sprites(gptr m, uint32_t side) {
    static picture pictures[POSES], parts[POSES], between;
    sprites[side] = mem_alloc(CHANGES * 0x10);
    if (!sprites[side]) return;
    for (uint32_t i = 0; i < POSES; i++) {
        picture_read(move_sprite(m, i), pictures[i]);
        parts_find(pictures[i], &poses[i], parts[i]);
    }
    for (uint32_t i = 0; i < CHANGES; i++) {
        gptr s = sprites[side] + i * 0x10;
        memset(mem + s, 0, 0x10);
        picture_between(&changes[i], pictures, parts, between);
        sprite_from_pixels(s, between[0], WIDTH, LEFT, TOP, WIDTH, HEIGHT);
    }
}

/* Find out from a script (letters for the poses, with a number of ticks behind each) when to show which picture: for a third of the
   shorter one of the two poses, but at least for a tick. */
static bool script_read(gptr m, uint8_t *change, int32_t *ticks) {
    enum { MOST = 40 };
    int32_t numbers[MOST], lengths[MOST], count = 0;
    for (const char *c = gstr(U32(m + MOVE_SCRIPT)); *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (count == MOST) return false;
        numbers[count] = *c - 'A';
        lengths[count++] = atoi(c + 1);
    }
    *ticks = 0;
    for (int32_t i = 0; i < count; i++) {
        int32_t shown = 0, which = 0;
        for (int32_t k = 0; k < (int32_t)CHANGES && i + 1 < count; k++)
            if (changes[k].from == numbers[i] && changes[k].to == numbers[i + 1]) which = k + 1;
        if (which && lengths[i] > 1) shown = ((lengths[i] < lengths[i + 1] ? lengths[i] : lengths[i + 1]) + 1) / 3;
        if (which && lengths[i] > 1 && !shown) shown = 1;
        for (int32_t k = 0; k < lengths[i]; k++) {
            if (*ticks == MOST_TICKS) return false;
            change[(*ticks)++] = (uint8_t)(k >= lengths[i] - shown ? which : 0);
        }
    }
    return true;
}

/* A robot has just been loaded. */
void poses_prepare(gptr har) {
    uint32_t side = har_side(har), count = 0;
    memset(finishers[side], 0, sizeof finishers[side]);
    if (!FIXED || I16(har + HAR_MODEL) != JAGUAR) return;
    for (uint32_t i = FIRST_ATTACK; i < MOVES && count < FINISHERS; i++) {
        gptr m = MOVE(har, i);
        if (move_category(m) != CAT_SCRAP && move_category(m) != CAT_DESTRUCTION) continue;
        if (!are_the_poses(m) || !script_read(m, finishers[side][count].change, &finishers[side][count].ticks)) continue;
        if (!sprites[side]) make_sprites(m, side);
        if (sprites[side]) finishers[side][count++].move = (uint8_t)i;
    }
}

/* What the window shows instead of the pose of the robot's move `m`; 0 = nothing else. */
gptr poses_picture(gptr har, gptr m) {
    uint32_t side = har_side(har);
    int32_t tick = I32(har + HAR_TICK);
    for (uint32_t i = 0; i < FINISHERS; i++) {
        uint32_t move = finishers[side][i].move;
        if (!move || m != MOVE(har, move) || tick < 0 || tick >= finishers[side][i].ticks) continue;
        uint32_t change = finishers[side][i].change[tick];
        if (change && changes[change - 1].from == (U16(m + MOVE_FLAGS) & 0x1F)) return sprites[side] + (change - 1) * 0x10;
    }
    return 0;
}

/* The picture number `i` of all that a player's robot has; 0 = there aren't so many. */
gptr poses_sprite(uint32_t side, uint32_t i) {
    return I16(U32(g_player1 + 4 * side) + HAR_MODEL) == JAGUAR && sprites[side] && i < CHANGES ? sprites[side] + i * 0x10 : 0;
}
