/* Where Katana's joints are in the twelve poses of its scrap and destruction moves, and its parts, for katana.c. The places are pixels
 * from the robot's own place, on its pictures in FIGHTR5.AF. Left and right are those of the picture. {0, 0} = can't be seen:
 * it moves along with the neck. */
#pragma once

enum joint {
    CROWN, NECK, CHEST_L, CHEST_R, CHEST_LOW, BELLY, BELT, HIP_L, HIP_R,
    SHOULDER_L, ELBOW_L, WRIST_L, SWORD_L, TIP_L, GUARD_L,      /* the sword's two ends, and the spike in its middle */
    SHOULDER_R, ELBOW_R, WRIST_R, SWORD_R, TIP_R, GUARD_R,
    PAD_L, INNER_L, PAD_R, INNER_R,                     /* the pads on the shoulders */
    COLLAR_L, THROAT_L, COLLAR_R, THROAT_R,
    FLAP_L, HEM_L, FLAP_R, HEM_R,                       /* what hangs below the shoulders */
    THIGH_L, KNEE_L, ANKLE_L, TOE_L, HEEL_L, THIGH_R, KNEE_R, ANKLE_R, TOE_R, HEEL_R,
    JOINTS
};

enum part {
    HEAD, CHEST, WAIST, HIPS, ARM_L, FOREARM_L, BLADE_L, ARM_R, FOREARM_R, BLADE_R, SHOULDER_PAD_L, SHOULDER_PAD_R, COLLAR_LEFT, COLLAR_RIGHT,
    FLAP_LEFT, FLAP_RIGHT, LEG_L, SHIN_L, FOOT_L, LEG_R, SHIN_R, FOOT_R, PARTS
};
#define BIT(part) (1u << (part))

static const struct shape shapes[PARTS] = {
    [HEAD] = {2, {CROWN, NECK}, 7},
    [CHEST] = {3, {CHEST_L, CHEST_R, CHEST_LOW}, 3, PART_BLUE | PART_GRAY},
    [WAIST] = {2, {BELLY, BELT}, 5, PART_BLUE | PART_GRAY}, [HIPS] = {2, {HIP_L, HIP_R}, 4, PART_BLUE},
    [ARM_L] = {2, {SHOULDER_L, ELBOW_L}, 4, PART_GRAY}, [FOREARM_L] = {2, {ELBOW_L, WRIST_L}, 2.5, PART_ORANGE | PART_GRAY},
    [BLADE_L] = {2, {SWORD_L, TIP_L, GUARD_L}, 3.5, PART_ORANGE},
    [ARM_R] = {2, {SHOULDER_R, ELBOW_R}, 4, PART_GRAY}, [FOREARM_R] = {2, {ELBOW_R, WRIST_R}, 2.5, PART_ORANGE | PART_GRAY},
    [BLADE_R] = {2, {SWORD_R, TIP_R, GUARD_R}, 3.5, PART_ORANGE},
    [SHOULDER_PAD_L] = {2, {PAD_L, INNER_L}, 2.5, PART_ORANGE}, [SHOULDER_PAD_R] = {2, {PAD_R, INNER_R}, 2.5, PART_ORANGE},
    [COLLAR_LEFT] = {2, {COLLAR_L, THROAT_L}, 1, PART_ORANGE}, [COLLAR_RIGHT] = {2, {COLLAR_R, THROAT_R}, 1, PART_ORANGE},
    [FLAP_LEFT] = {2, {FLAP_L, HEM_L}, 2, PART_ORANGE}, [FLAP_RIGHT] = {2, {FLAP_R, HEM_R}, 1.5, PART_ORANGE},
    [LEG_L] = {2, {THIGH_L, KNEE_L}, 6, PART_GRAY}, [SHIN_L] = {2, {KNEE_L, ANKLE_L}, 4, PART_ORANGE}, [FOOT_L] = {2, {TOE_L, HEEL_L}, 2, PART_GRAY},
    [LEG_R] = {2, {THIGH_R, KNEE_R}, 6, PART_GRAY}, [SHIN_R] = {2, {KNEE_R, ANKLE_R}, 4, PART_ORANGE}, [FOOT_R] = {2, {TOE_R, HEEL_R}, 2, PART_GRAY},
};

