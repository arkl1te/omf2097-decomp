/* Where Jaguar's joints are in the poses of its suplex and its jump, for jaguar.c. The places are pixels from the robot's own place, on its pictures in
 * FIGHTR0.AF. */
#pragma once

/* "Left" and "right" are those of the picture. The near arm is Jaguar's right arm. */
enum joint {
    CROWN, NECK, CHEST_L, CHEST_R, CHEST_END, BELLY, HIP,
    NEAR_SHOULDER, NEAR_ELBOW, NEAR_WRIST, NEAR_FINGERS, FAR_SHOULDER, FAR_ELBOW, FAR_WRIST, FAR_FINGERS,
    HIP_L, KNEE_L, ANKLE_L, TOES_L, HIP_R, KNEE_R, ANKLE_R, TOES_R,
    SPIKE_L, SPIKE_L_TIP, SPIKE_R, SPIKE_R_TIP,         /* on the shoulders; {0, 0} = not seen */
    JOINTS
};
enum part {
    HEAD, CHEST, WAIST,
    NEAR_ARM, NEAR_FOREARM, NEAR_HAND, FAR_ARM, FAR_FOREARM, FAR_HAND,
    THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, LEFT_SPIKE, RIGHT_SPIKE,
    PARTS
};
#define BIT(part) (1u << (part))
#define SPIKES (BIT(LEFT_SPIKE) | BIT(RIGHT_SPIKE))

static const struct shape shapes[PARTS] = {
    [HEAD] = {2, {NECK, CROWN}, 6, 0}, [CHEST] = {3, {CHEST_L, CHEST_R, CHEST_END}, 3, 0}, [WAIST] = {2, {BELLY, HIP}, 6, 0},
    [NEAR_ARM] = {2, {NEAR_SHOULDER, NEAR_ELBOW}, 3.5, 0}, [NEAR_FOREARM] = {2, {NEAR_ELBOW, NEAR_WRIST}, 3, 0},
    [NEAR_HAND] = {2, {NEAR_WRIST, NEAR_FINGERS}, 3, 0},
    [FAR_ARM] = {2, {FAR_SHOULDER, FAR_ELBOW}, 3.5, 0}, [FAR_FOREARM] = {2, {FAR_ELBOW, FAR_WRIST}, 3, 0}, [FAR_HAND] = {2, {FAR_WRIST, FAR_FINGERS}, 3, 0},
    [THIGH_L] = {2, {HIP_L, KNEE_L}, 4, 0}, [SHIN_L] = {2, {KNEE_L, ANKLE_L}, 3, 0}, [FOOT_L] = {2, {ANKLE_L, TOES_L}, 2.5, 0},
    [THIGH_R] = {2, {HIP_R, KNEE_R}, 4, 0}, [SHIN_R] = {2, {KNEE_R, ANKLE_R}, 3, 0}, [FOOT_R] = {2, {ANKLE_R, TOES_R}, 2.5, 0},
    [LEFT_SPIKE] = {2, {SPIKE_L, SPIKE_L_TIP}, 1, 0}, [RIGHT_SPIKE] = {2, {SPIKE_R, SPIKE_R_TIP}, 1, 0},
};

/* What each joint hangs from and swings around, from the hip on. The legs come last: when the feet stay on the ground, they go straight. */
static const uint8_t chain[][2] = {
    {BELLY, HIP}, {CHEST_END, BELLY}, {CHEST_L, CHEST_END}, {CHEST_R, CHEST_END}, {NECK, CHEST_END}, {CROWN, NECK},
    {NEAR_SHOULDER, CHEST_END}, {NEAR_ELBOW, NEAR_SHOULDER}, {NEAR_WRIST, NEAR_ELBOW}, {NEAR_FINGERS, NEAR_WRIST},
    {FAR_SHOULDER, CHEST_END}, {FAR_ELBOW, FAR_SHOULDER}, {FAR_WRIST, FAR_ELBOW}, {FAR_FINGERS, FAR_WRIST},
    {SPIKE_L, CHEST_END}, {SPIKE_L_TIP, SPIKE_L}, {SPIKE_R, CHEST_END}, {SPIKE_R_TIP, SPIKE_R},
    {HIP_L, HIP}, {KNEE_L, HIP_L}, {ANKLE_L, KNEE_L}, {TOES_L, ANKLE_L}, {HIP_R, HIP}, {KNEE_R, HIP_R}, {ANKLE_R, KNEE_R}, {TOES_R, ANKLE_R},
};
enum { CHAIN = sizeof chain / sizeof *chain, LEGS_OF_CHAIN = 8 };

