/* Places on a robot that stay on the same part of it in all of its pictures (follow.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { MOST_SPOTS = 160 };              /* in a picture */

struct body {                           /* a picture of a robot */
    const uint8_t *colors;              /* rows of `width`: 0 = nothing there, else its three colours with 16 shades each */
    int16_t width, height;
    int16_t follows;                    /* the number of the picture shown before it, -1 = none */
    bool upright;                       /* it stands, more or less as in the first picture */
};
struct spot { int16_t x, y; uint32_t number; };         /* from the picture's corner; the number is the same in all pictures */
struct spots { int32_t count; struct spot spots[MOST_SPOTS]; };

void spots_follow(const struct body *bodies, int32_t count, int32_t first, struct spots *found);
