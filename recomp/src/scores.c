/* scores.cpp - the high score lists, rewritten from the recompiled code (in progress).
 *
 * g_scores holds the lists of 20 entries of 0x18 bytes (score first), 0x1E0 bytes per list;
 * the current list is the high word of g_scores_page. */
#include "guest.h"

#define SCORE_ENTRY(page, i) (g_scores + (uint32_t)(page) * 0x1E0 + (uint32_t)(i) * 0x18)

/* Sort the current list by score, highest first, following entry `pos` through the swaps
   (as far as the original manages: moving it down is undone by the next check). */
int32_t scores_sort(int32_t pos) {
    ICOUNT(17);
    int changed;
    do {
        changed = 0;
        ICOUNT(5 + 19 * 13);
        for (int16_t i = 0; i < 19; i++) {
            int32_t page = I16(g_scores_page + 2);
            gptr a = SCORE_ENTRY(page, i), b = SCORE_ENTRY(page, i + 1);
            if (I32(a) >= I32(b)) continue;
            if ((uint16_t)i == (uint16_t)pos) pos++;
            if (i + 1 == (int16_t)pos) pos--;
            uint8_t tmp[0x18];
            ICOUNT(49);
            memcpy(tmp, mem + a, 0x18);
            memcpy(mem + a, mem + b, 0x18);
            memcpy(mem + b, tmp, 0x18);
            changed = 1;
        }
    } while (changed);
    return pos;
}

/* Clear the high score entries (4 lists of 20, 0x18 bytes each, name at +4) whose name is blank. */
void scores_clear_blank(void) {
    ICOUNT(1000);
    for (uint32_t e = g_scores; e < g_scores + 4 * 0x1E0; e += 0x18)
        if (str_is_blank(e + 4)) memset(mem + e, 0, 0x18);
}

/* Enter a pilot's winnings (+0x28) in the high score list of the current difficulty, if they are
   high enough, and show the list with the new entry, whose name is typed there. An entry holds the
   score, the name (+4), and in +0x14 the robot (bits 0..5) and the pilot's picture (bits 6..11). */
void scores_enter(gptr pilot) {
    enum { LAST = 19 };
    ICOUNT(57);
    int32_t page = (U16(g_options2) >> 1) & 3, score = I32(pilot + 0x28);
    U16(g_scores_page + 2) = (uint16_t)page;
    if (score <= I32(SCORE_ENTRY(page, LAST))) return;
    int32_t pos = LAST;
    while (pos > 0 && score > I32(SCORE_ENTRY(page, pos - 1))) pos--, ICOUNT(16);
    for (int32_t i = LAST; i > pos; i--) ICOUNT(15), gmemcpy(SCORE_ENTRY(page, i), SCORE_ENTRY(page, i - 1), 0x18);
    ICOUNT(30);
    gptr entry = SCORE_ENTRY(page, pos);
    memset(mem + entry, 0, 0x18);
    U32(entry) = (uint32_t)score;
    U16(entry + 0x14) = (uint16_t)((U8(pilot + 0x1B) & 0x3F) | (U8(pilot + 0x98) & 0x3F) << 6);
    call_guest(scores_show, (uint32_t)pos, 0, 0, 0);
}
