/* strings.cpp - string helpers and the message cache for the language file (ENGLISH.DAT /
 * GERMAN.DAT), rewritten from the recompiled code.
 *
 * Message text is fetched by number with lang_string(). The language file starts with a table of
 * 36-byte records whose first dword is the file offset of each message's text (message n's
 * text runs from record n-1's offset to record n's); the text is scrambled (str_descramble).
 * Up to 35 messages are cached; the cache also remembers recently used slots so they are not
 * evicted first.
 *
 * Loops use 16-bit counters, as in the original, so very long strings behave the same.
 */
#include "guest.h"
#include "icepit.h"

#define STRINGS_CPP 0x80ff0u                    /* "strings.cpp", for error reports */
#define MSG_CACHE 35
#define MSG_RECENT 10
#define MSG_TEXT(i) U32(g_msg_text + 4 * (i))   /* cached text, or 0 */
#define MSG_ID(i) U16(g_msg_id + 2 * (i))       /* message number held by each slot */
#define MSG_RECENT_SLOT(i) U8(g_msg_recent + (i))

static uint32_t guest_strlen(gptr s) { return (uint32_t)strlen(gstr(s)); }

/* Convert to upper case in place (ASCII). */
void str_upper(gptr s) {
    int16_t len = (int16_t)guest_strlen(s);
    ICOUNT(23 + 10 * len);
    for (int16_t i = 0; i < len; i++) {
        uint8_t c = U8(s + i);
        if (c >= 'a' && c <= 'z') U8(s + i) = c - 0x20;
    }
}

/* Remove occurrences of `ch`. After removing one the scan moves on, so of two adjacent copies
   only the first goes - as in the original. */
void str_remove_char(gptr s, uint32_t ch) {
    for (int16_t i = 0; (uint32_t)(int32_t)i < guest_strlen(s); i++) {
        ICOUNT(17 + (int32_t)guest_strlen(s));
        if (U8(s + i) == (uint8_t)ch) gmemcpy(s + i, s + i + 1, guest_strlen(s + i + 1) + 1);
    }
}

/* Replace every `from` with `to`. */
void str_replace_char(gptr s, uint32_t from, uint32_t to) {
    int16_t len = (int16_t)guest_strlen(s);
    ICOUNT(22 + 11 * len);
    for (int16_t i = 0; i < len; i++)
        if (U8(s + i) == (uint8_t)from) U8(s + i) = (uint8_t)to;
}

/* Does `s` start with `prefix`? */
uint32_t str_has_prefix(gptr s, gptr prefix) {
    int16_t len = (int16_t)guest_strlen(prefix);
    ICOUNT(26 + len);
    for (int16_t i = 0; i < len; i++) {
        ICOUNT(8);
        if (U8(s + i) != U8(prefix + i)) return 0;
    }
    return 1;
}

/* Replace the heap string at *slot with a copy of `src` (or with nothing when src is 0). */
void str_assign(gptr slot, gptr src) {
    ICOUNT(17);
    if (!src) {
        U32(slot) = 0;
        return;
    }
    ICOUNT(18 + 6 * guest_strlen(src));
    if (U32(slot)) call_guest(w_free, U32(slot), 0, 0, 0);
    U32(slot) = mem_alloc(guest_strlen(src) + 1);
    if (!U32(slot)) fatal_message(0xA7, 0x3D, STRINGS_CPP + 0x4C);
    strcpy(gstr(U32(slot)), gstr(src));
}

/* Replace the heap block at *slot with `size` bytes read from file `fd`. */
void load_block(gptr slot, uint32_t fd, uint32_t size) {
    ICOUNT(38);
    int16_t n = (int16_t)size;
    if (U32(slot)) call_guest(w_free, U32(slot), 0, 0, 0);
    U32(slot) = mem_alloc((uint32_t)(int32_t)n);
    if (!U32(slot) && n) fatal_message(0xA7, 0x0B, STRINGS_CPP);
    if (!n) return;
    if (call_guest(w_read, fd, U32(slot), (uint32_t)(int32_t)n, 0) != (uint32_t)(int32_t)n)
        fatal_error(0x81008 /* "ERROR READING FILE\n" */, 0x0E, STRINGS_CPP + 0x0C);
}

