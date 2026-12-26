/* Rain in the Power Plant (rain.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void rain_begin(void);
void rain_stop(void);
void rain_status_begin(void);
void rain_status_end(void);

/* for drawing sprites (sprite.c): the signs, such as ROUND 1 and YOU WIN */
extern bool rain_sign_drawing;
void rain_signs_begin(void);
void rain_sign_begin(uint32_t thing);
void rain_sign_run(uint32_t at, uint32_t count);
void rain_sign_end(void);

/* for what the window shows (particles.c, glide.c) */
bool rain_falls(void);
void rain_frame_shown(double part);
void rain_robots_seen(const uint8_t *frame);
void rain_robots_clear(void);
void rain_robot_part(const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y);
void rain_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *front, const uint8_t *menu, int32_t *first, int32_t *last);
