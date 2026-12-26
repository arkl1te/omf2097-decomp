/* Where the joints of the robot Shadow are in the poses of its walk, strong crouching punch, sweep and standing kick, for shadow_robot.c. The places are pixels from
 * the robot's own place, on its pictures in FIGHTR1.AF. */
#pragma once

enum { WALK, PUNCH, SWEEP, KICK, KINDS };     /* the moves */

/* The names stay with the parts when Shadow turns: the near arm is its right one, which is nearer to the viewer while it faces right, and the rear leg
   is the right one, too. */
enum joint {
    CROWN, NECK, CHEST_NEAR, CHEST_FAR, CHEST_END, BELLY, HIP, NEAR_PAD, NEAR_PAD_END, FAR_PAD, FAR_PAD_END,      /* the pads are on the shoulders */
    NEAR_SHOULDER, NEAR_ELBOW, NEAR_WRIST, NEAR_FINGERS, FAR_SHOULDER, FAR_ELBOW, FAR_WRIST, FAR_FINGERS,
    REAR_HIP, REAR_KNEE, REAR_ANKLE, REAR_HEEL, REAR_TOES, LEAD_HIP, LEAD_KNEE, LEAD_ANKLE, LEAD_HEEL, LEAD_TOES,
    JOINTS
};
enum part {
    HEAD, CHEST, WAIST, NEAR_SHOULDER_PAD, FAR_SHOULDER_PAD,
    NEAR_ARM, NEAR_FOREARM, NEAR_HAND, FAR_ARM, FAR_FOREARM, FAR_HAND,
    REAR_THIGH, REAR_SHIN, REAR_FOOT, LEAD_THIGH, LEAD_SHIN, LEAD_FOOT,
    PARTS
};
#define BIT(part) (1u << (part))
#define PADS (BIT(NEAR_SHOULDER_PAD) | BIT(FAR_SHOULDER_PAD))
#define FAR_ALL (BIT(FAR_ARM) | BIT(FAR_FOREARM) | BIT(FAR_HAND))
#define NEAR_ALL (BIT(NEAR_ARM) | BIT(NEAR_FOREARM) | BIT(NEAR_HAND))

enum { LIMB = PART_BLUE | PART_GRAY, PLATED = PART_ORANGE | PART_GRAY };
#define TRUNK [CHEST] = {3, {CHEST_NEAR, CHEST_FAR, CHEST_END}, 3, 0}, [WAIST] = {2, {BELLY, HIP}, 6, 0}
#define TRUNK_IN_ONE [CHEST] = {3, {CHEST_NEAR, CHEST_FAR, HIP}, 5, 0}, [WAIST] = {2, {BELLY, HIP}, 0, 0}
#define OTHER_PARTS \
    [HEAD] = {2, {NECK, CROWN}, 6, 0}, \
    [NEAR_SHOULDER_PAD] = {2, {NEAR_PAD, NEAR_PAD_END}, 3.5, PLATED}, [FAR_SHOULDER_PAD] = {2, {FAR_PAD, FAR_PAD_END}, 3.5, PLATED}, \
    [NEAR_ARM] = {2, {NEAR_SHOULDER, NEAR_ELBOW}, 3.5, LIMB}, [NEAR_FOREARM] = {2, {NEAR_ELBOW, NEAR_WRIST}, 3, 0}, \
    [NEAR_HAND] = {2, {NEAR_WRIST, NEAR_FINGERS}, 3, PLATED}, \
    [FAR_ARM] = {2, {FAR_SHOULDER, FAR_ELBOW}, 3.5, LIMB}, [FAR_FOREARM] = {2, {FAR_ELBOW, FAR_WRIST}, 3, 0}, \
    [FAR_HAND] = {2, {FAR_WRIST, FAR_FINGERS}, 3, PLATED}, \
    [REAR_THIGH] = {2, {REAR_HIP, REAR_KNEE}, 4, LIMB}, [REAR_SHIN] = {2, {REAR_KNEE, REAR_ANKLE}, 3, LIMB}, [REAR_FOOT] = {2, {REAR_HEEL, REAR_TOES}, 2, PART_ORANGE}, \
    [LEAD_THIGH] = {2, {LEAD_HIP, LEAD_KNEE}, 4, LIMB}, [LEAD_SHIN] = {2, {LEAD_KNEE, LEAD_ANKLE}, 3, LIMB}, [LEAD_FOOT] = {2, {LEAD_HEEL, LEAD_TOES}, 2, PART_ORANGE},