/* A block stored as a 16-bit length followed by the data (see write_string). */
void read_block(gptr slot, uint32_t fd) {
    ICOUNT(22);
    gptr len = stack_alloc(4);
    if (call_guest(w_read, fd, len, 2, 0) == 0xFFFFFFFF)
        fatal_error(0x81028 /* "ERROR READING FILE\n" */, 0x1C, STRINGS_CPP + 0x2C);
    int16_t size = I16(len);
    stack_free(4);
    load_block(slot, fd, (uint32_t)(int32_t)size);
}

/* Write a string as a 16-bit length (including the terminator; 0 for no string) and the text. */
void write_string(gptr s, uint32_t fd) {
    gptr len = stack_alloc(4);
    ICOUNT(37);
    U32(len) = s ? guest_strlen(s) + 1 : 0;
    call_guest(w_write, fd, len, 2, 0);
    call_guest(w_write, fd, s, U16(len), 0);
    stack_free(4);
}

/* Text of message `id` (1-based) from the language file. id 0 or -1 empties the cache; -1 also
   closes the file and returns 0. */
gptr lang_string(int32_t id_arg) {
    int16_t id = (int16_t)id_arg;
    ICOUNT(375);

    if (id == -1 || id == 0) {
        for (int16_t i = 0; i < MSG_CACHE; i++) {
            if (MSG_TEXT(i)) {
                call_guest(w_free, MSG_TEXT(i), 0, 0, 0);
                MSG_TEXT(i) = 0;
            }
            MSG_ID(i) = 0;
        }
    }
    if (id == -1) {
        if (U16(g_msg_fd)) call_guest(w_close, (uint32_t)(int32_t)I16(g_msg_fd), 0, 0, 0);
        return 0;
    }

    if (!U16(g_msg_fd)) {
        gptr name = U32(g_language_files + 4 * U8(g_language));
        U16(g_msg_fd) = (uint16_t)call_guest_cdecl(w_sopen, 2, name, 0x200);
        if (I16(g_msg_fd) == -1) {
            call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x81048 /* "ERROR OPPENING FILE %s" */, name);
            fatal_error(g_message_buffer, 0xB1, STRINGS_CPP + 0x6F);
        }
    }
    uint32_t fd = (uint32_t)(int32_t)I16(g_msg_fd);

    int16_t slot = -1;
    for (int16_t i = 0; i < MSG_CACHE; i++)
        if ((uint32_t)MSG_ID(i) == (uint32_t)(int32_t)id) {
            slot = i;
            break;
        }

    if (slot < 0) {                                   /* not cached: load it into the next slot */
        slot = (int16_t)U16(g_msg_next);
        if (MSG_TEXT(slot)) {
            call_guest(w_free, MSG_TEXT(slot), 0, 0, 0);
            MSG_TEXT(slot) = 0;
        }
        gptr span = stack_alloc(8);                   /* start and end offsets of the text */
        call_guest(w_lseek, fd, (uint32_t)((int32_t)id - 1) * 36, 0, 0);
        call_guest(w_read, fd, span, 4, 0);
        call_guest(w_lseek, fd, (uint32_t)(int32_t)id * 36, 0, 0);
        call_guest(w_read, fd, span + 4, 4, 0);
        uint32_t start = U32(span), len = U32(span + 4) - start;
        stack_free(8);

        const char *own = ice_pit_text(id);
        if (own) len = (uint32_t)strlen(own) + 1;
        MSG_TEXT(slot) = mem_alloc(len + 1);
        if (!MSG_TEXT(slot)) {
            lang_string(0);
            fatal_message(0xA7, 0xD9, STRINGS_CPP + 0x7B);
        }
        MSG_ID(slot) = (uint16_t)id;
        if (own) {
            memcpy(mem + MSG_TEXT(slot), own, len);
        } else {
            call_guest(w_lseek, fd, start, 0, 0);
            call_guest(w_read, fd, MSG_TEXT(slot), len, 0);
            str_descramble(MSG_TEXT(slot), len);
        }
        U8(MSG_TEXT(slot) + len - 1) = 0;
    }

    /* Advance the next-slot pointer past recently used slots and the one just used. */
    uint16_t next = U16(g_msg_next);
    for (;;) {
        next++;
        if ((int16_t)next >= MSG_CACHE) next = 0;
        int busy = 0;
        for (int16_t j = 0; j < MSG_RECENT && !busy; j++)
            busy = (int32_t)MSG_RECENT_SLOT(j) == (int16_t)next || next == (uint16_t)slot;
        if (!busy) break;
    }
    /* Push `slot` onto the recent list. The original shifts upwards in a way that copies the
       first entry everywhere and stores the new slot one past the end; kept as is. */
    for (int16_t k = 1; k < MSG_RECENT; k++) MSG_RECENT_SLOT(k) = MSG_RECENT_SLOT(k - 1);
    MSG_RECENT_SLOT(MSG_RECENT) = (uint8_t)slot;
    U16(g_msg_next) = next;
    return MSG_TEXT(slot);
}