/* These are hidden behind the body in some poses, and only come out in the next one. */
#define COMES_OUT (BIT(SHOULDER_PAD_L) | BIT(SHOULDER_PAD_R) | BIT(COLLAR_LEFT) | BIT(COLLAR_RIGHT) | BIT(FLAP_LEFT) | BIT(FLAP_RIGHT))

/* From the back to the front, as a rule, and with the right arm behind the body. */
static const uint8_t in_order[PARTS] = {
    FOOT_R, SHIN_R, LEG_R, FOOT_L, SHIN_L, LEG_L, FLAP_LEFT, FLAP_RIGHT, WAIST, HIPS, CHEST, COLLAR_LEFT, COLLAR_RIGHT, HEAD,
    ARM_R, SHOULDER_PAD_R, FOREARM_R, BLADE_R, ARM_L, SHOULDER_PAD_L, FOREARM_L, BLADE_L};
static const uint8_t in_order_behind[PARTS] = {
    ARM_R, SHOULDER_PAD_R, FOREARM_R, BLADE_R, FOOT_R, SHIN_R, LEG_R, FOOT_L, SHIN_L, LEG_L, FLAP_LEFT, FLAP_RIGHT, WAIST, HIPS, CHEST,
    COLLAR_LEFT, COLLAR_RIGHT, HEAD, ARM_L, SHOULDER_PAD_L, FOREARM_L, BLADE_L};

/* The trail that a sword has left on a picture: lines, from where it began. */
enum { TRAILS = 4, CORNERS = 8 };
struct trail { double width; uint8_t count; struct point corners[CORNERS]; };

