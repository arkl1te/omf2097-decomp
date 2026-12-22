/* Host replacements and wrappers for individual guest functions: symbols marked `hook` in
   tools/recomp/symbols.txt. The generated original is available as guest_NAME. */
#include "runtime.h"
#include "funcs.h"

/* Frame loop tick query: returns the number of timer ticks since the last call in AX.
   When none have passed the game spins; sleep until the next tick instead. */
void selftest_run(void);

void ticks_since_last_frame(void) {
    static int frames;
    if (++frames == 100) selftest_run();      /* OMF_SELFTEST, once the game is running */
    guest_ticks_since_last_frame();
    if (AX == 0) idle_until_next_tick();
}