/* The number of a picture and the box that it has in the file, the joints, and a bit for each part that nothing is seen of. */
struct pose { uint8_t sprite; int16_t x, y, width, height; struct point joints[JOINTS]; uint32_t hidden; };

enum { SUPLEX_A, SUPLEX_B, SUPLEX_C, SUPLEX_D, SUPLEX_E, SUPLEX_POSES };
static const struct pose suplex_poses[SUPLEX_POSES] = {
    [SUPLEX_A] = {0, -19, -82, 64, 83, {
        {6, -80}, {4.5, -71.5}, {-4, -68}, {13, -67}, {3.5, -58}, {3.5, -54.5}, {4, -41.5},
        {-3, -66}, {12, -62}, {31, -55}, {34, -55}, {14, -66}, {22, -55}, {39.5, -54}, {44.5, -53.5},
        {2, -40}, {-6, -23.5}, {-16, -5}, {-4.5, 0}, {8, -40}, {13, -24}, {8.5, -4.5}, {20.5, -3},
        {0, 0}, {0, 0}, {14, -69}, {19.5, -74.5}}, BIT(LEFT_SPIKE)},
    [SUPLEX_B] = {1, -21, -78, 53, 78, {
        {-16.5, -74.5}, {-10.5, -68}, {-15, -65}, {-1, -68}, {0, -58}, {2, -54.5}, {6, -42},
        {-15, -64}, {-3.5, -65}, {17, -66.5}, {20.5, -66.5}, {1, -66}, {16, -59}, {28, -68.5}, {31.5, -70.5},
        {3, -40}, {-4, -23.5}, {-11.5, -4.5}, {.5, -.5}, {9.5, -39}, {14, -23.5}, {8, -4.5}, {19.5, -2.5},
        {0, 0}, {0, 0}, {0, -70}, {-.5, -77}}, BIT(LEFT_SPIKE)},
    [SUPLEX_C] = {2, -35, -81, 57, 82, {
        {-31, -54}, {-21.5, -53.5}, {-20, -49}, {-16, -56}, {-5, -51}, {0, -50.5}, {8, -40.5},
        {-19, -51}, {-15, -56}, {-10.5, -67.5}, {-7, -69.5}, {-9, -56}, {4, -62.5}, {-.5, -77.5}, {-1, -81},
        {5, -38.5}, {1, -20.5}, {-12, -3}, {.5, 0}, {11, -38}, {17.5, -22.5}, {8.5, -4.5}, {21.5, -2.5}}, SPIKES},
    [SUPLEX_D] = {3, -42, -65, 65, 67, {
        {-30.5, -31}, {-23, -35}, {-19, -35}, {-16, -44}, {-8, -41}, {-4.5, -44.5}, {8.5, -38},
        {-19, -37}, {-20.5, -42.5}, {-37, -51}, {-42, -51.5}, {-12.5, -45}, {-11.5, -56}, {-29, -61.5}, {-33.5, -63.5},
        {7, -36}, {5.5, -17.5}, {-13, -3.5}, {-1.5, 1}, {13, -37}, {20.5, -22}, {10.5, -5}, {22.5, -3}}, SPIKES},
    [SUPLEX_E] = {4, -44, -47, 69, 48, {
        {-22.5, -18}, {-16, -23}, {-13, -26}, {-15, -36}, {-8, -36}, {-5.5, -39.5}, {8.5, -35.5},
        {-18, -28}, {-23.5, -31.5}, {-39.5, -30}, {-44, -29}, {-14.5, -37}, {-20, -46}, {-36, -39.5}, {-41, -38.5},
        {9, -33.5}, {8.5, -15.5}, {-12.5, -5.5}, {-1, .5}, {14, -35}, {22.5, -22}, {11, -5}, {23.5, -4}}, SPIKES},
};