enum pose_number { A, B, C, D, E, F, G, H, I, J, K, L, POSES };
struct pose {
    int16_t x, y, width, height;                        /* of its picture in the file */
    struct point joints[JOINTS];
    uint32_t hidden;                                    /* a bit for each part that nothing is seen of */
    struct trail trails[TRAILS];
};
static const struct pose poses[POSES] = {
    [A] = {-26, -45, 89, 48, {
        {54, -40}, {43, -40}, {28, -39}, {41, -41}, {30, -33}, {24, -37}, {9, -38}, {-2, -39}, {5, -37},
        {34, -37}, {34, -23}, {34, -9}, {5, -9}, {62, -10}, {34, -3}, {40, -36}, {39, -23}, {38, -10}, {11, -7}, {62, -16}, {38, -3},
        {30, -41}, {37, -41}, {0, 0}, {0, 0}, {20, -39}, {28, -40}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
        {-1, -34}, {-3, -13}, {-19, -3}, {-25, 0}, {-13, 0}, {9, -34}, {23, -18}, {13, -3}, {7, 0}, {18, 0}},
        BIT(SHOULDER_PAD_R) | BIT(COLLAR_RIGHT) | BIT(FLAP_LEFT) | BIT(FLAP_RIGHT)},
    [B] = {-31, -70, 92, 75, {
        {31, -67}, {26, -58}, {17, -56}, {31, -54}, {24, -47}, {16, -47}, {7, -39}, {-4, -37}, {4, -32},
        {14, -57}, {22, -47}, {32, -34}, {9, -20}, {53, -51}, {38, -35}, {32, -53}, {38, -39}, {46, -31}, {29, -13}, {60, -48}, {53, -28},
        {7, -61}, {14, -62}, {38, -53}, {32, -56}, {17, -59}, {22, -56}, {27, -56}, {31, -55}, {11, -53}, {7, -47}, {0, 0}, {0, 0},
        {-4, -34}, {-7, -13}, {-24, 0}, {-30, 2}, {-19, 2}, {8, -31}, {19, -14}, {9, 0}, {2, 2}, {13, 2}}, BIT(FLAP_RIGHT)},
    [C] = {-32, -82, 82, 83, {
        {1, -77}, {3, -69}, {-3, -65}, {17, -65}, {6, -56}, {5, -53}, {5, -43}, {0, -39}, {11, -37},
        {-12, -66}, {-1, -58}, {16, -57}, {13, -36}, {18, -80}, {25, -56}, {21, -64}, {31, -58}, {42, -59}, {43, -40}, {41, -77}, {49, -62},
        {-21, -67}, {-13, -70}, {25, -72}, {20, -69}, {-6, -70}, {-2, -68}, {11, -68}, {6, -68}, {-6, -57}, {-3, -52}, {0, 0}, {0, 0},
        {-2, -35}, {-7, -16}, {-22, -4}, {-31, -1}, {-19, -1}, {15, -35}, {24, -18}, {13, -3}, {5, -1}, {17, -1}}, BIT(FLAP_RIGHT)},
    [D] = {-37, -79, 91, 82, {
        {-1, -74}, {0, -66}, {-10, -62}, {17, -63}, {4, -51}, {4, -50}, {5, -41}, {-3, -37}, {11, -36},
        {-19, -61}, {-20, -49}, {-7, -44}, {-21, -23}, {4, -63}, {0, -42}, {20, -63}, {31, -56}, {43, -57}, {53, -38}, {32, -76}, {48, -61},
        {-25, -65}, {-14, -67}, {27, -69}, {15, -66}, {-12, -66}, {-5, -65}, {11, -65}, {4, -65}, {-14, -58}, {-7, -49}, {12, -55}, {10, -50},
        {-4, -33}, {-11, -15}, {-28, -3}, {-36, 0}, {-25, 0}, {14, -33}, {27, -18}, {16, -2}, {9, 0}, {20, 0}}, 0},
    [E] = {-55, -74, 115, 78, {
        {-7, -71}, {-3, -62}, {-15, -58}, {12, -61}, {0, -51}, {0, -49}, {1, -37}, {-7, -34}, {10, -36},
        {-28, -57}, {-37, -50}, {-36, -40}, {-55, -27}, {-16, -54}, {-33, -34}, {21, -60}, {30, -53}, {37, -56}, {59, -41}, {18, -70}, {40, -58},
        {-33, -60}, {-22, -61}, {24, -64}, {16, -64}, {-16, -61}, {-9, -61}, {10, -63}, {2, -63}, {-16, -54}, {-10, -45}, {14, -56}, {9, -47},
        {-7, -31}, {-15, -12}, {-34, -2}, {-41, 1}, {-31, 2}, {13, -31}, {28, -18}, {20, -1}, {14, 1}, {25, 1}}, 0},
    [F] = {-56, -76, 97, 80, {
        {-5, -70}, {-2, -62}, {-11, -58}, {13, -60}, {3, -50}, {3, -48}, {3, -37}, {-6, -34}, {9, -34},
        {-24, -59}, {-26, -50}, {-26, -43}, {-51, -31}, {-4, -53}, {-24, -39}, {16, -59}, {19, -51}, {31, -49}, {38, -33}, {24, -66}, {40, -49},
        {-25, -62}, {-19, -62}, {23, -59}, {13, -63}, {-12, -62}, {-7, -62}, {9, -62}, {2, -62}, {-15, -54}, {-9, -46}, {9, -51}, {7, -46},
        {-5, -31}, {-14, -13}, {-36, -3}, {-43, 0}, {-32, 2}, {12, -32}, {29, -19}, {21, -2}, {16, 0}, {26, 0}}, 0,
        {{1, 3, {{-56, -43}, {-54, -36}, {-50, -33}}}, {1, 2, {{-40, -47}, {-36, -41}}}, {1, 2, {{-19, -53}, {-17, -49}}}}},
    [G] = {-41, -82, 72, 84, {
        {-5, -71}, {-3, -64}, {-4, -57}, {8, -57}, {3, -50}, {2, -47}, {2, -38}, {-2, -36}, {6, -31},
        {-10, -60}, {3, -60}, {13, -67}, {13, -50}, {15, -81}, {22, -71}, {9, -56}, {9, -49}, {10, -43}, {5, -38}, {19, -54}, {8, -39},
        {-16, -61}, {-13, -65}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {-8, -55}, {-5, -47}, {0, 0}, {0, 0},
        {-5, -31}, {-12, -13}, {-33, -4}, {-40, -2}, {-29, 1}, {10, -31}, {27, -20}, {21, -3}, {15, 0}, {25, 0}},
        BIT(SHOULDER_PAD_R) | BIT(COLLAR_LEFT) | BIT(COLLAR_RIGHT) | BIT(FLAP_RIGHT) | BIT(ARM_R) | BIT(FOREARM_R),
        {{1.5, 5, {{-26, -33}, {-14, -37}, {-5, -41}, {4, -47}, {11, -53}}}, {1.5, 4, {{-21, -45}, {-10, -50}, {-3, -53}, {5, -58}}}, {1.5, 2, {{-14, -29}, {-6, -34}}}}},
    [H] = {-50, -94, 88, 96, {
        {-7, -71}, {-6, -63}, {-7, -57}, {7, -60}, {3, -48}, {1, -47}, {1, -38}, {-2, -34}, {6, -31},
        {5, -66}, {17, -69}, {11, -84}, {34, -93}, {-3, -73}, {10, -86}, {-10, -56}, {-22, -50}, {-30, -39}, {-50, -38}, {-11, -42}, {-32, -34},
        {-3, -66}, {0, -58}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, -56}, {1, -48}, {0, 0}, {0, 0},
        {-1, -30}, {-9, -13}, {-29, -4}, {-37, -2}, {-26, 1}, {8, -30}, {23, -20}, {17, -3}, {10, 0}, {20, 0}},
        BIT(SHOULDER_PAD_R) | BIT(COLLAR_LEFT) | BIT(COLLAR_RIGHT) | BIT(FLAP_RIGHT),
        {{2, 8, {{11, -35}, {19, -43}, {25, -50}, {31, -61}, {34, -70}, {36, -80}, {36, -87}, {34, -92}}},
         {2, 7, {{-2, -29}, {4, -36}, {8, -44}, {10, -52}, {10, -60}, {6, -68}, {0, -72}}}}},
    [I] = {-41, -76, 75, 78, {
        {-5, -71}, {-3, -64}, {-4, -56}, {7, -57}, {2, -50}, {2, -48}, {3, -39}, {-3, -35}, {6, -31},
        {-10, -60}, {4, -60}, {12, -65}, {31, -69}, {0, -66}, {21, -72}, {9, -56}, {9, -49}, {14, -43}, {6, -38}, {33, -52}, {18, -39},
        {-16, -61}, {-13, -65}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {-8, -55}, {-4, -47}, {0, 0}, {0, 0},
        {-4, -31}, {-12, -13}, {-33, -4}, {-40, -2}, {-29, 1}, {11, -32}, {28, -20}, {21, -3}, {14, 0}, {25, 0}},
        BIT(SHOULDER_PAD_R) | BIT(COLLAR_LEFT) | BIT(COLLAR_RIGHT) | BIT(FLAP_RIGHT)},
    [J] = {-44, -79, 104, 83, {
        {-5, -70}, {-2, -62}, {-11, -58}, {13, -60}, {3, -50}, {3, -48}, {3, -37}, {-6, -34}, {9, -34},
        {-24, -59}, {-27, -50}, {-12, -50}, {-3, -60}, {-24, -35}, {-6, -49}, {16, -61}, {32, -61}, {45, -59}, {41, -72}, {54, -50}, {50, -61},
        {-26, -63}, {-19, -62}, {15, -62}, {10, -64}, {-12, -62}, {-7, -62}, {9, -62}, {2, -63}, {-15, -54}, {-12, -52}, {9, -50}, {7, -47},
        {-4, -31}, {-13, -13}, {-35, -3}, {-42, 0}, {-32, 2}, {13, -32}, {29, -19}, {21, -2}, {15, 0}, {26, 0}}, BIT(BLADE_R),
        {{5, 7, {{-6, -79}, {13, -78}, {28, -76}, {41, -72}, {51, -66}, {57, -58}, {53, -50}}},
         {3, 4, {{40, -72}, {39, -67}, {45, -61}, {53, -51}}}, {2, 3, {{44, -71}, {49, -65}, {49, -60}}}}},
    [K] = {-56, -74, 101, 79, {
        {-7, -71}, {-3, -62}, {-15, -58}, {12, -61}, {0, -51}, {0, -49}, {1, -37}, {-7, -34}, {10, -36},
        {-28, -57}, {-37, -50}, {-36, -40}, {-16, -54}, {-55, -27}, {-33, -34}, {17, -63}, {24, -62}, {10, -62}, {0, -62}, {28, -58}, {4, -61},
        {-33, -60}, {-22, -61}, {17, -66}, {14, -65}, {-16, -61}, {-9, -61}, {0, 0}, {0, 0}, {-16, -54}, {-10, -45}, {14, -56}, {9, -47},
        {-7, -31}, {-15, -12}, {-34, -2}, {-41, 1}, {-31, 2}, {13, -31}, {28, -18}, {20, -1}, {13, 1}, {25, 1}}, BIT(COLLAR_RIGHT),
        {{1.5, 6, {{18, -73}, {32, -73}, {41, -69}, {43, -65}, {39, -60}, {29, -59}}}, {1.5, 6, {{16, -70}, {29, -70}, {35, -67}, {35, -64}, {30, -62}, {26, -62}}}}},
    [L] = {-56, -74, 89, 79, {
        {-7, -71}, {-3, -62}, {-15, -58}, {12, -61}, {0, -51}, {0, -49}, {1, -37}, {-7, -34}, {10, -36},
        {-28, -57}, {-37, -50}, {-36, -40}, {-16, -54}, {-55, -27}, {-33, -34}, {17, -63}, {24, -62}, {10, -62}, {0, -62}, {28, -58}, {4, -61},
        {-33, -60}, {-22, -61}, {17, -66}, {14, -65}, {-16, -61}, {-9, -61}, {0, 0}, {0, 0}, {-16, -54}, {-10, -45}, {14, -56}, {9, -47},
        {-7, -31}, {-15, -12}, {-34, -2}, {-41, 1}, {-31, 2}, {13, -31}, {28, -18}, {20, -1}, {13, 1}, {25, 1}}, BIT(COLLAR_RIGHT)},
};

