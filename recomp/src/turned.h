/* A robot that hangs from the hands of another one, turned with them (turned.c). For poses.c and jaguar.c. Not part of the original. */
#pragma once
#include "guest.h"
#include "points.h"

/* Where the game draws a picture, from the place of a thrower that faces right. */
struct view { bool mirrored, flipped; double x, y; };

/* One of a robot's own pictures, which is seen like `own`. What is at `around` then comes to `to`, and everything else turns around it. The
   game draws the result like `shown`. */
struct turning {
    struct view own, shown;
    double turn;                        /* degrees, clockwise */
    struct point around, to;
};

struct point view_place(const struct view *v, struct point p);
struct point turned_place(const struct turning *t, struct point p);
void turned_make(const struct turning *t, gptr sprite, gptr result);
struct point sprite_middle(gptr sprite);
double turned_bottom(const struct turning *t, gptr sprite);
