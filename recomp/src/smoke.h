/* The smoke below the ceiling of the Fire Pit (smoke.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void smoke_begin(void);
void smoke_stop(void);
void smoke_status_begin(void);
void smoke_status_end(void);

/* for its picture (particles.c) */
bool smoke_there(void);
void smoke_time_goes_by(double part);

/* for what the window shows (particles.c, glide.c) */
void smoke_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
void smoke_scene_draw(uint32_t *window, int32_t left, int32_t top);
