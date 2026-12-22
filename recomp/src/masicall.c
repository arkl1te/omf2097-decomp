/* masicall.cpp - the game's interface to the MASI sound driver, rewritten from the recompiled code.
 *
 * MASI is a real-mode driver (loaded by FILE0001.EXE) that the game talks to through a parameter
 * block in conventional memory: byte 0 holds the interrupt the driver hooks, byte 1 the function
 * number, and the parameters and results follow from offset 2. The game fills the block and asks
 * the DOS extender (DPMI function 0300h) to raise that interrupt in real mode. In this port the
 * driver itself is replaced by runtime/masi.c.
 *
 * The game has three effect voices; g_voice_channel[] maps each to the MASI channel playing it.
 * Music is loaded into numbered slots, each with a 44-byte MASI handle in g_music_handles[].
 */
#include <stdlib.h>

#include "guest.h"

/* Layout of the MASI parameter block (at the address in g_masi_block). */
enum {
    BLOCK_VECTOR = 0,          /* interrupt the driver listens on */
    BLOCK_FUNCTION = 1,        /* function number for the next call */
    BLOCK_PARAMS = 2,          /* parameters in, status out */
};

enum {
    MUSIC_HANDLE_SIZE = 0x2C,  /* MASI music handle */
    SAMPLE_DESC_SIZE = 0x60,   /* MASI sample descriptor */
    MUSIC_PARAMS_SIZE = 8,     /* extra parameters for "play music" */
};

enum { OPT_MUSIC = 1, OPT_SOUND = 2 };       /* g_options bits */

#define GAME_OPTIONS U8(g_options)
#define SOUND_READY U8(g_sound_ready)
#define VOICE_CHANNEL(v) I32(g_voice_channel + 4 * (v))
#define MASI_BLOCK_ADDR U32(g_masi_block)

static int sound_enabled(void) { return (GAME_OPTIONS & OPT_SOUND) && SOUND_READY; }
static int music_enabled(void) { return (GAME_OPTIONS & OPT_MUSIC) && SOUND_READY; }
static gptr params(void) { return MASI_BLOCK_ADDR + BLOCK_PARAMS; }

/* ---- driver calls ---------------------------------------------------------------- */

/* Invoke MASI function `function` through DPMI "simulate real-mode interrupt". The DPMI request
   goes through the C library's int386x() with register blocks kept in globals. */
void masi_call(uint32_t function) {
    gptr block = MASI_BLOCK_ADDR;
    ICOUNT(103);
    memset(mem + g_masi_rmcall, 0, 0x32);            /* real-mode registers: all zero */
    U8(block + BLOCK_FUNCTION) = (uint8_t)function;

    U32(g_masi_regs + 0) = 0x300;                    /* eax: simulate real-mode interrupt */
    U32(g_masi_regs + 8) = 0;                        /* ecx: no stack words to copy */
    U16(g_masi_regs + 4) = U8(block + BLOCK_VECTOR); /* bx: the interrupt (bh = 0: no reset) */
    U32(g_masi_regs + 20) = g_masi_rmcall;           /* edi: the real-mode call structure */
    U16(g_masi_sregs + 0) = cpu.ds;                  /* es */
    call_guest(w_int386x, 0x31, g_masi_regs, g_masi_regs, g_masi_sregs);
}

void masi_init(void) { masi_call(0x01); }
void masi_fn03(void) { masi_call(0x03); }
void masi_fn05(void) { masi_call(0x05); }
void masi_stop_music(void) { masi_call(0x10); }

/* 02h: driver presence/version, a 32-bit value; non-zero aborts start-up. */
uint32_t masi_detect(void) {
    gptr block = MASI_BLOCK_ADDR;
    masi_call(0x02);
    return ((uint32_t)U16(block + 4) << 16) + U16(block + 2);
}

/* 04h: driver status; 0xFFFF means it is not initialised. */
uint32_t masi_status(void) {
    masi_call(0x04);
    return U16(params());
}

