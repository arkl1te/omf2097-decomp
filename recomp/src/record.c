/* Saved data records: a 12-byte header (+4: data size as uint16) after a pointer to the data. */
#include "guest.h"

/* Write the header and, unless the record is marked as not saved (+0x0F) while
   g_skip_unsaved is set, the data. */
void record_write(gptr rec, int32_t fd) {
    ICOUNT(22);
    uint32_t f = (uint32_t)(int16_t)fd;
    call_guest(w_write, f, rec + 4, 12, 0);
    if (!U8(rec + 0x0F) || !U8(g_skip_unsaved)) call_guest(w_write, f, U32(rec), U16(rec + 4), 0);
}

/* Do two records hold the same amount of data? */
uint32_t record_same_size(gptr a, gptr b) {
    ICOUNT(11);
    return U16(a + 4) == U16(b + 4);
}

/* Checksum of the data and the header. */
uint32_t record_checksum(gptr rec) {
    ICOUNT(17);
    return data_checksum(U32(rec), U16(rec + 4)) ^ data_checksum(rec + 4, 12);
}

/* Read a record from file `fd`: its header, then its data into a new buffer.
   With g_skip_unsaved set, records can be shared: a record whose +0x0E names a slot
   (1..255) takes its data from that slot of g_shared_data if it is filled, or fills it.
   g_shared_next (when not -1) asks for the record just read to be replaced by the header of
   g_shared_headers[g_shared_next]; its data in the file is skipped. +0x0F marks a record
   whose data it does not own. */
void record_read(gptr rec, int32_t fd_arg) {
    ICOUNT(48);
    uint32_t fd = (uint32_t)(int16_t)fd_arg;
    call_guest(w_read, fd, rec + 4, 12, 0);
    gptr screen = U32(g_buttons);
    if (screen && (int32_t)U16(rec + 4) > (int32_t)U32(screen + 8)) U32(screen + 8) = U16(rec + 4);
    if (!U8(g_skip_unsaved)) U8(rec + 0x0E) = 0;
    if (!U8(rec + 0x0E)) U8(rec + 0x0F) = 0;
    if (I16(g_shared_next) != -1 && U8(g_skip_unsaved) && U8(rec + 0x0E) && !U8(rec + 0x0F) && U16(rec + 0x0A)) {
        call_guest(w_lseek, fd, U16(rec + 4), 1, 0);
        U8(rec + 0x0F) = 1;
        U8(rec + 0x0E) = U8(g_shared_next);
        gptr src = U32(g_shared_headers + 4 * U8(rec + 0x0E));
        for (uint32_t k = 4; k <= 0x0C; k += 2) U16(rec + k) = U16(src + k);
    }
    if (U8(rec + 0x0F) && U8(g_skip_unsaved)) {
        U32(g_shared_count)++;
        U32(rec) = U32(g_shared_data + 4 * U8(rec + 0x0E));
        U16(g_shared_next) = 0xFFFF;
        return;
    }
    ICOUNT(74);
    uint32_t size = U16(rec + 4);
    if (size & 1) size++;
    if (U32(rec)) call_guest(w_free, U32(rec), 0, 0, 0);
    note_free_memory();
    U32(rec) = mem_alloc(size + 4);
    if (!U32(rec) && U16(rec + 4)) fatal_message(0xA7, 0x69D, 0x80EF4 /* "object.cpp" */);
    note_free_memory();
    call_guest(w_read, fd, U32(rec), U16(rec + 4), 0);
    if (U16(g_color_shift)) sprite_shift_colors(rec);
    gptr slot = g_shared_data + 4 * U8(rec + 0x0E);
    if (U32(slot) && U8(g_skip_unsaved) && U8(rec + 0x0E)) {
        U32(rec) = U32(slot);                           /* the new buffer is not freed */
        U8(rec + 0x0F) = 1;
        U32(g_shared_count)++;
        U32(g_records_loaded)--;
    } else if (U8(g_skip_unsaved)) {
        U32(slot) = U32(rec);
    }
    U32(g_records_loaded)++;
    U16(g_shared_next) = 0xFFFF;
}