static const struct shape shapes[PARTS] = {TRUNK, OTHER_PARTS};
static const struct shape shapes_turning[PARTS] = {TRUNK_IN_ONE, OTHER_PARTS};          /* in the sweep chest and waist are one part */

/* What each joint hangs from and swings around, from the hip on. The legs go straight, as the feet stay on the ground. */
static const uint8_t chain[][2] = {
    {BELLY, HIP}, {CHEST_END, BELLY}, {CHEST_NEAR, CHEST_END}, {CHEST_FAR, CHEST_END}, {NECK, CHEST_END}, {CROWN, NECK},
    {NEAR_PAD, CHEST_END}, {NEAR_PAD_END, NEAR_PAD}, {NEAR_SHOULDER, CHEST_END}, {NEAR_ELBOW, NEAR_SHOULDER}, {NEAR_WRIST, NEAR_ELBOW}, {NEAR_FINGERS, NEAR_WRIST},
    {FAR_SHOULDER, CHEST_END}, {FAR_ELBOW, FAR_SHOULDER}, {FAR_WRIST, FAR_ELBOW}, {FAR_FINGERS, FAR_WRIST},
};
enum { CHAIN = sizeof chain / sizeof *chain };

/* The box that a picture has in the file, the joints, and a bit for each part that nothing is seen of. */
struct pose { int16_t x, y, width, height; struct point joints[JOINTS]; uint32_t hidden; };
#define NO_PAD {0, 0}, {0, 0}

enum { WALK_A, WALK_B, WALK_C, WALK_D, WALK_E, WALK_POSES };
static const struct pose walk_poses[WALK_POSES] = {
    [WALK_A] = {-43, -77, 84, 77, {
        {8, -76}, {5, -65}, {-6, -62}, {22, -62}, {8, -43}, {3, -43}, {7, -34}, {-14, -64}, {-9, -64}, NO_PAD,
        {-8, -58}, {-27, -49}, {-10, -48.5}, {-5, -48}, {20, -58}, {15, -41}, {30, -40}, {38, -40},
        {0, -32}, {-12, -17}, {-32, -8}, {-42, -8.5}, {-25, -1}, {12, -33}, {28, -20}, {16, -5}, {6, -3}, {26, -1}}, BIT(FAR_SHOULDER_PAD)},
    [WALK_B] = {-33, -80, 72, 83, {
        {8.5, -79}, {5, -67}, {-4, -64}, {21, -64}, {8.5, -45}, {3, -45}, {7, -36.5}, {-13, -66}, {-8, -66}, NO_PAD,
        {-6, -60}, {-25, -51}, {-8, -51}, {-2, -50}, {18, -60}, {14.5, -43}, {28, -43}, {36, -42.5},
        {0, -34}, {-3, -17}, {-22.5, -4.5}, {-32, -4.5}, {-14, 2}, {12, -35}, {27, -21.5}, {18, -5}, {8, -2.5}, {29, -2.5}}, BIT(FAR_SHOULDER_PAD)},
    [WALK_C] = {-25, -82, 61, 85, {
        {8.5, -81}, {5.5, -70}, {-1.5, -67}, {20, -67}, {9.5, -48}, {3, -48}, {6.5, -39}, {-12, -69}, {-7, -69}, NO_PAD,
        {-3, -63}, {-21.5, -53}, {-4, -53.5}, {2, -53}, {17, -63}, {13.5, -46}, {26, -45.5}, {34, -45},
        {4, -36}, {9, -19.5}, {-6, -2.5}, {-16, -.5}, {6, 2.5}, {13, -37}, {22, -21}, {14, -6}, {5, -2.5}, {26, -3.5}}, BIT(FAR_SHOULDER_PAD)},
    [WALK_D] = {-22, -79, 56, 81, {
        {8.5, -78}, {5.5, -67}, {1, -65}, {19, -65}, {10, -47}, {4, -47}, {6.5, -36.5}, {-10, -66}, {-5, -66}, NO_PAD,
        {-1, -60}, {-17.5, -51}, {0, -51.5}, {5, -51}, {16, -60}, {12.5, -44}, {23.5, -43}, {31, -43},
        {5, -32}, {9.5, -17}, {-3, -3}, {-12, -2}, {8, 1}, {11, -34}, {21, -20.5}, {9, -3}, {3, 0}, {23, 0}}, BIT(FAR_SHOULDER_PAD)},
    [WALK_E] = {-33, -77, 63, 80, {
        {8.5, -75.5}, {6, -65}, {3.5, -62}, {17.5, -62}, {10, -45}, {4.5, -45}, {6.5, -34}, {-7, -64}, {-2, -64}, NO_PAD,
        {1, -57}, {-13.5, -49}, {4.5, -48.5}, {9, -48}, {15, -58}, {12.5, -41}, {20.5, -40.5}, {28, -40.5},
        {1.5, -30}, {-6, -17.5}, {-23.5, -8.5}, {-33, -9}, {-15.5, -1.5}, {10, -31}, {21.5, -18.5}, {8, -3}, {-1, .5}, {21, 2.5}}, BIT(FAR_SHOULDER_PAD)},
};

