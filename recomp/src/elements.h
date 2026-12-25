/* The hidden opponents Fire and Ice, made of fire and ice (elements.c, iceman.c, fireman.c, vapor.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void elements_begin(void);
void elements_stop(void);

/* for its picture (sprite.c, particles.c) */
extern bool element_drawing;
bool elements_there(void);
void elements_frame_begin(void);
void element_part_begin(uint32_t thing, bool pose, int32_t x, int32_t y);
void element_run(uint32_t at, uint32_t from, uint32_t count, bool mirrored);
void element_part_end(void);
void elements_frame_end(void);
void elements_frame_shown(void);

/* for what the window shows (particles.c, glide.c) */
void elements_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *over, const uint8_t *menu, int32_t *first, int32_t *last);
void element_scene_part(uint32_t *window, uint32_t thing, int32_t back_x, int32_t back_y, int32_t left, int32_t top);
void elements_scene_end(uint32_t *window, int32_t left, int32_t top);

/* ---- between the files that draw them ---- */

enum element { NO_ELEMENT, OF_FIRE, OF_ICE };                 /* g_hidden_opponent */
enum { EL_WIDTH = 320, EL_HEIGHT = 200, EL_ALL = EL_WIDTH * EL_HEIGHT, EL_SHADES = 16 };

/* Something in a frame that is made of it. */
struct figure {
    uint16_t thing;
    bool pose;                          /* only for the window, in place of the one in the frame: see poses.c */
    bool mirrored;
    uint8_t opacity;
    float heat;                         /* 0..1, as it is destroyed */
    int32_t x, y;                       /* where the game draws it */
    int32_t left, top, right, bottom;   /* what it covers */
    uint8_t own[EL_ALL];                /* its shades, 1..EL_SHADES, 0 = not it */
    uint8_t behind[EL_ALL], after[EL_ALL];                              /* the frame before and after it was drawn */
    uint8_t glow[EL_ALL];
    bool seen[EL_ALL];                  /* nothing is in front of it */
};

/* The surface at a place of it: its shade and how much that stands out from those around it, and its slopes. */
struct surface { float light, height, slope_x, slope_y; };

/* The steps of the frame, of 1/PARTICLE_SCALE of a pixel, that a figure can cover. */
struct steps { int32_t left, top, right, bottom; };

/* elements.c */
struct steps steps_of(const struct figure *f);
void surface_find(const struct figure *f);
float surface_at(const struct figure *f, int32_t u, int32_t v, struct surface *p);

/* iceman.c */
void ice_draw(const struct figure *f, const uint8_t *frame, uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last);

/* fireman.c: what stays the same while a frame is shown, and what comes of it at a time. */
struct embers { float covers, heat, crack; };
struct embers fire_prepare(const struct figure *f, float x, float y, const struct surface *p);
float fire_flares(const struct figure *f, float x, float y, float time, float *slow);
float fire_heat(const struct embers *e, float flares, float slow);
struct ice_color fire_color(float heat);

/* vapor.c: `time` is in seconds of the fight. What it comes from is a figure, moved by (x, y). */
void vapor_clear(void);
void vapor_from(const struct figure *f, float x, float y);
void vapor_move(enum element of, float time, bool hurt);
void vapor_draw(enum element of, uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *over, int32_t *first, int32_t *last);
float vapor_noise(float x, float y);                     /* not for less than -4096 */
