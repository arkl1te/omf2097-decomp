/* Robots that get hot before they explode (heat.c). */
#pragma once
#include "guest.h"

void heat_clear(void);
void heat_robots(void);
double heat_of_color(uint32_t color);

/* A tag of an animation script with its number (`second` is 0 if it has one letter only), or a sprite and its ticks. */
struct script_part { char first, second; int32_t number; };
bool script_next(const char **script, struct script_part *part);