/* 0Ah: 1 when the driver cannot keep sample data and the game must hold its own copy. */
uint16_t masi_samples_in_game(void) {
    masi_call(0x0A);
    return U16(params());
}

void masi_fn0e(uint32_t a, uint32_t b) {
    U32(params()) = a;
    U32(params() + 4) = b;
    masi_call(0x0E);
}

/* 06h: load a PSM module. The driver fills in a music handle; returns 0 or an error code. */
uint32_t masi_load_music(gptr name, gptr handle, uint32_t flags) {
    gptr p = params();
    gmemcpy(p, name, (uint32_t)strlen(gstr(name)) + 1);
    U32(p + 0x51) = flags;
    masi_call(0x06);
    gmemcpy(handle, p + 0x64, MUSIC_HANDLE_SIZE);
    EDX = p;    /* the original returns with EDX pointing at the parameters (it is not preserved) */
    return U16(p);
}

/* 07h: release a loaded module. */
void masi_free_music(gptr handle) {
    gmemcpy(params(), handle, MUSIC_HANDLE_SIZE);
    masi_call(0x07);
}

/* 0Fh: start a module; returns the driver's status byte. */
int8_t masi_play_music(gptr handle, gptr play_params) {
    gptr p = params();
    gmemcpy(p, handle, MUSIC_HANDLE_SIZE);
    gmemcpy(p + MUSIC_HANDLE_SIZE, play_params, MUSIC_PARAMS_SIZE);
    masi_call(0x0F);
    EDX = p;    /* not preserved by the original either */
    return I8(p);
}

/* 08h: load `descriptor`'s sample data from offset `file_offset` of file `name`. The driver
   updates the descriptor (where it keeps the data); returns 0 or an error code. */
uint32_t masi_load_sample(gptr name, gptr descriptor, uint32_t file_offset) {
    gptr block = MASI_BLOCK_ADDR;
    gmemcpy(block + 0x66, name, (uint32_t)strlen(gstr(name)) + 1);
    gmemcpy(block + 4, descriptor, SAMPLE_DESC_SIZE);
    U32(block + 2 + 0xC8) = file_offset;
    masi_call(0x08);
    gmemcpy(descriptor, block + 4, SAMPLE_DESC_SIZE);
    return U16(block + 2);
}

/* 09h: release a sample. */
void masi_free_sample(gptr descriptor) {
    gmemcpy(params(), descriptor, SAMPLE_DESC_SIZE);
    masi_call(0x09);
}

/* 13h: play a sample as described (volume, pan, rate are in the descriptor); returns the channel. */
uint16_t masi_play_sample(gptr descriptor) {
    gptr block = MASI_BLOCK_ADDR;
    gmemcpy(block + 4, descriptor, SAMPLE_DESC_SIZE);
    masi_call(0x13);
    gmemcpy(descriptor, block + 4, SAMPLE_DESC_SIZE);
    return U16(block + 2);
}

void masi_stop_channel(uint32_t channel) {
    U16(params()) = (uint16_t)channel;
    masi_call(0x14);
}

void masi_set_channel_volume(uint32_t channel, uint32_t volume) {
    U16(params()) = (uint16_t)channel;
    U16(params() + 2) = (uint16_t)volume;
    masi_call(0x15);
}

void masi_set_channel_pan(uint32_t channel, uint32_t pan) {
    U16(params()) = (uint16_t)channel;
    U16(params() + 2) = (uint16_t)pan;
    masi_call(0x16);
}

void masi_set_channel_rate(uint32_t channel, uint32_t rate) {
    U16(params()) = (uint16_t)channel;
    U32(params() + 2) = rate;
    masi_call(0x18);
}

void masi_set_music_volume(uint32_t volume) {
    U16(params()) = (uint16_t)volume;
    masi_call(0x1B);
}

