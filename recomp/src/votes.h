/* A pixel of a picture that is made from another one gets the shade that most of it has, or 0. It looks at so many places in it,
   across and down. For poses.c and turned.c. Not part of the original. */
#pragma once
#include <stdint.h>

enum { FINE = 4, SHADES = 16, RAMPS = 256 / SHADES };
struct votes { int32_t covered, counts[RAMPS], sums[RAMPS]; };

static inline void vote(struct votes *v, uint8_t color) {
    v->covered++;
    v->counts[color / SHADES]++;
    v->sums[color / SHADES] += color % SHADES;
}
static inline uint8_t votes_color(const struct votes *v) {
    int32_t best = 0;
    if (v->covered * 2 < FINE * FINE) return 0;
    for (int32_t r = 1; r < RAMPS; r++)
        if (v->counts[r] > v->counts[best]) best = r;
    int32_t color = best * SHADES + (v->sums[best] + v->counts[best] / 2) / v->counts[best];
    return (uint8_t)(color ? color : 1);
}
