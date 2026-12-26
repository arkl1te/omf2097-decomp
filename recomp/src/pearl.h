/* The spheres of the Ice Pit, as the window shows them, and what they are made of (pearl.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight's picture (sprite.c, particles.c) */
void pearls_frame_begin(void);
void pearl_part_begin(uint32_t sprite);
void pearl_part_end(uint32_t thing, uint32_t opacity);
void pearls_frame_shown(void);

/* for what the window shows (particles.c, glide.c) */
void pearls_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
bool pearl_scene_draw(uint32_t *window, uint32_t thing, int32_t x, int32_t y, int32_t left, int32_t top);

/* The ice, also for the opponent of that name (iceman.c). Colours are 0..1. */
enum { ICE_AROUND = 256, ICE_ROWS = 32, ICE_SEES_FROM = 30 /* the first row that is seen in it: below the bars and names */ };
#define ICE_BLURS 0.7f                  /* pixels: what is seen through it is the average of four places so far from the middle */
struct ice_color { float r, g, b; };
struct ice_point {
    float bright;                       /* light from above, on the left */
    float spark;                        /* the lamp's reflection */
    float mirror;                       /* how much it reflects */
    float phase;                        /* of the colour */
};
struct ice_mixture { float through, reflected; struct ice_color light; };                       /* how much of each is in its colour */
/* v rounded down, much faster than floorf */
static inline int32_t ice_floor(float v) {
    int32_t i = (int32_t)v;
    return i - (v < (float)i);
}
void ice_prepare(void);
struct ice_point ice_turned(float x, float y, float z);
float ice_streak(float around, float height);
struct ice_color ice_seen(uint8_t color);
struct ice_color ice_white(void);
struct ice_mixture ice_mixture(const struct ice_point *s, float streak, float milk);
struct ice_color ice_mix(struct ice_color a, struct ice_color b, float part);
uint32_t ice_pack(struct ice_color c);