/* The jump, which turns over once. It is seen from the side, "left" is the near leg. The script also shows FLIP_E to FLIP_H turned by 180 degrees. */
enum { FLIP_A, FLIP_B, FLIP_C, FLIP_D, FLIP_E, FLIP_F, FLIP_G, FLIP_H, FLIP_TURNED_E, FLIP_TURNED_F, FLIP_TURNED_G, FLIP_TURNED_H, FLIP_POSES };
enum { FLIP_ORIGINALS = FLIP_TURNED_E };
#define FAR_BEHIND (BIT(FAR_ARM) | BIT(FAR_FOREARM) | SPIKES)
static const struct pose flip_poses[FLIP_ORIGINALS] = {
    [FLIP_A] = {0, -22, -32, 44, 83, {
        {-3, -31}, {-3, -23}, {-10, -18}, {6, -20}, {-2, -7}, {-2, -4}, {-1, 8},
        {-10.5, -18}, {-19.5, -4}, {-2, -11.5}, {1, -12}, {6, -16}, {4.5, -2}, {17.5, -8.5}, {21, -9},
        {-3, 9}, {-4, 27.5}, {-13.5, 46.5}, {-7, 49}, {3, 8}, {17.5, 20}, {10, 38.5}, {17, 48},
        {-6, -21}, {-6.5, -30}, {7, -20}, {10.5, -27}}, 0},
    [FLIP_B] = {1, -18, -32, 43, 84, {
        {-1, -31}, {-.5, -22.5}, {-10, -18}, {11, -19}, {-1, -6}, {-1, -4}, {-2, 8},
        {-10, -17.5}, {-15.5, -2.5}, {3, -3.5}, {7, -3}, {10, -15}, {13.5, -2.5}, {21, -14}, {23.5, -16},
        {-1, 9}, {4, 27.5}, {-15, 41.5}, {-10, 49}, {3, 8.5}, {23, 6.5}, {13, 24.5}, {4.5, 33},
        {-5, -20}, {-6.5, -27.5}, {11, -19}, {16, -26}}, 0},
    [FLIP_C] = {2, -11, -30, 36, 80, {
        {6, -29}, {3.5, -21}, {-6, -17}, {11, -14}, {-3, -3}, {-4.5, -2}, {-4.5, 7},
        {-6, -17}, {-8, -4}, {15.5, -10.5}, {18, -13}, {11, -14}, {15.5, -2}, {20.5, -17}, {23, -19},
        {-4, 9}, {14, 22}, {0, 38}, {1.5, 48.5}, {1, 6}, {18, 2}, {7, 22.5}, {-1, 28},
        {-3, -17}, {-4, -19}, {10, -16}, {17, -21.5}}, BIT(LEFT_SPIKE)},
    [FLIP_D] = {3, -13, -27, 38, 73, {
        {10, -26}, {4.5, -19.5}, {-7, -10}, {4, -19}, {-6, -4}, {-7, -2}, {-5.5, 8},
        {-3, -15.5}, {8, -1.5}, {18.5, -17.5}, {19, -21}, {5, -14}, {12, -6}, {20, -15}, {24, -13},
        {-2, 10}, {17.5, 16.5}, {7, 34}, {7, 43}, {-1, 6}, {14.5, .5}, {5.5, 18.5}, {-3, 27.5},
        {-3, -14}, {-3, -16}, {4, -17}, {6, -19}}, FAR_BEHIND},
    [FLIP_E] = {4, -16, -25, 41, 61, {
        {15, -18}, {6, -16}, {-9, -8}, {4, -17}, {-7, -2}, {-10, -3}, {-7, 9},
        {0, -11.5}, {18, -4.5}, {20, -20.5}, {24, -20.5}, {4, -14}, {14, -6}, {13, -20}, {13, -23.5},
        {-3, 8}, {16, 5.5}, {12.5, 25}, {9.5, 35.5}, {-4, 3}, {8, -2.5}, {1, 16}, {-5, 25},
        {-4, -11}, {-4, -13}, {4, -16}, {6, -18}}, FAR_BEHIND},
    [FLIP_F] = {5, -24, -15, 63, 42, {
        {29, -3}, {21, -8}, {3, -13}, {18, -11}, {1, -7}, {-1, -10}, {-11, 0},
        {12.5, -8.5}, {21, 6.5}, {34.5, -6.5}, {38, -6}, {14, -6}, {24, 3}, {28, -9.5}, {31, -12},
        {-7, 1}, {10.5, 9}, {-8, 21.5}, {-20, 26}, {-6, -2}, {10, -2}, {-10, 8.5}, {-22.5, 11},
        {5, -12}, {6, -14}, {16, -11}, {18, -13}}, FAR_BEHIND},
    [FLIP_G] = {6, -32, -16, 71, 34, {
        {28, 11}, {24, 4}, {14, -9}, {24, 0}, {7, -8}, {10, -12}, {-6, -7},
        {17.5, -.5}, {14, 15.5}, {34, 12}, {38, 11.5}, {19, 1}, {18, 12}, {31, 6.5}, {35, 5.5},
        {-4, -4}, {5, 9}, {-18.5, 8.5}, {-31, 5.5}, {0, -5}, {8, 3}, {-10.5, -1.5}, {-23, -6},
        {15, -8}, {17, -9}, {23, -1}, {25, 0}}, FAR_BEHIND},
    [FLIP_H] = {7, -24, -21, 49, 51, {
        {11, 22}, {15.5, 15.5}, {22, 1}, {20, 14}, {16, -2}, {20.5, -3}, {7, -11},
        {15.5, 8.5}, {-1, 17}, {15.5, 27}, {20, 29.5}, {17, 9}, {4, 15}, {19, 21.5}, {23, 23},
        {4, -8}, {-1.5, 8}, {-17.5, -7}, {-22.5, -16}, {9, -6}, {8, 6}, {-2, -10}, {-6, -20},
        {21, 3}, {23, 4}, {20, 12}, {21, 14}}, FAR_BEHIND},
};

