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
    int32_t now = (int32_t)call_guest(get_ticks, 0, 0, 0, 0);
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
