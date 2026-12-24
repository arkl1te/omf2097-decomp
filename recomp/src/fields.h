/* More pictures for the force fields of the Desert (fields.c). */
#pragma once
#include "guest.h"

void fields_prepare(gptr screen);
void fields_leave(void);
gptr fields_picture(int32_t number, int32_t tick, gptr sprite);