void masi_set_sfx_volume(uint32_t volume) {
    U16(params()) = (uint16_t)volume;
    masi_call(0x1C);
}

/* ---- finding the driver ------------------------------------------------------------ */

static int ascii_lower(int c) { return c >= 'A' && c <= 'Z' ? c + 0x20 : c; }

static int equal_ignoring_case(const char *a, const char *b) {
    while (ascii_lower((unsigned char)*a) == ascii_lower((unsigned char)*b)) {
        if (!*a) return 1;
        a++, b++;
    }
    return 0;
}

/* Index of the command-line argument equal to `name` (ignoring case), or 0. */
int32_t find_argument(gptr name) {
    int32_t argc = I32(g_argc);
    gptr argv = U32(g_argv);
    for (int32_t i = 1; i < argc; i++)
        if (equal_ignoring_case(gstr(name), gstr(U32(argv + 4 * i)))) return i;
    return 0;
}

/* FILE0001.EXE passes "MASI <linear address of the parameter block>". */
void masi_parse_cmdline(void) {
    int32_t i = find_argument(0x81218 /* "MASI" */);
    U32(g_masi_present) = i != 0;
    if (!i) return;
    const char *text = gstr(U32(U32(g_argv) + 4 * (i + 1)));
    char *end;
    unsigned long address = strtoul(text, &end, 10);
    if (end != text) U32(g_masi_block) = (uint32_t)address;
}

/* ---- effect voices ------------------------------------------------------------------ */

/* Start the sample described by `descriptor`; returns the MASI channel, or -1 without sound. */
uint32_t voice_start(gptr descriptor) {
    if (!sound_enabled()) return 0xFFFFFFFF;
    return masi_play_sample(descriptor);
}

void voice_set_rate(uint32_t voice, uint32_t rate) {
    if (sound_enabled()) masi_set_channel_rate(U16(g_voice_channel + 4 * voice), rate);
}

/* `pan` runs from -100 (left) to 100 (right); the driver takes -124..124. */
void voice_set_pan(uint32_t voice, int32_t pan) {
    if (!sound_enabled()) return;
    int32_t p = pan * 125 / 100;
    if (U8(g_options2) & 1) p = -p;      /* swapped stereo */
    if (p <= -125) p = -124;
    if (p >= 125) p = 124;
    I32(g_last_pan) = p;
    masi_set_channel_pan(U16(g_voice_channel + 4 * voice), (uint32_t)(int16_t)p);
}

void voice_stop(uint32_t voice) {
    if (!sound_enabled()) return;
    masi_stop_channel(U16(g_voice_channel + 4 * voice));
    VOICE_CHANNEL(voice) = -1;
    U32(g_voice_priority + 4 * voice) = 0;
}

void voice_set_volume(uint32_t voice, uint32_t volume) {
    if (!sound_enabled()) return;
    masi_set_channel_volume(U16(g_voice_channel + 4 * voice), volume & 0xFFFF);
    U32(g_last_volume) = volume;
}

/* Whether the voice's sample is still within its playing time. */
uint32_t voice_is_playing(uint32_t voice) {
    int32_t now = (int32_t)(uint32_t)get_ticks();
    if (!sound_enabled()) return 0;
    return now <= I32(g_voice_end_tick + 4 * voice) && now >= I32(g_voice_start_tick + 4 * voice);
}

/* ---- samples --------------------------------------------------------------------------- */

/* Load one effect from SOUNDS.DAT into the driver. */
uint32_t sample_load_masi(uint32_t file_offset, gptr descriptor) {
    if (!sound_enabled()) return 0;
    return masi_load_sample(0x81121 /* "sounds.dat" */, descriptor, file_offset);
}

void sample_free_masi(gptr descriptor) {
    if (sound_enabled()) masi_free_sample(descriptor);
}

/* ---- music -------------------------------------------------------------------------------- */

#define MUSIC_PLAYING U32(g_music_playing)   /* bit per slot */
#define MUSIC_LOADED U32(g_music_loaded)     /* bit per slot */

