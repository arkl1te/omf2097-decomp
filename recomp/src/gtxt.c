/* gtxtover.cpp - the bitmap fonts (GRAPHCHR.DAT, CHARSMAL.DAT), rewritten from the recompiled
   code (in progress). */
#include "guest.h"

static uint32_t open_or_fail(gptr name, gptr shown_name, uint32_t line) {
    uint32_t fd = call_guest_cdecl(w_sopen, 2, name, 0x200);
    if ((int16_t)fd == -1) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0xA8), shown_name);
        call_guest(fatal_error, g_message_buffer, line, line == 0x56 ? 0x809DB : 0x80A02 /* "gtxtover.cpp" */, 0);
    }
    return (uint32_t)(int32_t)(int16_t)fd;
}

/* Load both fonts into a font object: the big one (0x6E0 bytes) at +0x24, the small one
   (0x528 bytes) at +0x704; drawing goes to video memory (0xA0000), colour 0x80. */
gptr gtxt_font_init(gptr f) {
    U8(f) = 0xE0;
    U8(f + 1) = 0xEC;
    U8(f + 0x1C) &= 0xFD;
    uint32_t fd = open_or_fail(0x809C1 /* "graphchr.dat" */, 0x809CE, 0x56);
    call_guest(w_read, fd, f + 0x24, 0x6E0, 0);
    call_guest(w_close, fd, 0, 0, 0);
    fd = open_or_fail(0x809E8 /* "charsmal.dat" */, 0x809F5 /* "Charsmal.dat" */, 0x60);
    call_guest(w_read, fd, f + 0x704, 0x528, 0);
    call_guest(w_close, fd, 0, 0, 0);
    U16(f + 0x0E) = 0;
    U32(f + 0x10) = 0;
    U16(f + 0x16) = 0x80;
    U32(f + 0x18) = 0xA0000;
    U8(f + 0x1C) &= 0xFE;
    return f;
}
