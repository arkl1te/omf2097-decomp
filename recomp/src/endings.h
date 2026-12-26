/* The endings that the player has seen in play, to look at again from the main menu (endings.c). */
#pragma once
#include "guest.h"

void endings_unlock_story(gptr pilot);
void endings_unlock_tournament(gptr pilot);

bool endings_there(void);               /* the main menu has them, in the place of the ordering information */
bool endings_menu(void);
extern bool endings_open_again;         /* the main menu should go on in their list */
bool endings_playing(void);
/* Escape ends one that has been chosen there; after a win it only goes on to the next text, as in the original. */
static inline bool ending_quits(int32_t key) { return key == KEY_ESCAPE && endings_playing(); }

bool ending_pilot_choose(int32_t *chosen, uint32_t reached);      /* faces.c */