void music_stop(uint32_t slot) {
    if (!music_enabled()) return;
    uint32_t bit = 1u << (slot & 31);
    if (MUSIC_PLAYING & bit) {
        MUSIC_PLAYING ^= bit;
        masi_stop_music();
    }
}

void music_unload(uint32_t slot) {
    if (!music_enabled()) return;
    uint32_t bit = 1u << (slot & 31);
    if (MUSIC_PLAYING & bit) {
        MUSIC_PLAYING ^= bit;
        masi_stop_music();
    }
    if (MUSIC_LOADED & bit) {
        MUSIC_LOADED ^= bit;
        masi_free_music(g_music_handles + MUSIC_HANDLE_SIZE * slot);
    }
}

/* The current song's slot may cap the volume. */
void music_set_volume(uint32_t volume) {
    if (!music_enabled()) return;
    uint32_t max = U32(g_music_max_volume + 4 * U8(g_music_slot));
    if (volume > max) volume = max;
    masi_set_music_volume(volume & 0xFFFF);
}

void sfx_set_volume(uint32_t volume) {
    if (sound_enabled()) masi_set_sfx_volume(volume & 0xFFFF);
}

/* Start the song in `slot` (after applying the volume settings, 0..9 times 25, capped by the
   song's maximum). Returns the driver's status, or 0 when nothing was started. */
int32_t music_play(uint32_t slot) {
    if (!music_enabled()) return 0;
    uint32_t bit = 1u << (slot & 31);
    if (MUSIC_PLAYING & bit) return 0;
    if (!slot) return 0;
    U8(g_music_slot) = (uint8_t)slot;
    if (SOUND_READY) {
        if (GAME_OPTIONS & OPT_MUSIC) {
            uint32_t setting = U8(g_music_volume_setting);
            int32_t volume = (int16_t)(setting < 10 ? setting * 25 : 0xFF);
            cpu.iflag = 0;
            if (music_enabled()) {
                uint32_t max = U32(g_music_max_volume + 4 * U8(g_music_slot));
                masi_set_music_volume(((uint32_t)volume > max ? max : (uint32_t)volume) & 0xFFFF);
            }
            cpu.iflag = 1;
            IRQ_POLL();
            cpu.df = 0;
        }
        if (GAME_OPTIONS & OPT_SOUND) {
            uint32_t setting = U8(g_sfx_volume_setting);
            int32_t volume = (int16_t)(setting < 10 ? setting * 25 : 0xFF);
            if (sound_enabled()) masi_set_sfx_volume((uint32_t)volume & 0xFFFF);
        }
    }
    if (MUSIC_PLAYING) {
        MUSIC_PLAYING = 0;
        masi_stop_music();
        MUSIC_PLAYING = 0;
    }
    int32_t status = masi_play_music(g_music_handles + MUSIC_HANDLE_SIZE * slot, 0x8112c /* "MAINSONG" */);
    MUSIC_PLAYING |= 1u << (slot & 31);
    return status;
}

/* Free a sample's data (and the driver's copy, if it has one). */
void sample_release(gptr sample) {
    if ((U8(sample + 0x12) & 2) && (U8(sample + 0x12) & 4)) {
        sample_free_masi(U32(sample + 8));
        U8(sample + 0x12) &= 0xFB;
    }
    if (U32(sample + 8)) call_guest(w_free, U32(sample + 8), 0, 0, 0);
    U32(sample + 8) = 0;
    U8(sample + 0x12) &= 0xFD;
}