/* Shadow turns its back to the viewer as it strikes with the near arm. The far one is drawn back behind its chest then. */
enum { PUNCH_A, PUNCH_B, PUNCH_C, PUNCH_D, PUNCH_POSES };
static const struct pose punch_poses[PUNCH_POSES] = {
    [PUNCH_A] = {-27, -58, 65, 60, {
        {16, -57}, {13, -45.5}, {4, -44}, {27, -43}, {8.5, -27}, {0, -30}, {4, -20}, {-4, -45}, {0, -45}, NO_PAD,
        {0, -38}, {-20, -36.5}, {-3, -33.5}, {1, -32}, {23, -39}, {15, -29.5}, {27, -30}, {34, -30},
        {-1, -19}, {-20, -17}, {-9, -4.5}, {-19.5, 1}, {0, -4}, {8, -19.5}, {32, -18.5}, {14.5, -5}, {5, -3}, {25.5, -1}}, BIT(FAR_SHOULDER_PAD)},
    [PUNCH_B] = {-21, -57, 57, 59, {
        {21, -56}, {17.5, -45}, {8, -43}, {25, -42}, {8, -27}, {-1, -33}, {3, -20.5}, {8, -46}, {13, -44}, NO_PAD,
        {12, -41}, {1.5, -40.5}, {22, -36.5}, {31, -36}, {22, -38}, {6, -31}, {15, -30}, {19, -29},
        {-1, -18.5}, {-15, -10}, {-10, -6}, {-18.5, 1}, {-3, -7.5}, {9, -19.5}, {30, -19}, {13, -6}, {4, -4}, {23.5, -2}},
        BIT(FAR_SHOULDER_PAD) | FAR_ALL | BIT(NEAR_ARM)},
    [PUNCH_C] = {-21, -56, 86, 58, {
        {24, -55}, {19, -46}, {17, -43}, {2, -41}, {8, -29}, {0, -31}, {3, -20}, NO_PAD, NO_PAD,
        {18, -39.5}, {32, -39.5}, {53, -39}, {62, -38.5}, {0, -37}, {-6, -33.5}, {-4, -34}, {-2, -34},
        {1, -19}, {-5, -3.5}, {-14, -7.5}, {-20, 1}, {-13.5, -14}, {8, -20.5}, {28, -20}, {12, -7}, {2.5, -5}, {21.5, -1.5}}, PADS | BIT(FAR_HAND)},
    [PUNCH_D] = {-24, -56, 105, 61, {
        {24.5, -55}, {18, -46}, {20, -43}, {3, -44}, {9, -31}, {3, -33}, {5, -19.5}, NO_PAD, NO_PAD,
        {24, -39.5}, {50, -39}, {69, -39}, {78, -38.5}, {0, -40}, {-13, -35.5}, {-10, -33}, {-8, -32},
        {4, -17}, {1, 0}, {-17, -8}, {-23.5, 1}, {-17.5, -14.5}, {12, -21}, {26, -21}, {12, -7}, {7, -5}, {18.5, -2.5}}, PADS | BIT(FAR_HAND)},
};

