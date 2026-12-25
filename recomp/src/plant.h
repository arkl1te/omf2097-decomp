/* The sky of the Power Plant, where clouds drift, and the shadow of its fence (plant.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void plant_begin(void);
void plant_stop(void);
void plant_shadow_draw(void);
uint8_t plant_unshadowed(uint32_t i, uint8_t color);
void plant_status_begin(void);
void plant_status_end(void);

/* for its picture (particles.c) */
bool plant_there(void);
void plant_time_goes_by(double part);

/* for what the window shows (particles.c, glide.c) */
void plant_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
void plant_scene_draw(uint32_t *window, int32_t left, int32_t top);
