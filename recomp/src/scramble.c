/* scramble.cpp - the language file's text obfuscation, rewritten from the recompiled code. */
#include "guest.h"

/* Each byte is XORed with a key that starts at the low byte of the length and counts up. */
void str_descramble(gptr buf, uint32_t len) {
    if ((int32_t)len <= 0) return;
    ICOUNT(18 + 16 * len);
    uint8_t key = (uint8_t)len;
    for (uint32_t i = 0; i < len; i++) U8(buf + i) ^= key++;
}
