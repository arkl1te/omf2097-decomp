/* The mouse, which the original doesn't know: runtime/host.c notes what it does, src/mouse.c hands it to the menus. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* What the window knows. Places are in the game's 320 x 200 pixels, and can be outside the picture. */
struct mouse_state {
    float x, y;
    uint32_t moves;             /* counts them */
    bool held;                  /* the left button, */
    float press_x, press_y;     /* and where it was pressed */
    bool left, right;           /* clicks since the game last asked, */
    int32_t wheel;              /* steps of the wheel, up is positive, */
    float click_x, click_y;     /* where the last click was, */
    uint64_t at;                /* and when that or the wheel's last step was (host_elapsed_ms) */
};
extern struct mouse_state mouse_state;
uint64_t host_elapsed_ms(void);
void host_mouse_wanted(void);   /* the game has a use for the mouse now: show the cursor */

/* What has happened since a menu last asked. After a click x and y are its place. */
struct mouse {
    int32_t x, y;
    bool moved, left, right;
    int32_t wheel;              /* 1 up, -1 down */
};
struct mouse mouse_take(void);
uint32_t mouse_key(void);
void mouse_drop(void);
bool mouse_moved(void);         /* it has, since a menu last asked */

static inline bool mouse_in(const struct mouse *m, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {     /* all inclusive */
    return m->x >= x0 && m->x <= x1 && m->y >= y0 && m->y <= y1;
}

/* labdraw.c: turning the robot in the mech lab */
bool lab_robot_held(void);
bool lab_robot_spins(void);
