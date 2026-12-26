/* Smoother scrap and destruction moves for Jaguar, and a smoother overhead throw. Not part of the original.
 *
 * These moves go through a few poses that are far apart. When Jaguar is loaded, one picture is made between each pose and the next
 * one in the script, and shown at the end of the time of the first. So a move takes as long as before, and each of its own poses
 * comes at the same moment, with its sounds and with what it does to the opponent.
 *
 * The robot is made of stiff parts with joints between them. `poses` says where the joints are in each picture. From that follows
 * which part each pixel belongs to. In between, the joints are halfway, and each part is taken from one of the two pictures and laid
 * along them.
 *
 * The overhead throw is two moves: Jaguar turns over in the air, and where it touches the opponent the throw itself goes on from
 * another pose. That one is shown for two ticks, so the first of them is used for the way there. The opponent hangs from Jaguar's
 * hands and has only three pictures for it, so it is turned with them (struct hold).
 *
 * Only the window shows these pictures (draw_list_pose): the game finds out what touches a robot from the frame, so its frame keeps
 * the original's poses, and fights, recordings and network games don't change. */
#include <stdlib.h>

#include "flail.h"
#include "har.h"
#include "jaguar.h"
#include "katana.h"
#include "points.h"
#include "poses.h"
#include "shadow_robot.h"
#include "spin.h"
#include "turned.h"
#include "victory.h"
#include "votes.h"

enum { JAGUAR = 0, SIDES = 2 };                         /* HAR_MODEL */
enum { LEAP = 39, THROW = 22 };                         /* the two moves of the overhead throw */
enum { LEFT = PICTURE_LEFT, TOP = PICTURE_TOP, WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };

enum joint {
    CROWN, NECK, WAIST,
    SHOULDER_L, ELBOW_L, WRIST_L, FINGERS_L, SHOULDER_R, ELBOW_R, WRIST_R, FINGERS_R,       /* left and right on the picture */
    HIP_L, KNEE_L, ANKLE_L, TOES_L, HIP_R, KNEE_R, ANKLE_R, TOES_R,
    SPIKE_L, SPIKE_R,                                   /* the ends of those on the shoulders; {0, 0} = not seen */
    JOINTS
};
enum part { HEAD, CHEST, BELLY, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R, THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, PARTS };
#define BIT(part) (1u << (part))