/* Copy `count` consecutive messages, from `first`, into the menu string table (43 bytes per
   entry), followed by an empty entry. */
void load_menu_strings(int32_t first, int32_t count) {
    int16_t n = (int16_t)count, i = 0;
    for (; i < n; i++) {
        gptr text = lang_string((int16_t)(first + i));
        ICOUNT(18 + 5 * (int32_t)strlen(gstr(text)));
        strcpy(gstr(g_menu_strings + 0x2B * (uint32_t)(int32_t)i), gstr(text));
    }
    U8(g_menu_strings + 0x2B * (uint32_t)(int32_t)i) = 0;
}

/* Remove the newlines from the first `len` bytes (terminated at len). After a removal the next
   character is not examined, so of two consecutive newlines one remains - as in the original. */
void str_remove_newlines(gptr buf, int32_t len_arg) {
    int32_t len = (int16_t)len_arg;
    ICOUNT(18 + 7 * len);
    U8(buf + len) = 0;
    for (int32_t i = 0; i < len; i++) {
        if (U8(buf + i) != '\n') continue;
        U8(buf + i) = 0;
        ICOUNT(6 + 8 * (len - i));
        for (int32_t j = i + 1; j < len; j++) U8(buf + j - 1) = U8(buf + j);
    }
}

/* Pad `s` with spaces to `width` characters (or cut it there). */
void str_pad(gptr unused, gptr s, int32_t width_arg) {
    (void)unused;
    int32_t width = (int16_t)width_arg, n = (int32_t)strlen(gstr(s));
    ICOUNT(24 + n + (n < width ? 5 * (width - n) : 0));
    for (; n < width; n++) U8(s + n) = ' ';
    U8(s + width) = 0;
}

/* "NAME.CHR" for a pilot name: upper case, other characters than letters and digits as '_',
   at most 8 characters. Returns a static buffer. */
gptr pilot_filename(gptr unused, gptr name) {
    (void)unused;
    gmemcpy(g_pilot_filename, name, 24);
    int16_t len = (int16_t)strlen(gstr(g_pilot_filename));
    ICOUNT(95 + 13 * len);
    str_upper(g_pilot_filename);
    for (int16_t i = 0; i < len; i++) {
        int8_t c = I8(g_pilot_filename + i);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) U8(g_pilot_filename + i) = '_';
    }
    U8(g_pilot_filename + 8) = 0;
    strcat(gstr(g_pilot_filename), ".chr");
    str_upper(g_pilot_filename);
    return g_pilot_filename;
}

/* XOR of the bytes, each shifted into one of the four byte positions in turn. */
uint32_t data_checksum(gptr buf, int32_t len) {
    uint32_t sum = 0;
    uint8_t shift = 0;
    ICOUNT(19 + (len > 0 ? 13 * len + len / 4 : 0));
    for (int32_t i = 0; i < len; i++) {
        sum ^= (uint32_t)U8(buf + i) << (shift & 31);
        shift += 8;
        if (shift > 24) shift = 0;
    }
    return sum;
}

/* Cut trailing spaces. */
void str_trim_right(gptr s) {
    ICOUNT(47);
    gptr end = s + (uint32_t)strlen(gstr(s)) - 1;
    while (U8(end) == ' ') {
        U8(end) = 0;
        end--;
    }
}