/* Shadow turns around once, away from the viewer first, and kicks with the rear leg. It stands on the other one. */
enum { SWEEP_A, SWEEP_B, SWEEP_C, SWEEP_D, SWEEP_E, SWEEP_F, SWEEP_G, SWEEP_POSES };

/* From SWEEP_A to SWEEP_B and from SWEEP_F to SWEEP_G Shadow turns by about 90 degrees. In between it is seen as in another pose, but mirrored: what is
   at x there is at `across` - x. */
static const struct mirrored { uint8_t from, pose; int32_t across; } mirrored[] = {{SWEEP_A, SWEEP_F, 30}, {SWEEP_F, SWEEP_A, 34}};
static const struct pose sweep_poses[SWEEP_POSES] = {
    [SWEEP_A] = {-24, -56, 65, 59, {
        {21, -55}, {17.5, -44}, {12, -42}, {29, -41}, {12, -29}, {3, -30}, {6, -18}, {3, -47}, {8, -46}, NO_PAD,
        {7, -40}, {-13, -35}, {-2, -27}, {4, -23}, {25, -38}, {18, -26}, {31, -26}, {37, -27},
        {0, -18}, {-10, -23}, {-14, -4.5}, {-23.5, 2.5}, {-6.5, -3.5}, {10, -18}, {31, -17}, {13.5, -3}, {4.5, 0}, {25, -1.5}}, BIT(FAR_SHOULDER_PAD)},
    [SWEEP_B] = {-8, -49, 64, 53, {
        {26, -48}, {24, -39}, {28, -38}, {7, -35}, {16, -22}, {12, -25}, {10, -18}, {35, -43}, {40, -43}, NO_PAD,
        {31, -38}, {41, -38}, {48, -24}, {51, -19}, {4, -28}, {-4, -23}, {0, -23}, {2, -22},
        {18, -17.5}, {43, -17}, {22, -12}, {21.5, -15}, {14, -10.5}, {9, -14}, {14, -12}, {9, -3}, {1, 3}, {14, -1.5}}, BIT(FAR_SHOULDER_PAD) | BIT(FAR_HAND)},
    [SWEEP_C] = {-16, -46, 97, 50, {
        {24, -45}, {22, -38}, {32, -37}, {9, -35}, {21, -21}, {21, -24}, {21, -17}, {39, -40}, {43, -40}, NO_PAD,
        {37, -35}, {57, -34}, {71, -27}, {78, -25}, {5, -32}, {-12, -24}, {-9, -23}, {-7, -22},
        {30, -14}, {51, -14}, {60, -10.5}, {61, -12}, {71.5, -5.5}, {10, -14}, {14, -11}, {10, -4}, {4.5, 3}, {13, 3}}, BIT(FAR_SHOULDER_PAD) | BIT(FAR_HAND)},
    [SWEEP_D] = {-25, -44, 129, 48, {
        {18, -43}, {18, -36}, {38, -35}, {10, -34}, {30, -21}, {30, -25}, {31, -16}, NO_PAD, {0, -36}, {5, -36},
        {39, -32}, {57, -30}, {73, -27.5}, {82, -27}, {4, -31}, {-14, -27}, {-15, -28.5}, {-22, -29},
        {38, -13}, {63, -10}, {85, -5}, {86, -5}, {102, -.5}, {24, -13}, {13, -17}, {14.5, -3.5}, {10.5, -.5}, {20.5, 2.5}}, BIT(NEAR_SHOULDER_PAD)},
    [SWEEP_E] = {-37, -48, 117, 52, {
        {5, -46}, {6, -39}, {26, -38}, {9, -36}, {27, -22}, {28, -26}, {30, -15}, NO_PAD, {-4, -37}, {2, -37},
        {29, -34.5}, {40.5, -32.5}, {48, -23.5}, {55, -21.5}, {3, -32}, {-6, -27}, {-24, -28.5}, {-32, -28.5},
        {37, -14.5}, {47, -14.5}, {65, -11.5}, {66, -12}, {79, -7.5}, {22, -15.5}, {6, -16}, {16, -3}, {8, .5}, {25, 3}}, BIT(NEAR_SHOULDER_PAD)},
    [SWEEP_F] = {-8, -51, 52, 54, {
        {-2, -50}, {2, -42}, {16, -39}, {4, -34}, {24, -26}, {25, -28}, {29, -17}, NO_PAD, NO_PAD,
        {16, -35}, {22, -28}, {15, -27}, {10, -26}, {11, -37}, {20, -28}, {5, -27}, {-2, -27.5},
        {30, -14}, {33, -14}, {35, -13}, {35, -14}, {43, -13}, {22, -16.5}, {0, -15.5}, {19, -2}, {7.5, 1}, {28.5, 2.5}},
        PADS | NEAR_ALL | BIT(REAR_THIGH) | BIT(REAR_SHIN)},
    [SWEEP_G] = {-24, -55, 81, 57, {
        {3, -54}, {3.5, -44}, {-12, -41}, {20, -42}, {9, -24}, {10, -25}, {10, -18}, NO_PAD, NO_PAD,
        {-9, -36}, {-16.5, -32.5}, {-18, -21.5}, {-19.5, -13}, {23, -38}, {38.5, -29.5}, {43, -30}, {54, -27},
        {5, -20}, {-14, -20}, {1.5, -8.5}, {-3.5, -4}, {8.5, -10.5}, {14, -18}, {18.5, -17}, {26, -3}, {22, 0}, {30.5, -1}}, PADS},
};