/* The pictures of the scrap and destruction moves, which are the same in both: the box each has in the file, and its joints. */
enum { A, B, C, D, E, F, G, H, I, POSES };
struct pose {
    int16_t x, y, width, height;
    struct point joints[JOINTS];
    uint16_t hidden;                                    /* a bit for each part that nothing is seen of */
};
static const struct pose finisher_poses[POSES] = {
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

/* Those of the overhead throw. They are seen from the side: "left" is what is nearer, and "right" is behind it. */
static const struct pose throw_poses[POSES] = {
    [A] = {-47, -74, 83, 58, {
        {21, -70}, {12.5, -65.5}, {-3.8, -54.4},
        {3.8, -65.9}, {0, -51.5}, {16, -46.5}, {18.5, -45.5}, {14, -64}, {17, -50}, {31.3, -53.9}, {36, -56},
        {-12.2, -43.8}, {-14.7, -23.8}, {-39.1, -26.6}, {-46, -17.5}, {-10, -43}, {8.4, -34.8}, {-13, -27}, {-14, -26}}, BIT(HAND_L) | BIT(FOOT_R)},
    [B] = {-57, -66, 92, 39, {
        {25, -46}, {18, -52.5}, {-3.5, -54.6},
        {11.5, -56}, {2, -43}, {15.1, -30.9}, {17.5, -28.5}, {13, -51}, {14, -36.5}, {30.1, -31.4}, {35, -30},
        {-19.2, -55.9}, {-38, -42.7}, {-43.4, -62.4}, {-57, -66}, {-18, -54}, {-15.9, -37.4}, {-34, -47}, {-36, -48}}, BIT(FOOT_R)},
    [C] = {-39, -92, 52, 79, {
        {8.5, -32.5}, {7.5, -41}, {-4.2, -55.6},
        {6.5, -47}, {-6, -35}, {-2.5, -19.2}, {-2.5, -16}, {4, -44}, {-.2, -30.2}, {10.7, -17}, {12.5, -14.5},
        {-12.9, -66.6}, {-37.6, -66.4}, {-20.6, -80.2}, {-23.5, -92}, {-13, -62}, {-27.6, -53}, {-27, -68}, {-26, -70}}, BIT(FOOT_R)},
    [D] = {-32, -94, 37, 83, {
        {-1.5, -31.5}, {0, -40}, {-4.2, -56.6},
        {1.8, -45.5}, {-10.2, -33.2}, {-11, -17}, {-12, -13.5}, {-1, -43}, {-4.8, -30.2}, {-.6, -15.4}, {-.5, -12},
        {-7.4, -69.3}, {-30.5, -75.5}, {-7.9, -82.2}, {-5.5, -94}, {-9, -65}, {-27.5, -60.8}, {-23, -73}, {-22, -75}}, BIT(FOOT_R)},
    [E] = {-56, -88, 92, 56, {
        {-29, -52}, {-22, -50}, {-3.8, -57},
        {-13.5, -46.8}, {-32.5, -45.8}, {-51.1, -38.5}, {-56, -37.5}, {-17, -47}, {-27, -43}, {-44.1, -34.5}, {-48, -32.5},
        {8.5, -66.1}, {4.2, -86.6}, {23.4, -74.4}, {35, -81}, {5, -68}, {-9.5, -77.5}, {6, -81}, {8, -80}}, BIT(HEAD) | BIT(FOOT_R)},
    [F] = {-60, -80, 112, 30, {
        {-31, -62.5}, {-23, -60.5}, {-4.1, -57.3},
        {-19.5, -53.2}, {-36, -61}, {-54.5, -67.5}, {-59, -69.5}, {-20, -59}, {-35, -63}, {-53, -69}, {-58, -71},
        {12.8, -58.9}, {27.8, -74.6}, {37.7, -56.9}, {51, -58.5}, {9, -62}, {8.5, -77.2}, {27, -73}, {28, -72}},
        BIT(ARM_R) | BIT(FOREARM_R) | BIT(HAND_R) | BIT(FOOT_R)},
    [G] = {-40, -92, 93, 59, {
        {-22, -75}, {-17, -68}, {-3.6, -57.6},
        {-20.5, -58.8}, {-28.5, -72.7}, {-37, -87.5}, {-39.5, -91}, {-19, -66}, {-23.2, -74.8}, {-33, -87.5}, {-35, -90.5},
        {11.9, -52.3}, {36, -56}, {38.6, -36.6}, {52.5, -35.5}, {13, -58}, {19.7, -70.5}, {33, -57}, {34, -56}}, BIT(FOOT_R)},
    [H] = {-23, -100, 58, 88, {
        {-22, -77}, {-15, -71}, {-2.8, -56.8},
        {-17.5, -64.2}, {-12.5, -79.5}, {-6.5, -95.2}, {-5, -99.5}, {-4, -69}, {-3.5, -81}, {-.1, -95.1}, {1, -99},
        {6.7, -46.5}, {27.2, -35.9}, {21.3, -16.4}, {34, -12.5}, {9, -49}, {26, -58.5}, {30.4, -38.7}, {27, -32}}, BIT(FOOT_R)},
    [I] = {-25, -82, 67, 81, {
        {5, -81}, {3, -72}, {-1.6, -54.7},
        {-7.5, -68.2}, {10.5, -72.5}, {29.2, -77.9}, {34, -78.5}, {8, -65}, {21.8, -69.8}, {37.6, -74.6}, {41.5, -75},
        {-3.7, -41.9}, {-1.3, -22.5}, {-22.1, -11}, {-15.5, -3}, {0, -41}, {20.5, -40.3}, {7.4, -23.3}, {-1.5, -18}}},
};

/* What follows what in the two scripts. `next` has a bit for each part that is taken from the second picture, not the first. */
#define LEFT_ARM (BIT(ARM_L) | BIT(FOREARM_L) | BIT(HAND_L))
#define RIGHT_ARM (BIT(ARM_R) | BIT(FOREARM_R) | BIT(HAND_R))
#define LEFT_LEG (BIT(THIGH_L) | BIT(SHIN_L) | BIT(FOOT_L))
#define RIGHT_LEG (BIT(THIGH_R) | BIT(SHIN_R) | BIT(FOOT_R))
static const struct change { uint8_t from, to; uint16_t next; bool bows; /* the head is behind the chest */ } finisher_changes[] = {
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
#define TRUNK (BIT(HEAD) | BIT(CHEST) | BIT(BELLY))
#define EVERYTHING ((1u << PARTS) - 1)
static const struct change throw_changes[] = {
    {A, B, LEFT_ARM, false},
    {B, C, EVERYTHING & ~(BIT(HEAD) | BIT(ARM_R) | BIT(SHIN_R)), false},
    {C, D, EVERYTHING & ~(BIT(HEAD) | BIT(ARM_R)), false},
    {D, E, BIT(CHEST) | BIT(BELLY) | LEFT_ARM | LEFT_LEG | BIT(THIGH_R), false},
    {E, F, TRUNK | LEFT_ARM | LEFT_LEG | RIGHT_LEG, false},
    {F, G, EVERYTHING, false},
    {G, H, EVERYTHING & ~BIT(HEAD), false},
    {H, I, EVERYTHING & ~BIT(BELLY), false},
};

/* The two kinds of moves. A picture has a number: first those of the finishers, then those of the throw. */
enum { FINISHER_CHANGES = sizeof finisher_changes / sizeof *finisher_changes, THROW_CHANGES = sizeof throw_changes / sizeof *throw_changes,
       CHANGES = FINISHER_CHANGES + THROW_CHANGES };
static const struct kind {
    const struct pose *poses;
    const struct change *changes;
    int32_t count, first;               /* of the changes; the number of its first picture */
    bool from_side;
} finisher = {finisher_poses, finisher_changes, FINISHER_CHANGES, 0, false}, throw = {throw_poses, throw_changes, THROW_CHANGES, FINISHER_CHANGES, true};

typedef pose_picture picture;

/* ---- which part a pixel belongs to -------------------------------------------------------------------------- */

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
    [HEAD] = {NECK, CROWN, 4}, [CHEST] = {WAIST, NECK, 6.5}, [BELLY] = {WAIST, HIP_L, 4.5},     /* these from the side */
    [ARM_L] = {SHOULDER_L, ELBOW_L, 3.5}, [FOREARM_L] = {ELBOW_L, WRIST_L, 3}, [HAND_L] = {WRIST_L, FINGERS_L, 3},
    [ARM_R] = {SHOULDER_R, ELBOW_R, 3.5}, [FOREARM_R] = {ELBOW_R, WRIST_R, 3}, [HAND_R] = {WRIST_R, FINGERS_R, 3},
    [THIGH_L] = {HIP_L, KNEE_L, 4}, [SHIN_L] = {KNEE_L, ANKLE_L, 3}, [FOOT_L] = {ANKLE_L, TOES_L, 2.5},
    [THIGH_R] = {HIP_R, KNEE_R, 4}, [SHIN_R] = {KNEE_R, ANKLE_R, 3}, [FOOT_R] = {ANKLE_R, TOES_R, 2.5},
};

static double from_part(struct point p, const struct point *j, enum part part, bool from_side) {
    if (part == HEAD && !from_side) {
        struct point crown = j[CROWN], neck = j[NECK];
        if (neck.y - crown.y < 5) return 1e9;           /* not seen */
        return from_shape(p, (struct point[4]){{crown.x - 10, crown.y}, {crown.x + 10, crown.y}, {neck.x + 4, neck.y + 1}, {neck.x - 4, neck.y + 1}});
    }
    if (part == CHEST && !from_side) {
        struct point l = j[SHOULDER_L], r = j[SHOULDER_R], w = j[WAIST];
        double d = from_shape(p, (struct point[4]){{l.x + 3, l.y - 4}, {r.x - 3, r.y - 4}, {w.x + 9, w.y - 1}, {w.x - 9, w.y - 1}});
        if (j[SPIKE_L].x != 0) d = fmin(d, from_line(p, plus(l, (struct point){2, -2}), j[SPIKE_L]) - 1.5);
        if (j[SPIKE_R].x != 0) d = fmin(d, from_line(p, plus(r, (struct point){-2, -2}), j[SPIKE_R]) - 1.5);
        return d;
    }
    if (part == BELLY && !from_side) {
        struct point l = j[HIP_L], r = j[HIP_R], w = j[WAIST];
        return from_shape(p, (struct point[4]){{w.x - 8, w.y}, {w.x + 9, w.y}, {r.x + 4, r.y - 1}, {l.x - 4, l.y - 1}});
    }
    return from_line(p, j[sticks[part].from], j[sticks[part].to]) - sticks[part].width;
}

static struct point pixel_middle(int32_t x, int32_t y) { return (struct point){LEFT + x + 0.5, TOP + y + 0.5}; }

/* PARTS where there is nothing. */
static void parts_find(picture p, const struct pose *pose, bool from_side, picture parts) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            double nearest = 1e9;
            parts[y][x] = PARTS;
            for (enum part part = 0; part < PARTS && p[y][x]; part++) {
                if (pose->hidden & BIT(part)) continue;
                double d = from_part(pixel_middle(x, y), pose->joints, part, from_side);
                if (d < nearest) nearest = d, parts[y][x] = (uint8_t)part;
            }
        }
}

