/* What the hidden opponent Fire is made of: see elements.c. Not part of the original.
 *
 * Embers under a crust: the robot's bright faces glow from orange to white, its dark ones are charred, with cracks through which the glow
 * is seen. The heat wanders upwards through all of it, so that it flares and dims all the time. */
#include <math.h>

#include "elements.h"
#include "pearl.h"

#define COLDEST 0.02f                   /* how hot the darkest and brightest shades are, 0..1, */
#define HOTTEST 0.66f
#define FLARES 0.36f                    /* and by how much that changes */
#define CRACKS 0.52f                    /* how hot the cracks are */

/* What something glows like, 0 = cold to 1 = white. */
struct ice_color fire_color(float heat) {
    static const struct { float at; struct ice_color color; } steps[] = {
        {0, {0.07f, 0.015f, 0.02f}}, {0.22f, {0.36f, 0.03f, 0.01f}}, {0.45f, {0.90f, 0.20f, 0.01f}}, {0.66f, {1, 0.56f, 0.06f}}, {0.85f, {1, 0.88f, 0.36f}}, {1, {1, 1, 0.86f}},
    };
    enum { LAST = sizeof steps / sizeof *steps - 1 };
    if (heat <= 0) return steps[0].color;
    for (int i = 0; i < LAST; i++)
        if (heat < steps[i + 1].at) return ice_mix(steps[i].color, steps[i + 1].color, (heat - steps[i].at) / (steps[i + 1].at - steps[i].at));
    return steps[LAST].color;
}

/* The part of its heat at (x, y) of the frame that doesn't change with the time. */
struct embers fire_prepare(const struct figure *f, float x, float y, const struct surface *p) {
    float across = (x - (float)f->x) * (f->mirrored ? -1 : 1), down = y - (float)f->y;  /* from where it stands, so that nothing swims */
    float steep = sqrtf(p->slope_x * p->slope_x + p->slope_y * p->slope_y);
    struct embers e = {.heat = COLDEST + (HOTTEST - COLDEST) * p->light + 0.25f * p->height + 0.10f * fminf(1, steep)};           /* the edges are hotter */
    /* cracks: a web where one of two layers of noise is halfway */
    float web = fminf(fabsf(vapor_noise(across * 0.31f + 31, down * 0.31f + 5) - 0.5f), fabsf(vapor_noise(across * 0.24f + down * 0.2f + 11, down * 0.24f - across * 0.2f) - 0.5f));
    float crack = 1 - web * 7;
    if (crack > 0) e.crack = crack * crack * CRACKS * (1 - p->light);
    return e;
}

/* What the time adds to it there. `slow` is how it changes in large parts, 0..1. */
float fire_flares(const struct figure *f, float x, float y, float time, float *slow) {
    float across = (x - (float)f->x) * (f->mirrored ? -1 : 1), down = y - (float)f->y;
    *slow = vapor_noise(across * 0.055f + 7, down * 0.045f + time * 1.1f);
    return FLARES * (0.6f * *slow + 0.4f * vapor_noise(across * 0.16f, down * 0.11f + time * 2.6f) - 0.45f);
}

float fire_heat(const struct embers *e, float flares, float slow) {
    float heat = e->heat + flares + e->crack * (0.4f + 0.9f * slow);                    /* the glow of the cracks comes and goes */
    return heat < 0 ? 0 : heat > 1 ? 1 : heat;
}