/* The rear leg comes forward with its shin folded back, turns to the viewer with the hip, and kicks. */
enum { KICK_A, KICK_B, KICK_C, KICK_D, KICK_POSES };
static const struct pose kick_poses[KICK_POSES] = {
    [KICK_A] = {-28, -78, 71, 77, {
        {13, -77}, {8, -66}, {3, -65}, {26, -62}, {15, -43}, {6, -46}, {10, -37}, {-7, -67}, {-2, -67}, NO_PAD,
        {0, -61}, {-16, -53}, {0, -52}, {5, -51}, {24, -58}, {19, -42}, {32, -40}, {40, -40},
        {7, -34}, {5.5, -19}, {-20, -14.5}, {-24, -21}, {-27, -3.5}, {16, -34}, {30, -20.5}, {19, -5}, {9, -3}, {30, -1.5}}, BIT(FAR_SHOULDER_PAD)},
    [KICK_B] = {-15, -80, 54, 79, {
        {17, -79}, {14, -67}, {12, -64}, {26, -62}, {17, -46}, {10, -48}, {12, -38}, {0, -70}, {7, -70}, NO_PAD,
        {9, -64}, {1, -58}, {21, -56}, {30, -56}, {24, -58}, {19, -46}, {28, -41}, {35, -41},
        {12, -35}, {28, -34}, {1, -28}, {1.5, -33}, {-15, -24}, {19, -31}, {32, -20.5}, {19, -5}, {10, -3}, {31, -1.5}}, BIT(FAR_SHOULDER_PAD) | BIT(FAR_ARM)},
    [KICK_C] = {5, -81, 50, 81, {
        {21, -79}, {20, -71}, {22, -61}, {11, -61}, {18, -50}, {16, -47}, {16, -39}, {9, -70}, {14, -73}, NO_PAD,
        {14, -67}, {21, -64}, {42, -59}, {51, -58}, {13, -58}, {9.5, -46}, {11, -44}, {13, -43},
        {18, -38}, {42, -36}, {37, -32}, {33.5, -33}, {42.5, -24}, {20, -34}, {31, -20}, {19, -5}, {10, -3}, {31, -.5}}, BIT(FAR_SHOULDER_PAD) | BIT(FAR_HAND)},
    [KICK_D] = {-5, -82, 91, 83, {
        {22, -80}, {21, -71}, {28, -62}, {16, -63}, {23, -52}, {20, -49}, {22, -40}, NO_PAD, NO_PAD,
        {24, -68}, {41, -64}, {61, -62}, {70, -60}, {14, -59}, {4, -51}, {0, -48}, {-4, -44},
        {24, -38}, {47, -33}, {69, -24.5}, {67.5, -19.5}, {85.5, -19.5}, {25, -34}, {31, -19.5}, {18, -5}, {9, -2}, {30, .5}}, PADS},
};