/* ---- the picture in between --------------------------------------------------------------------------------- */

static void joints_between(const struct point *a, const struct point *b, bool from_side, struct point *j) {
    /* From the side the whole robot turns, so everything swings around the waist: each joint, and the one it hangs from. */
    static const uint8_t chain[][2] = {
        {NECK, WAIST}, {CROWN, NECK}, {SHOULDER_L, WAIST}, {ELBOW_L, SHOULDER_L}, {WRIST_L, ELBOW_L}, {FINGERS_L, WRIST_L}, {SHOULDER_R, WAIST},
        {ELBOW_R, SHOULDER_R}, {WRIST_R, ELBOW_R}, {FINGERS_R, WRIST_R}, {HIP_L, WAIST}, {KNEE_L, HIP_L}, {ANKLE_L, KNEE_L}, {TOES_L, ANKLE_L},
        {HIP_R, WAIST}, {KNEE_R, HIP_R}, {ANKLE_R, KNEE_R}, {TOES_R, ANKLE_R}};
    for (int32_t i = 0; i < JOINTS; i++) j[i] = middle(a[i], b[i]);
    for (uint32_t i = 0; from_side && i < sizeof chain / sizeof *chain; i++) {
        int32_t to = chain[i][0], from = chain[i][1];
        j[to] = swing(j[from], minus(a[to], a[from]), minus(b[to], b[from]));
    }
    if (from_side) return;
    for (int32_t arm = SHOULDER_L; arm <= SHOULDER_R; arm += SHOULDER_R - SHOULDER_L)
        for (int32_t i = arm; i < arm + 3; i++) j[i + 1] = swing(j[i], minus(a[i + 1], a[i]), minus(b[i + 1], b[i]));
}