/* Insert `ch` at the start. Like the original this also copies the byte before the string. */
void str_insert_char(gptr s, uint32_t ch) {
    int16_t len = (int16_t)(guest_strlen(s) + 1);
    ICOUNT(29 + 7 * len);
    for (int16_t i = len; i >= 0; i--) U8(s + i) = U8(s + i - 1);
    U8(s) = (uint8_t)ch;
}

/* Does `s` start with `prefix`? (A second copy of str_has_prefix, with a 32-bit counter.) */
uint32_t str_begins_with(gptr s, gptr prefix) {
    ICOUNT(33);
    int32_t len = (int32_t)guest_strlen(prefix);
    for (int32_t i = 0; i < len; i++)
        if (U8(s + i) != U8(prefix + i)) return 0;
    return 1;
}

/* Copy the first line of `s` into g_message_buffer. Returns the end of the line ('\n' or the final 0),
   where the text of an ending (0x2f588) goes on at the next key press. */
gptr str_first_line(gptr s) {
    uint32_t n = 0;
    if (U8(s) != '\n')
        for (;;) {
            if (!U8(s)) break;
            U8(g_message_buffer + n++) = U8(s++);
            if (U8(s) == '\n') break;
        }
    ICOUNT(13 + 10 * n);
    U8(g_message_buffer + n) = 0;
    return s;
}

/* Only spaces (or empty)? */
uint32_t str_is_blank(gptr s) {
    int32_t len = (int32_t)guest_strlen(s);
    ICOUNT(27 + 7 * len);
    for (int32_t i = 0; i < len; i++)
        if (U8(s + i) != ' ') return 0;
    return 1;
}

/* Number of characters outside {...} (the braces themselves not counted). */
uint32_t str_visible_length(gptr s) {
    int32_t len = (int32_t)guest_strlen(s);
    uint32_t count = 0;
    ICOUNT(30 + 12 * len);
    int visible = 1;
    for (int32_t i = 0; i < len; i++) {
        if (U8(s + i) == '{') visible = 0;
        if (visible) count++;
        if (U8(s + i) == '}') visible = 1;
    }
    return count;
}

/* Capitalise the first letter, a letter after a leading space, and a letter that follows two
   spaces (a new sentence); a '.' restarts the space count. */
void str_capitalize_sentences(gptr s) {
    int16_t len = (int16_t)guest_strlen(s), spaces = 0;
    ICOUNT(25 + len);
    for (int16_t i = 0; i < len; i++) {
        uint8_t c = U8(s + i);
        if (c == ' ') {
            spaces++;
            ICOUNT(9);
            continue;
        }
        ICOUNT(c == '.' ? 13 : 19);
        if (c != '.') {
            if (spaces == 2 && I8(s + i) >= 'a' && I8(s + i) <= 'z') U8(s + i) -= 0x20;
            if (i == 0 && I8(s) >= 'a' && I8(s) <= 'z') U8(s) -= 0x20;
            if (i == 1 && U8(s) == ' ' && I8(s + 1) >= 'a' && I8(s + 1) <= 'z') U8(s + 1) -= 0x20;
        }
        spaces = 0;
    }
}

/* Schedule the "talk" sound for character sound `index` (1..26 whose length in the table is
   at least 5), timed in hundredths of a second from the timer. */
void text_sound_schedule(int32_t index) {
    ICOUNT(42);
    int16_t slot = (int16_t)U16(g_text_sound_slot);
    int32_t rate = (int16_t)((int32_t)(U16(g_timer_rate) * 0xB6) / 10);
    int32_t now = (int32_t)(U16(g_timer_ticks) * 100) / rate;
    int16_t i = (int16_t)index;
    if ((U8(g_options) & 2) && U16(g_text_sound_len + 2 * i) >= 5 && i < 0x1B && i && U8(g_sfx_volume_setting)) {
        slot++;
        ICOUNT(36);
        if (slot >= 1) slot = 0;
        U32(g_text_sound_start + 4 * slot) = (uint32_t)now;
        U16(g_text_sound_params + 2 * slot) = U16(g_text_sound_a + 2 * i);
        U16(g_text_sound_params + 2 * slot + 4) = (uint16_t)((int32_t)(U16(g_text_sound_len + 2 * i) * 80) / rate);
        U16(g_text_sound_params + 2 * slot + 2) = U16(g_text_sound_b + 2 * i);
    }
    U16(g_text_sound_slot) = (uint16_t)slot;
}