/* Re-apply the menu's music and effects volumes (settings 0..9, times 25). */
void sound_apply_volumes(void) {
    if (!SOUND_READY) return;
    if (GAME_OPTIONS & OPT_MUSIC) {
        uint32_t setting = U8(g_music_volume_setting);
        cpu.iflag = 0;
        music_set_volume((uint32_t)(int16_t)(setting < 10 ? setting * 25 : 0xFF));
        cpu.iflag = 1;
        IRQ_POLL();
        cpu.df = 0;
    }
    if (GAME_OPTIONS & OPT_SOUND) {
        uint32_t setting = U8(g_sfx_volume_setting);
        sfx_set_volume((uint32_t)(int16_t)(setting < 10 ? setting * 25 : 0xFF));
    }
}

/* Schedule a volume change for an effect voice (see sound_update). */
void voice_set_fade(int32_t voice, uint32_t delay, uint32_t target) {
    if (voice == -1) return;
    U32(g_voice_fade_delay + 4 * (uint32_t)voice) = delay;
    U32(g_voice_fade_target + 4 * (uint32_t)voice) = target;
    U8(g_voice_fade_done + (uint32_t)voice) = 0;
}

/* Load again every song marked in g_music_wanted. */
void music_reload_all(void) {
    for (int16_t i = 0; i < 16; i++) {
        uint32_t bit = 1u << (i & 31);
        if (U32(g_music_wanted) & bit) call_guest(music_load, (uint32_t)(int32_t)i, (uint32_t)(int32_t)i, bit, bit);
    }
    note_free_memory();
}

/* Scale music and effects volume (as set in the options, 0..9 or full) by level/64. */
void sound_set_level(uint32_t unused, int32_t level_arg) {
    (void)unused;
    int32_t level = (int16_t)level_arg;
    if (level >= 64) level = 64;
    if (level < 0) level = 0;
    if (!U8(g_sound_ready)) return;
    if (U8(g_options) & 1) {
        uint32_t v = U8(g_music_volume_setting) < 10 ? U8(g_music_volume_setting) * 25u : 0xFF;
        music_set_volume((uint32_t)((int32_t)(int16_t)v * level >> 6));
    }
    if (U8(g_options) & 2) {
        uint32_t v = U8(g_sfx_volume_setting) < 10 ? U8(g_sfx_volume_setting) * 25u : 0xFF;
        sfx_set_volume((uint32_t)((int32_t)(int16_t)v * level >> 6));
    }
}

/* Volume an effect voice slides to (see sound_update). */
void voice_set_volume_target(int32_t voice, uint32_t volume) {
    if (voice != -1) U32(g_voice_volume_target + 4 * (uint32_t)voice) = volume;
}

/* Make an effect voice pan with a player's position (player 0 or 1). */
void voice_set_pan_source(int32_t voice, uint32_t player) {
    if (voice != -1) U32(g_voice_pan_source + 4 * (uint32_t)voice) = player + 1;
}

/* Stop the three effect voices. */
void voices_stop_all(void) {
    for (int32_t v = 0; v < 3; v++) {
        if (VOICE_CHANNEL(v) != -1) voice_stop((uint32_t)v);
        VOICE_CHANNEL(v) = -1;
    }
}

/* Unload every song not marked in g_music_wanted. */
void music_unload_unwanted(void) {
    for (int16_t i = 0; i < 16; i++)
        if (!(U32(g_music_wanted) & (1u << i))) music_unload((uint32_t)(int32_t)i);
}

/* Unload all songs; it is an error if any stays loaded. */
void music_unload_all(void) {
    for (int16_t i = 0; i < 16; i++) music_unload((uint32_t)(int32_t)i);
    if (MUSIC_LOADED) call_guest(fatal_error, 0x81142 /* "ERROR" */, 0x185, 0x81135 /* "masicall.cpp" */, 0);
}

/* Start the current screen's song (the signed byte at +0x0D, 0..15) unless it already plays. */
void screen_music_start(void) {
    gptr screen = U32(g_buttons);
    if (!screen) return;
    int32_t song = I8(screen + 0x0D);
    if (song >= 16 || song < 0) return;
    if (!(MUSIC_PLAYING & (1u << song))) music_play((uint32_t)song);
}