/* The place in a part's own picture (`own` joints) of what is seen at `p` in between (`j`). */
static struct point place_in_part(struct point p, enum part part, bool from_side, const struct point *j, const struct point *own) {
    if (!from_side && (part == CHEST || part == BELLY)) {               /* it can turn and bow, so three joints say where it is */
        int32_t l = part == CHEST ? SHOULDER_L : HIP_L, r = part == CHEST ? SHOULDER_R : HIP_R;
        const struct point here[3] = {j[l], j[r], j[WAIST]}, there[3] = {own[l], own[r], own[WAIST]};
        return place_by_corners(p, here, there);
    }
    int32_t from = sticks[part].from, to = sticks[part].to;
    return place_by_line(p, j[from], j[to], own[from], own[to]);
}

/* From the back to the front. */
static const uint8_t order[] = {THIGH_L, SHIN_L, FOOT_L, BELLY, THIGH_R, SHIN_R, FOOT_R, CHEST, HEAD, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R};
static const uint8_t order_bowing[] = {THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, BELLY, HEAD, CHEST, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R};
static const uint8_t order_side[] = {THIGH_R, SHIN_R, FOOT_R, ARM_R, FOREARM_R, HAND_R, BELLY, CHEST, HEAD, THIGH_L, SHIN_L, FOOT_L, ARM_L, FOREARM_L, HAND_L};

/* Whether there is something within `reach` pixels in one direction. */
bool picture_ends_at(picture p, int32_t x, int32_t y, int32_t dx, int32_t dy, int32_t reach) {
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
            bool across = picture_ends_at(old, x, y, -1, 0, 2) && picture_ends_at(old, x, y, 1, 0, 2);
            bool down = picture_ends_at(old, x, y, 0, -1, below_head ? 3 : 2) && picture_ends_at(old, x, y, 0, 1, below_head ? 3 : 2);
            if (old[y][x] || !down || !(across || below_head)) continue;
            for (int32_t reach = 1; !p[y][x]; reach++)  /* like what is nearest, below or beside it if possible */
                p[y][x] = picture_ends_at(old, x, y, 0, 1, reach) ? old[y + reach][x] : picture_ends_at(old, x, y, 1, 0, reach) ? old[y][x + reach] :
                          picture_ends_at(old, x, y, -1, 0, reach) ? old[y][x - reach] : picture_ends_at(old, x, y, 0, -1, reach) ? old[y - reach][x] : 0;
        }
}