/* What follows what in the two scripts. */
static const struct change {
    uint8_t from, to;
    bool behind;                                        /* the right arm is behind the body */
    bool straight;                                      /* its hand comes towards us, instead of swinging around the elbow */
    struct { uint8_t part, pose; } taken[6];            /* what is only seen well in one pose, which can also be another one */
} changes[] = {
    {A, B, false, false, {{BLADE_L, D}, {BLADE_R, B}}},
    {B, C, false, false, {{BLADE_L, D}, {FOREARM_R, C}, {SHOULDER_PAD_R, B}}},
    {C, D, false, false, {{BLADE_L, D}, {ARM_L, D}, {SHOULDER_PAD_R, D}}},
    {D, E}, {E, F},
    {F, G, true, false, {{ARM_L, F}, {FOREARM_L, F}, {BLADE_L, F}, {FOREARM_R, F}, {BLADE_R, F}}},
    {G, H, true, false, {{FOREARM_L, H}, {FOREARM_R, H}, {BLADE_R, H}}},
    {H, I, true, false, {{FOREARM_L, H}, {BLADE_L, H}}},
    {I, J, true, false, {{ARM_L, J}, {FOREARM_L, J}, {BLADE_L, J}, {BLADE_R, I}}},
    {J, K, false, true, {{FOREARM_L, J}, {FOREARM_R, J}, {BLADE_R, D}}},
    {K, L},
};