/* Let the PC speaker play that sound: its tone moves from the first to the second frequency in its time. The timer interrupt
   calls this at every tick, as a far routine (hence the code segment as argument), so it mustn't check for interrupts. */
void text_sound_play(uint32_t code_segment) {
    enum { SLOTS = 1 };
    (void)code_segment;
    icount += 90;
    int32_t rate = (int16_t)((int32_t)(U16(g_timer_rate) * 0xB6) / 10);      /* interrupts per 10 s / 100 */
    uint32_t now = (uint32_t)(U16(g_timer_ticks) * 100 / rate);
    U16(g_text_sound_tone) = 0;
    U8(g_text_sounds_on) = 0;
    for (uint32_t slot = 0; slot < SLOTS; slot++) {
        uint32_t start = U32(g_text_sound_start + 4 * slot);
        gptr params = g_text_sound_params + 2 * slot;
        int32_t from = U16(params), to = U16(params + 2), length = U16(params + 4);
        if (now <= start || now >= start + (uint32_t)length) continue;
        U8(g_text_sounds_on)++;
        U16(g_text_sound_tone) = (uint16_t)((to - from) * (int32_t)(now - start) / length + from);
    }
    U16(g_text_sound_loop) = SLOTS;
    U32(g_text_sound_now) = now;
    if (U16(g_text_sound_tone)) call_guest(w_sound, U16(g_text_sound_tone), 0, 0, 0);
    else call_guest(w_nosound, 0, 0, 0, 0);
}

/* Where to break `text` to fit `width` characters: returns the length of the first line and
   sets *next to where the rest starts. A line breaks at a newline (which is skipped), at the
   end of the text, or before the last word that starts within the width; with no such word it
   is cut at width - 1. Text that starts with a newline gives an empty line. */
int32_t text_line_break(uint32_t unused, gptr text, gptr next, uint32_t width) {
    (void)unused;
    int32_t w = (int16_t)width, last = 0;
    ICOUNT(35);
    for (int32_t i = 0; i < w; i++) {
        uint8_t c = U8(text + i);
        ICOUNT(16);
        if (c != ' ' && i && U8(text + i - 1) == ' ') last = i;
        if (c == 0) { last = i ? i : -1; break; }
        if (c == '\n') { last = i == 1 ? 0 : i; break; }
    }
    U32(next) = text + (uint32_t)last;
    if (last >= 0 && U8(text + last) == '\n') U32(next) = text + (uint32_t)last + 1;
    if (U8(text) == '\n') return 0;
    if (last) return last;
    U32(next) = text + (uint32_t)(w - 1);
    return (int32_t)(width - 1);
}

/* Put commas between the thousands of the `digits` characters at `s`. */
static void group_thousands(gptr s, int32_t digits) {
    for (int32_t at = digits - 3; at > 0; at -= 3) ICOUNT(7), str_insert_char(s + (uint32_t)at, ',');
}

/* Write a number with commas into `buf` ("1,234"). In a negative one the sign counts as a digit
   ("-,123"), as in the original. */
void number_format(gptr buf, int32_t n) {
    ICOUNT(27);
    call_guest(w_itoa, (uint32_t)n, buf, 10, 0);
    group_thousands(buf, (int16_t)guest_strlen(buf));
}

/* Write a sum of money into g_text_buffer, in the form message 0xC0 has. */
gptr money_format(int32_t n) {
    ICOUNT(40);
    gptr digits = stack_alloc(0x20);
    call_guest(w_itoa, (uint32_t)n, digits, 10, 0);
    if (n < 0) ICOUNT(4), call_guest(w_itoa, (uint32_t)-n, digits, 10, 0);
    group_thousands(digits, (int32_t)guest_strlen(digits));
    if (n < 0) ICOUNT(3), str_insert_char(digits, '-');
    call_guest_cdecl(w_sprintf, 3, g_text_buffer, lang_string(0xC0), digits);
    stack_free(0x20);
    return g_text_buffer;
}