/* Take away the specks that aren't connected with the robot. */
void picture_remove_specks(picture p) {
    enum { SPECK = 8 /* pixels */ };
    static _Thread_local bool seen[HEIGHT][WIDTH];
    static _Thread_local struct { int16_t x, y; } found[HEIGHT * WIDTH];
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

/* Most pixels are far from the part that is laid down. */
static bool part_is_near(picture parts, enum part part, struct point at) {
    enum { NEAR = 2 };
    double u = floor(at.x - LEFT), v = floor(at.y - TOP);
    if (!(u >= -NEAR && v >= -NEAR && u < WIDTH + NEAR && v < HEIGHT + NEAR)) return false;
    for (int32_t y = (int32_t)v - NEAR; y <= (int32_t)v + NEAR; y++)
        for (int32_t x = (int32_t)u - NEAR; x <= (int32_t)u + NEAR; x++)
            if (x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && parts[y][x] == part) return true;
    return false;
}

static void picture_between(const struct kind *kind, const struct change *change, picture pictures[POSES], picture parts[POSES], picture result) {
    const double WIDEST = 16;           /* no part goes farther from the line between its joints */
    const struct pose *poses = kind->poses;
    struct point j[JOINTS];
    joints_between(poses[change->from].joints, poses[change->to].joints, kind->from_side, j);
    memset(result, 0, sizeof(picture));
    for (int32_t k = 0; k < PARTS; k++) {
        enum part part = kind->from_side ? order_side[k] : change->bows ? order_bowing[k] : order[k];
        int32_t which = change->next & BIT(part) ? change->to : change->from;
        const struct point *own = poses[which].joints;
        bool stick = kind->from_side || (part != CHEST && part != BELLY);
        for (int32_t y = 0; y < HEIGHT; y++)
            for (int32_t x = 0; x < WIDTH; x++) {
                if (stick && from_line(pixel_middle(x, y), j[sticks[part].from], j[sticks[part].to]) > WIDEST) continue;
                if (!part_is_near(parts[which], part, place_in_part(pixel_middle(x, y), part, kind->from_side, j, own))) continue;
                struct votes votes = {0};
                for (int32_t i = 0; i < FINE * FINE; i++) {
                    struct point p = {LEFT + x + (i % FINE + 0.5) / FINE, TOP + y + (i / FINE + 0.5) / FINE};
                    struct point at = place_in_part(p, part, kind->from_side, j, own);
                    double u = floor(at.x - LEFT), v = floor(at.y - TOP);
                    if (!(u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) || parts[which][(int32_t)v][(int32_t)u] != part) continue;
                    vote(&votes, pictures[which][(int32_t)v][(int32_t)u]);
                }
                uint8_t color = votes_color(&votes);
                if (color) result[y][x] = color;
            }
    }
    close_gaps(result, j);
    picture_remove_specks(result);
}

/* ---- the opponent in the overhead throw --------------------------------------------------------------------- */

/* The pictures of STATE_HURT that the throw shows it with: it lies on its back, more and less, and stands upside down. */
enum { TILTED = 11, LYING = 12, UPRIGHT = 15 };
/* What the throw does with it. If the file says something else, only the original's poses are shown. */
#define THROW_VICTIM "ey+1x+58ubL2-ey-45x+60ubM2-fey-130x+35ubL2-rfey-55x-25oy-95ox+40ubP2-frvx-10y-5oy-60ubL2-arubM1-ubM200"

/* Its pictures in between, for a Jaguar that faces right: the opponent's own picture and where the game draws it, from Jaguar's
   place, and by how many degrees it turns, clockwise, around Jaguar's hands, while these go from where they are in one of its
   poses to halfway between two others. (With both the same they are in that pose.) */
enum { NEVER = -1 };
static const struct hold { uint8_t sprite; bool mirrored, flipped; int16_t x, y; double turn; uint8_t hands, from, to; int8_t tick; } holds[] = {
    {TILTED, true, false, -58, 1, -43, E, D, D, NEVER /* see shown_first */},
    {TILTED, true, false, -58, 1, -21.5, E, D, E, NEVER},
    {LYING, true, false, -60, -45, 23.5, F, F, G, 3},
    {TILTED, true, true, -35, -130, 21.5, G, G, H, 5},
    {UPRIGHT, false, true, -15, -150, 21.5, H, H, I, 7},
};
enum { HOLDS = sizeof holds / sizeof *holds };

static struct point hands_of(const struct point *j) { return middle(j[WRIST_L], j[WRIST_R]); }

static struct turning turning_of(const struct hold *h) {
    struct point j[JOINTS];
    joints_between(throw_poses[h->from].joints, throw_poses[h->to].joints, true, j);
    const struct view view = {h->mirrored, h->flipped, h->x, h->y};
    return (struct turning){view, view, h->turn, hands_of(throw_poses[h->hands].joints), hands_of(j)};
}

/* ---- when they are shown ------------------------------------------------------------------------------------ */

enum { MOST_MOVES = 4, MOST_TICKS = 200 };
static gptr sprites[SIDES];             /* CHANGES of them for each player, whose robots have colours of their own; made once and kept */
static gptr held[SIDES];                /* HOLDS of them, of the robot that the player has now */
static struct {
    uint8_t move;                       /* 0 = none */
    const struct kind *kind;
    int32_t ticks;                      /* the length of its script */
    uint8_t change[MOST_TICKS];         /* 1 more than the number of the picture to show at this tick, 0 = the pose itself */
} moves[SIDES][MOST_MOVES];
static bool throws[SIDES];              /* it is a Jaguar whose overhead throw is the one that is known here */
static bool wanted;                     /* see poses_wanted */
static bool there[SIDES];               /* see poses_there */

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }

static bool are_the_poses(gptr m, const struct pose *poses) {
    if (U8(m + 0x0A) != POSES) return false;
    for (uint32_t i = 0; i < POSES; i++) {
        gptr s = move_sprite(m, i);
        if (!U32(s + SPRITE_DATA) || I16(s + SPRITE_X) != poses[i].x || I16(s + SPRITE_Y) != poses[i].y ||
            I16(s + SPRITE_WIDTH) != poses[i].width || I16(s + SPRITE_HEIGHT) != poses[i].height) return false;
    }
    return true;
}

void picture_read(gptr sprite, picture p) {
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

/* Room for some sprites without pictures. */
static gptr sprites_new(uint32_t count) {
    gptr s = mem_alloc(count * 0x10);
    if (s) memset(mem + s, 0, count * 0x10);
    return s;
}

static void make_sprites(gptr m, uint32_t side, const struct kind *kind) {
    static picture pictures[POSES], parts[POSES], between;
    if (!sprites[side]) sprites[side] = sprites_new(CHANGES);
    if (!sprites[side] || U32(sprites[side] + (uint32_t)kind->first * 0x10 + SPRITE_DATA)) return;
    for (uint32_t i = 0; i < POSES; i++) {
        picture_read(move_sprite(m, i), pictures[i]);
        parts_find(pictures[i], &kind->poses[i], kind->from_side, parts[i]);
    }
    for (int32_t i = 0; i < kind->count; i++) {
        picture_between(kind, &kind->changes[i], pictures, parts, between);
        sprite_from_pixels(sprites[side] + (uint32_t)(kind->first + i) * 0x10, between[0], WIDTH, LEFT, TOP, WIDTH, HEIGHT);
    }
}

/* Any robot can be thrown. */
static void make_held(gptr har, uint32_t side) {
    gptr hurt = MOVE(har, STATE_HURT);
    if (!held[side]) held[side] = sprites_new(HOLDS);
    if (!held[side]) return;
    for (uint32_t i = 0; i < HOLDS; i++) {
        bool there = U8(hurt + 0x0A) > holds[i].sprite && U32(move_sprite(hurt, holds[i].sprite) + SPRITE_DATA);
        struct turning turning = turning_of(&holds[i]);
        if (there) turned_make(&turning, flail_without_chains(har, STATE_HURT, holds[i].sprite), held[side] + i * 0x10);
    }
}

/* Find out from a script (letters for the poses, with a number of ticks behind each) when to show which picture: for a third of the
   shorter one of the two poses, but at least for a tick. */
static bool script_read(gptr m, const struct kind *kind, uint8_t *change, int32_t *ticks) {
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
        for (int32_t k = 0; k < kind->count && i + 1 < count; k++)
            if (kind->changes[k].from == numbers[i] && kind->changes[k].to == numbers[i + 1]) which = kind->first + k + 1;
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
    victory_prepare(har);
    uint32_t side = har_side(har), count = 0;
    memset(moves[side], 0, sizeof moves[side]);
    throws[side] = there[side] = false;
    if (!FIXED) return;
    flail_prepare(har);
    make_held(har, side);
    spin_prepare(har);
    katana_prepare(har);
    jaguar_prepare(har);
    shadow_robot_prepare(har);
    if (I16(har + HAR_MODEL) != JAGUAR) return;
    for (uint32_t i = FIRST_ATTACK; i < MOVES && count < MOST_MOVES; i++) {
        gptr m = MOVE(har, i);
        bool finishes = move_category(m) == CAT_SCRAP || move_category(m) == CAT_DESTRUCTION;
        const struct kind *kind = finishes ? &finisher : &throw;
        if ((!finishes && i != LEAP && i != THROW) || !are_the_poses(m, kind->poses)) continue;
        if (!script_read(m, kind, moves[side][count].change, &moves[side][count].ticks)) continue;
        make_sprites(m, side, kind);
        if (!sprites[side]) continue;
        moves[side][count].kind = kind;
        moves[side][count++].move = (uint8_t)i;
        if (i == THROW) throws[side] = U32(m + MOVE_VICTIM) && !strcmp(gstr(U32(m + MOVE_VICTIM)), THROW_VICTIM);
    }
}

/* The first tick of the throw is on the way from the pose in which Jaguar has touched the opponent to that of the throw. From the
   ones before D it is as far to D as from there, so that is shown: 0. Else the picture between the two: 1. NEVER = neither. */
static int32_t shown_first(gptr har) {
    int32_t pose = U16(MOVE(har, LEAP) + MOVE_FLAGS) & 0x1F;
    if ((U8(MOVE(har, THROW) + MOVE_NEXT) & 0x7F) != LEAP || pose > D) return NEVER;
    return pose >= C;
}

static int32_t held_now[SIDES] = {NEVER, NEVER};         /* the picture of `holds` that each player's robot is shown with */

/* The thrower's opponent. */
static gptr held_picture(gptr har, gptr m) {
    gptr thrower = U32(har + HAR_OPPONENT);
    uint32_t side = har_side(har);
    int32_t tick = I32(har + HAR_TICK), which = NEVER;
    held_now[side] = NEVER;
    if (!thrower || !throws[side ^ 1] || !held[side] || U8(thrower + HAR_STATE) != THROW || U8(har + HAR_STATE) != STATE_HURT ||
        m != MOVE(har, STATE_HURT)) return 0;
    if (tick == 0) which = shown_first(thrower);
    for (int32_t i = 0; i < (int32_t)HOLDS && tick > 0; i++)
        if (holds[i].tick == tick) which = i;
    if (which == NEVER || holds[which].sprite != (U16(m + MOVE_FLAGS) & 0x1F)) return 0;
    gptr s = held[side] + (uint32_t)which * 0x10;
    if (U32(s + SPRITE_DATA)) held_now[side] = which;
    return U32(s + SPRITE_DATA) ? s : 0;
}

/* Where something of the robot's own picture is in the one that is shown now: elsewhere if it hangs from a thrower's hands. */
struct point poses_held_place(uint32_t side, struct point p) {
    if (jaguar_holds(side)) return jaguar_held_place(side, p);
    if (held_now[side] == NEVER) return p;
    struct turning turning = turning_of(&holds[held_now[side]]);
    return turned_place(&turning, p);
}

static gptr own_picture(gptr har, gptr m) {
    uint32_t side = har_side(har);
    int32_t tick = I32(har + HAR_TICK);
    if (throws[side] && m == MOVE(har, THROW) && tick == 0) {
        int32_t first = shown_first(har);
        if (first == NEVER) return 0;
        for (int32_t k = 0; k < THROW_CHANGES && first; k++)
            if (throw_changes[k].from == D) return sprites[side] + (uint32_t)(throw.first + k) * 0x10;
        return move_sprite(m, D);
    }
    for (uint32_t i = 0; i < MOST_MOVES; i++) {
        uint32_t move = moves[side][i].move;
        if (!move || m != MOVE(har, move) || tick < 0 || tick >= moves[side][i].ticks) continue;
        const struct kind *kind = moves[side][i].kind;
        int32_t change = moves[side][i].change[tick] - 1;
        if (change >= 0 && kind->changes[change - kind->first].from == (U16(m + MOVE_FLAGS) & 0x1F)) return sprites[side] + (uint32_t)change * 0x10;
    }
    return 0;
}

/* ---- what the window shows ----------------------------------------------------------------------------------- */

/* It is in the overhead throw. */
static bool overhead(gptr har) {
    uint32_t side = har_side(har);
    for (uint32_t i = 0; i < MOST_MOVES; i++)
        if (moves[side][i].kind == &throw && moves[side][i].move == U8(har + HAR_STATE)) return I32(har + HAR_TICK) < moves[side][i].ticks;
    return false;
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now; 0 = nothing else. */
gptr poses_picture(gptr har, gptr m) {
    gptr sprite = shadow_robot_picture(har, m);          /* first, as it also forgets the pictures of a move that is over */
    if (!sprite) sprite = own_picture(har, m);
    if (!sprite) sprite = held_picture(har, m);
    if (!sprite) sprite = jaguar_picture(har, m);
    if (!sprite) sprite = spin_picture(har, m);
    if (!sprite) sprite = katana_picture(har, m);
    bool held_or_other = sprite, held = held_now[har_side(har)] != NEVER || jaguar_holds(har_side(har));
    gptr victory = sprite ? 0 : victory_picture(har, m), flail = flail_picture(har, m, victory, held);
    if (!sprite) sprite = flail ? flail : victory;
    if (held_or_other && !held) flail_hidden(har_side(har));
    there[har_side(har)] = sprite || overhead(har) || spin_goes_on(har) || jaguar_goes_on(har) || shadow_robot_goes_on(har);
    if (there[har_side(har)]) wanted = true;
    return sprite;
}

/* Whether the frame that is drawn now has to be taken apart for such a picture. In the overhead throw every one is, also those that
   show only the game's own poses: put together again, the edges between rows of pixels are a little softer, and that must not
   change from frame to frame. The same goes for the moves in jaguar.c and shadow_robot.c. */
bool poses_wanted(void) {
    bool result = wanted;
    wanted = false;
    return result;
}

/* Whether the window shows a robot in another way than the game does, or could in this move. */
bool poses_there(void) { return there[0] || there[1] || flail_there(); }

/* The window can show several pictures of a robot one after the other while it waits for the next frame, each for as long: so many of them, 1 = only
   that of poses_picture. */
uint32_t poses_steps(uint32_t side) {
    uint32_t steps = jaguar_steps(side) + shadow_robot_steps(side);         /* a robot is only one of the two */
    return steps > 1 ? steps : flail_later(side) ? 2 : 1;
}
/* Those after the first one, which is number 0. */
gptr poses_later(uint32_t side, uint32_t step) {
    if (shadow_robot_steps(side) > 1) return shadow_robot_later(side, step);
    return jaguar_steps(side) > 1 ? jaguar_later(side, step) : flail_later(side);
}

/* They are drawn as they are, also when the script of the move asks for the game's own picture mirrored or upside down. */
bool poses_upright(uint32_t side) { return jaguar_upright(side); }

/* The picture number `i` of all that a player's robot has; 0 = there is none with this number. */
gptr poses_sprite(uint32_t side, uint32_t i) {
    enum { JAGUAR_FROM = OTHER_SPRITES - JAGUAR_SPRITES };
    _Static_assert((int)SHADOW_PICTURES <= (int)JAGUAR_PICTURES, "the numbers of Shadow's pictures");
    _Static_assert(CHANGES + HOLDS + SPIN_SPRITES + KATANA_SPRITES < JAGUAR_FROM, "the numbers of the pictures");
    if (i == CHANGES + HOLDS) return victory_sprite(side);
    if (i >= OTHER_SPRITES) return flail_sprite(side, i - OTHER_SPRITES);
    if (i >= JAGUAR_FROM) {             /* those of Shadow have the same numbers */
        gptr s = shadow_robot_sprite(side, i - JAGUAR_FROM);
        return s ? s : jaguar_sprite(side, i - JAGUAR_FROM);
    }
    if (i > CHANGES + HOLDS + SPIN_SPRITES) return katana_sprite(side, i - (CHANGES + HOLDS + SPIN_SPRITES + 1));
    if (i > CHANGES + HOLDS) return spin_sprite(side, i - (CHANGES + HOLDS + 1));
    if (i >= CHANGES) return held[side] && i < CHANGES + HOLDS ? held[side] + (i - CHANGES) * 0x10 : 0;
    return I16(U32(g_player1 + 4 * side) + HAR_MODEL) == JAGUAR && sprites[side] ? sprites[side] + i * 0x10 : 0;
}