/* Effects held in game memory (mode 1): release the three voice sample descriptors. */
void voice_samples_release(void) {
    if (!(GAME_OPTIONS & OPT_SOUND) || U8(g_samples_in_game) != 1) return;
    for (uint32_t i = 0; i < 3; i++) {
        U32(g_voice_samples + i * SAMPLE_DESC_SIZE + 0x36) = 20000;
        sample_free_masi(g_voice_samples + i * SAMPLE_DESC_SIZE);
    }
}

/* Sound table (SOUNDS.DAT): 300 entries of 20 bytes, flags at +0x12 (bit 0: wanted,
   bit 1: loaded, bit 2: held by MASI), data at +8. */
#define SOUND_ENTRY(i) (g_sound_table + (uint32_t)(i) * 0x14)

/* Clear a sound entry. */
gptr sound_entry_init(gptr e) {
    memset(mem + e, 0, 0x14);
    return e;
}

/* Release a sound entry's data. */
gptr sound_entry_free(gptr e) {
    if (U8(g_samples_in_game) == 2 && U32(e + 8)) sample_free_masi(U32(e + 8));
    if ((U8(e + 0x12) & 2) && (U8(e + 0x12) & 4)) {
        sample_free_masi(U32(e + 8));
        U8(e + 0x12) &= 0xFB;
    }
    if (U32(e + 8)) call_guest(w_free, U32(e + 8), 0, 0, 0);
    U32(e + 8) = 0;
    U8(e + 0x12) &= 0xFD;
    return e;
}

/* Mark the sounds listed (`count` sound numbers, 0 = none) as wanted. */
void sounds_mark_wanted(gptr list, uint32_t count) {
    for (int16_t i = 0; (int32_t)i < (int32_t)(uint8_t)count; i++) {
        uint8_t id = U8(list + i);
        if (id) U8(SOUND_ENTRY(id) + 0x12) |= 1;
    }
}

/* Total data size of the wanted sounds (from the SOUNDS.DAT offset table). */
uint32_t sounds_wanted_size(void) {
    uint32_t total = 0;
    for (int16_t i = 0; i < 0x12B; i++)
        if (U8(SOUND_ENTRY(i) + 0x12) & 1)
            total += U32(g_sound_offsets + 4 * (uint32_t)i + 4) - U32(g_sound_offsets + 4 * (uint32_t)i);
    return total;
}

/* No sound card, or a Gravis UltraSound? (Both need no sample memory of our own.) */
uint16_t sound_card_is_none_or_ultrasound(void) {
    uint32_t none = call_guest(sound_card_is_none, 0, 0, 0, 0);
    if ((uint16_t)none) return (uint16_t)none;
    return (uint16_t)call_guest(sound_card_is_ultrasound, 0, 0, 0, 0);
}

/* Software mixer: add `count` samples of src, scaled by g_mix_volume (8 bits kept), into dst
   in reverse order - unless g_mix_mode is set. */
void mix_add_reversed(uint32_t count, gptr src, gptr dst) {
    if (U8(g_mix_mode)) return;
    for (uint32_t k = 0; k < count; k++) U8(dst + count - 1 - k) += (uint8_t)(U8(src + k) * U8(g_mix_volume));
}

/* Add `count` samples of src, scaled by g_mix_volume, into dst. With g_mix_mode set, a sum
   that would pass g_mix_ceiling (counting in units of the volume above g_mix_floor) is
   limited to it. The last level seen stays in g_mix_last, its quotient in g_mix_units. */
void mix_add(uint32_t count, gptr src, gptr dst) {
    uint32_t last = U32(g_mix_last);
    for (uint32_t k = count; k-- > 0;) {
        uint8_t vol = U8(g_mix_volume);
        if (U8(g_mix_mode)) {
            uint32_t level = (uint32_t)U8(dst + k) - U8(g_mix_floor);
            last = level;
            if (level >= vol) {
                uint32_t units = level / vol;
                U32(g_mix_units) = units;
                if (U8(src + k) + units > U8(g_mix_ceiling)) {
                    U8(dst + k) += (uint8_t)((uint8_t)(U8(g_mix_ceiling) - (uint8_t)units) * vol);
                    continue;
                }
            }
        }
        U8(dst + k) += (uint8_t)(U8(src + k) * vol);
    }
    U32(g_mix_last) = last;
}