/* What the nearest joints would take for another part: a line on the picture, how far from it, and in which colours. */
static const struct claim { uint8_t kind, pose, part; struct point from, to; double width; uint8_t colors; } claims[] = {
    {WALK, WALK_C, REAR_THIGH, {8, -36}, {13.5, -16.5}, 2.5, PART_GRAY},
    {WALK, WALK_D, REAR_THIGH, {8, -28}, {13, -16}, 1.8, PART_GRAY},
    {PUNCH, PUNCH_B, NEAR_FOREARM, {2, -41}, {22, -36.5}, 2.4, PART_GRAY},              /* it is in front of the chest, with its spikes */
    {PUNCH, PUNCH_B, NEAR_FOREARM, {10, -41.5}, {3, -48.5}, 1.5, PART_ORANGE},
    {PUNCH, PUNCH_B, NEAR_FOREARM, {19, -33.5}, {10.5, -29}, 1.8, PART_ORANGE},
    {PUNCH, PUNCH_B, FAR_HAND, {16, -31}, {17.5, -27.5}, 1.8, PART_GRAY},
    {PUNCH, PUNCH_C, NEAR_ARM, {12, -27.5}, {25, -34.5}, 1.8, PART_ORANGE | PART_GRAY},     /* the edge of its sleeve */
    {PUNCH, PUNCH_D, NEAR_ARM, {12, -28}, {24, -32}, 1.8, PART_ORANGE | PART_GRAY},
    {PUNCH, PUNCH_D, NEAR_ARM, {31, -42.5}, {35, -42.5}, 1.2, PART_ORANGE | PART_GRAY},
    {KICK, KICK_B, REAR_THIGH, {12, -35.5}, {29, -35}, 4, PART_BLUE},
    {KICK, KICK_C, REAR_THIGH, {17, -37}, {34, -38}, 4, PART_BLUE},
    {KICK, KICK_D, REAR_THIGH, {24, -38}, {45, -35}, 4, PART_BLUE},
    {KICK, KICK_B, NEAR_FOREARM, {3, -58}, {21, -56.5}, 2.4, PART_GRAY},
    {KICK, KICK_B, NEAR_FOREARM, {9, -59.5}, {3.5, -66.5}, 1.8, PART_ORANGE},
    {KICK, KICK_C, NEAR_ARM, {14, -67}, {21, -64}, 3, PART_GRAY | PART_BLUE},
    {SWEEP, SWEEP_G, CHEST, {24, -33}, {24, -21}, 2, PART_ORANGE | PART_GRAY},          /* what hangs from its side */
    {SWEEP, SWEEP_G, CHEST, {24, -21}, {26.5, -15.5}, 2, PART_ORANGE | PART_GRAY},
};
