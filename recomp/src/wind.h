/* Wind, blowing sand and sandstorms in the Desert (wind.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void wind_begin(void);
void wind_stop(void);
void wind_status_begin(void);
void wind_status_end(void);

/* for the marks in the sand (sand.c) */
float wind_on_ground(int32_t x);
float wind_direction(void);

/* for its picture (particles.c) */
bool wind_blows(void);
void wind_frame_begin(void);
void wind_frame_shown(void);
void wind_time_goes_by(double part);

/* for what the window shows (particles.c, glide.c) */
void wind_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
void wind_front_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *others, int32_t *first, int32_t *last);
void wind_scene_draw(uint32_t *window, int32_t left, int32_t top);
void wind_over_part(uint32_t *window, int32_t left, int32_t top, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y);