/* (Re)load sound `id` from SOUNDS.DAT into a fresh sample descriptor. */
void sound_load(uint32_t id) {
    if (!SOUND_READY) return;
    U32(g_sound_load_error) = 0;
    gptr e = SOUND_ENTRY(id);
    if (U32(e + 8)) {
        if ((U8(e + 0x12) & 2) && (U8(e + 0x12) & 4)) {
            sample_free_masi(U32(e + 8));
            U8(e + 0x12) &= 0xFB;
        }
        if (U32(e + 8)) call_guest(w_free, U32(e + 8), 0, 0, 0);
        U32(e + 8) = 0;
        U8(e + 0x12) &= 0xFD;
    }
    U32(e + 8) = mem_alloc(SAMPLE_DESC_SIZE);
    if (U32(e + 8)) memset(mem + U32(e + 8), 0, SAMPLE_DESC_SIZE);
    else fatal_message(0xA7, 0x303, 0x811D9 /* "masicall.cpp" */);
    uint32_t offset = U32(g_sound_offsets + 4 * id);
    call_guest(sample_load, e, offset, offset, id);
}

/* Number every sound entry and (re)load all the wanted ones. */
void sounds_load_wanted(void) {
    U32(g_sound_load_error) = 0;
    for (int16_t i = 1; i < 300; i++) {
        gptr e = SOUND_ENTRY(i);
        U32(e) = (uint32_t)(int32_t)i;
        if (!(U8(e + 0x12) & 1)) continue;
        if (U32(e + 8)) {
            if ((U8(e + 0x12) & 2) && (U8(e + 0x12) & 4)) {
                sample_free_masi(U32(e + 8));
                U8(e + 0x12) &= 0xFB;
            }
            if (U32(e + 8)) call_guest(w_free, U32(e + 8), 0, 0, 0);
            U32(e + 8) = 0;
            U8(e + 0x12) &= 0xFD;
        }
        U32(e + 8) = mem_alloc(SAMPLE_DESC_SIZE);
        if (U32(e + 8)) memset(mem + U32(e + 8), 0, SAMPLE_DESC_SIZE);
        else fatal_message(0xA7, 0x303, 0x811D9 /* "masicall.cpp" */);
        call_guest(sample_load, e, U32(g_sound_offsets + 4 * (uint32_t)i), SAMPLE_DESC_SIZE, (uint32_t)(int32_t)i);
    }
}

/* Release the data of all sounds and mark them as not wanted. */
void sounds_unload(void) {
    for (int i = 0; i < 300; i++) {
        gptr e = SOUND_ENTRY(i);
        if ((U8(e + 0x12) & 6) == 6) {
            sample_free_masi(U32(e + 8));
            U8(e + 0x12) &= 0xFB;
        }
        mem_free(U32(e + 8));
        U32(e + 8) = 0;
        U8(e + 0x12) &= 0xFC;
        mem_free_slot(e + 0x0C);
    }
}

/* Wait until the effect voices have finished (at most a second), then stop them. */
void voices_finish(void) {
    int32_t limit = (int16_t)get_ticks() + 100;
    bool done;
    do {
        done = true;
        for (uint32_t v = 0; v < 3; v++)
            if (voice_is_playing(v) && U32(g_voice_channel + 4 * v) != 0xFFFFFFFF) done = false;
        delay_ticks(20);
        if ((uint32_t)get_ticks() > (uint32_t)limit) done = true;
        if (!done) IRQ_POLL_AT(0x6975Fu);
    } while (!done);
    voices_stop_all();
}
