/* Host replacements and wrappers for individual guest functions (see HOOKED in translate.py). */
#include "runtime.h"
#include "funcs.h"

/* Frame loop tick query: returns the number of timer ticks since the last call in AX.
   When none have passed the game spins; sleep until the next tick instead. */
void f_057370(void) {
    guest_057370();
    if (AX == 0) idle_until_next_tick();
}
