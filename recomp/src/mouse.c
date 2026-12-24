/* The mouse in menus, which the original doesn't have.
 *
 * A menu that knows where its entries are asks mouse_take() before it reads the keys. On all other screens menu_input_read()
 * takes a click for a key: the left button is Enter, the right one Escape, and the wheel turns pages. Fights don't ask at all.
 *
 * Network games go without: both machines have to see the same input, and only keys are sent to the other one. */
#include <math.h>

#include "guest.h"
#include "mouse.h"

enum { LATEST = 250 /* ms: clicks that nobody was waiting for, while something was loaded or faded, are forgotten */ };

static bool taken;                                      /* a menu has asked since the keys were last read */
static uint32_t moves_seen;

/* Forget clicks made so far. */
void mouse_drop(void) {
    mouse_state.left = mouse_state.right = false;
    mouse_state.wheel = 0;
}

bool mouse_moved(void) { return mouse_state.moves != moves_seen; }

struct mouse mouse_take(void) {
    struct mouse_state *s = &mouse_state;
    struct mouse m = {.x = -1, .y = -1};
    if (!FIXED || U8(g_net_mode) == 1) return m;
    taken = true;
    host_mouse_wanted();
    if (host_elapsed_ms() - s->at > LATEST) mouse_drop();
    m.left = s->left;
    m.right = s->right && !s->left;
    m.wheel = (s->wheel > 0) - (s->wheel < 0);
    m.x = (int32_t)floorf(s->left ? s->click_x : s->x);
    m.y = (int32_t)floorf(s->left ? s->click_y : s->y);
    m.moved = mouse_moved();
    moves_seen = s->moves;
    mouse_drop();
    return m;
}

/* For menu_input_read: the key that a click stands for, 0 = none or it was for a menu that has asked itself. */
uint32_t mouse_key(void) {
    bool for_menu = taken;
    taken = false;
    if (for_menu) return 0;
    struct mouse m = mouse_take();
    taken = false;
    return m.left ? KEY_ENTER : m.right ? KEY_ESCAPE : m.wheel > 0 ? KEY_PAGE_UP : m.wheel < 0 ? KEY_PAGE_DOWN : 0;
}