/* The way of the jump, by the ticks of its script, which are really how fast Jaguar rises or falls (draw_jumping in animate.c). The script stays in
   FLIP_A for 120 of them, in FLIP_B for 20 and in the others for 10, and leaves out FLIP_H the right way up, so that it turns by 95 degrees at once there. Here each pose is in the
   middle of its time, or a little beside it, so that Jaguar turns evenly. */
static const struct { double at; uint8_t pose; } flip_way[] = {
    {115, FLIP_A}, {130, FLIP_B}, {145, FLIP_C}, {155, FLIP_D}, {161, FLIP_E}, {170, FLIP_F}, {178, FLIP_G}, {188, FLIP_H},
    {198, FLIP_TURNED_E}, {208, FLIP_TURNED_F}, {216, FLIP_TURNED_G}, {225, FLIP_TURNED_H}, {235, FLIP_D}, {245, FLIP_C}, {260, FLIP_B}, {275, FLIP_A},
};
enum { FLIP_KEYS = sizeof flip_way / sizeof *flip_way, FIRST_TURNING = 3, LAST_TURNING = 12 /* those with FLIP_D */ };

/* From the back to the front. */
static const uint8_t in_order[PARTS] = {
    THIGH_R, SHIN_R, FOOT_R, THIGH_L, SHIN_L, FOOT_L, WAIST, FAR_ARM, FAR_FOREARM, FAR_HAND, LEFT_SPIKE, RIGHT_SPIKE, HEAD, CHEST,
    NEAR_ARM, NEAR_FOREARM, NEAR_HAND};
