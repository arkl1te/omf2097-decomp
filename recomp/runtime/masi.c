/* High-level replacement for the MASI sound interface (normally a real-mode driver
   reached through FILE0001.EXE). The game writes a function code at block+1 and
   parameters from block+2, then issues DPMI 0300h on the block's vector.

   Music: PSM modules rendered by libopenmpt. Effects: 8-bit unsigned PCM from SOUNDS.DAT,
   mixed here. Output goes to an SDL3 audio stream. */
#include <SDL3/SDL.h>
#include <libopenmpt/libopenmpt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"

#define B MASI_BLOCK
#define RATE 44100
#define MAX_SAMPLES 512
#define MAX_SONGS 16
#define VOICES 16
#define HANDLE_MAGIC 0x4D534300u     /* "\0CSM" + id in the music handle the game keeps */

/* Fields of the 0x60-byte sample descriptor the game passes to load/play. */
#define D_DATA   0x2D   /* dword: where MASI keeps the sample (guest address) */
#define D_LEN    0x36   /* dword: length in bytes */
#define D_PAN    0x43   /* byte */
#define D_VOL    0x44   /* byte: 0..127 */
#define D_RATE   0x45   /* word: playback rate in Hz */

static struct sample { uint32_t key; uint8_t *pcm; uint32_t len; } samples[MAX_SAMPLES];
static int nsamples;

static struct voice {
    const struct sample *s;
    uint64_t pos;          /* 32.32 fixed point */
    uint64_t step;
    int vol;               /* 0..127 */
    int pan;               /* -124..124 */
    int active;
} voices[VOICES];

static openmpt_module *songs[MAX_SONGS];
static openmpt_module *playing;
static int music_volume = 255, sfx_volume = 255;     /* 0..255, set by the game */
static SDL_AudioStream *stream;
static SDL_Mutex *lock;
static int log_masi;

static void guest_name(uint32_t a, char *out, size_t n) {
    size_t i = 0;
    for (; i + 1 < n && RD8(a + i); i++) out[i] = (char)RD8(a + i);
    out[i] = 0;
}

static uint8_t *read_file(const char *dos_name, size_t *len) {
    char path[1400];
    host_path(dos_name, path, sizeof path);
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc((size_t)n);
    if (fread(d, 1, (size_t)n, f) != (size_t)n) { free(d); d = NULL; }
    fclose(f);
    *len = (size_t)n;
    return d;
}

/* ---- mixer ------------------------------------------------------------------- */
static void SDLCALL mix(void *ud, SDL_AudioStream *st, int additional, int total) {
    (void)ud; (void)total;
    static int16_t music[4096 * 2];
    static int32_t acc[4096 * 2];
    int frames = additional / 4;
    while (frames > 0) {
        int n = frames > 4096 ? 4096 : frames;
        memset(acc, 0, sizeof acc[0] * 2 * n);
        SDL_LockMutex(lock);
        if (playing) {
            size_t got = openmpt_module_read_interleaved_stereo(playing, RATE, (size_t)n, music);
            for (size_t i = 0; i < 2 * got; i++) acc[i] = music[i] * music_volume / 255;
        }
        for (int v = 0; v < VOICES; v++) {
            struct voice *vc = &voices[v];
            if (!vc->active) continue;
            int g = vc->vol * sfx_volume / 255;                  /* 0..127 */
            int gl = g * (124 - vc->pan) / 124, gr = g * (124 + vc->pan) / 124;   /* 0..254 */
            for (int i = 0; i < n; i++) {
                uint32_t idx = (uint32_t)(vc->pos >> 32);
                if (idx >= vc->s->len) { vc->active = 0; break; }
                int x = (int)vc->s->pcm[idx] - 128;
                acc[2 * i] += x * gl;
                acc[2 * i + 1] += x * gr;
                vc->pos += vc->step;
            }
        }
        SDL_UnlockMutex(lock);
        static int16_t out[4096 * 2];
        for (int i = 0; i < 2 * n; i++) {
            int32_t v = acc[i];
            out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        SDL_PutAudioStreamData(st, out, n * 4);
        frames -= n;
    }
}

void masi_hle_init(void) {
    memset(mem + B, 0, 0x200);
    WR8(B, MASI_VECTOR);
    log_masi = getenv("OMF_LOG_MASI") != NULL;
    if (getenv("OMF_NO_SOUND")) return;
    /* Headless test runs stay silent unless an SDL audio driver (e.g. "disk") is chosen. */
    if (getenv("OMF_HEADLESS") && !getenv("SDL_AUDIO_DRIVER")) return;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { logmsg("audio disabled: %s", SDL_GetError()); return; }
    lock = SDL_CreateMutex();
    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, RATE};
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, NULL);
    if (!stream) { logmsg("audio disabled: %s", SDL_GetError()); return; }
    SDL_ResumeAudioStreamDevice(stream);
    logmsg("audio: %s", SDL_GetCurrentAudioDriver());
}

/* ---- MASI functions ------------------------------------------------------------- */
static void load_music(void) {
    char name[96];
    guest_name(B + 2, name, sizeof name);
    size_t len;
    uint8_t *d = read_file(name, &len);
    openmpt_module *m = d ? openmpt_module_create_from_memory2(d, len, NULL, NULL, NULL, NULL, NULL, NULL, NULL) : NULL;
    free(d);
    int id = -1;
    for (int i = 0; i < MAX_SONGS && m; i++)
        if (!songs[i]) { songs[i] = m; id = i; break; }
    if (id < 0) {
        logmsg("masi: cannot load music %s", name);
        if (m) openmpt_module_destroy(m);
        WR16(B + 2, 2);
        return;
    }
    openmpt_module_set_repeat_count(m, -1);
    memset(mem + B + 2 + 0x64, 0, 0x2C);
    WR32(B + 2 + 0x64, HANDLE_MAGIC | id);
    WR16(B + 2, 0);
    if (log_masi) logmsg("masi: music %s -> song %d", name, id);
}

static int handle_song(uint32_t a) {
    uint32_t h = RD32(a);
    if ((h & 0xFFFFFF00u) != HANDLE_MAGIC || (h & 0xFF) >= MAX_SONGS) return -1;
    return (int)(h & 0xFF);
}

static void load_sample(void) {
    char name[96];
    guest_name(B + 0x66, name, sizeof name);
    uint32_t desc = B + 4;
    uint32_t len = RD32(desc + D_LEN), offset = RD32(B + 2 + 0xC8);
    static uint8_t *file;
    static size_t file_len;
    static char file_name[96];
    if (!file || strcasecmp(file_name, name)) {
        free(file);
        file = read_file(name, &file_len);
        snprintf(file_name, sizeof file_name, "%s", name);
    }
    if (!file || offset + len > file_len || nsamples == MAX_SAMPLES) {
        logmsg("masi: cannot load sample %s @%u (%u bytes)", name, offset, len);
        WR16(B + 2, 2);
        return;
    }
    /* Keep a guest-visible copy too: the game reads it back when it manages samples itself. */
    uint32_t key = heap_alloc(len ? len : 1);
    memcpy(mem + key, file + offset, len);
    note_write(key, len);
    struct sample *s = &samples[nsamples++];
    s->key = key;
    s->len = len;
    s->pcm = malloc(len ? len : 1);
    memcpy(s->pcm, file + offset, len);
    WR32(desc + D_DATA, key);
    WR16(B + 2, 0);
    if (log_masi) logmsg("masi: sample @%u len %u rate %u -> %06x", offset, len, RD16(desc + D_RATE), key);
}

static const struct sample *find_sample(uint32_t key) {
    for (int i = 0; i < nsamples; i++)
        if (samples[i].key == key) return &samples[i];
    return NULL;
}

static uint64_t rate_step(uint32_t hz) { return ((uint64_t)hz << 32) / RATE; }

static void play_sample(void) {
    uint32_t desc = B + 4;
    const struct sample *s = find_sample(RD32(desc + D_DATA));
    int ch = -1;
    if (s) {
        for (int v = 0; v < VOICES; v++)
            if (!voices[v].active) { ch = v; break; }
        if (ch < 0) ch = 0;
        struct voice *vc = &voices[ch];
        vc->s = s;
        vc->pos = 0;
        vc->step = rate_step(RD16(desc + D_RATE));
        vc->vol = RD8(desc + D_VOL);
        vc->pan = (int8_t)RD8(desc + D_PAN);
        vc->active = 1;
    }
    WR16(B + 2, (uint16_t)(ch < 0 ? 0xFFFF : ch));
    if (log_masi) logmsg("masi: play %06x vol %d pan %d rate %u -> ch %d", RD32(desc + D_DATA), RD8(desc + D_VOL),
                         (int8_t)RD8(desc + D_PAN), RD16(desc + D_RATE), ch);
}

void masi_hle_call(uint8_t fn) {
    if (lock) SDL_LockMutex(lock);
    uint16_t a1 = RD16(B + 2), a2 = RD16(B + 4);
    switch (fn) {
    case 0x01: case 0x03: case 0x05: case 0x0E:
        WR16(B + 2, 0);
        break;
    case 0x02: WR16(B + 2, 0); WR16(B + 4, 0); break;     /* driver present */
    case 0x04: WR16(B + 2, 0); break;
    case 0x06: load_music(); break;
    case 0x07: {                                         /* free music */
        int id = handle_song(B + 2);
        if (id >= 0) {
            if (playing == songs[id]) playing = NULL;
            openmpt_module_destroy(songs[id]);
            songs[id] = NULL;
        }
        break;
    }
    case 0x08: load_sample(); break;
    case 0x09: WR16(B + 2, 0); break;                    /* free sample: copies stay valid */
    case 0x0A: WR16(B + 2, 0); break;                    /* samples stay with the driver */
    case 0x0F: {                                         /* play music */
        int id = handle_song(B + 2);
        if (id >= 0) {
            openmpt_module_set_position_seconds(songs[id], 0);
            playing = songs[id];
        }
        WR8(B + 2, id >= 0 ? 0 : 1);
        if (log_masi) logmsg("masi: play song %d", id);
        break;
    }
    case 0x10: playing = NULL; break;                    /* stop music */
    case 0x13: play_sample(); break;
    case 0x14: if (a1 < VOICES) voices[a1].active = 0; break;
    case 0x15: if (a1 < VOICES) voices[a1].vol = a2 > 127 ? 127 : a2; break;
    case 0x16: if (a1 < VOICES) voices[a1].pan = (int16_t)a2; break;
    case 0x18: if (a1 < VOICES && RD32(B + 4)) voices[a1].step = rate_step(RD32(B + 4)); break;
    case 0x1B: music_volume = a1 > 255 ? 255 : a1; break;
    case 0x1C: sfx_volume = a1 > 255 ? 255 : a1; break;
    default:
        WR16(B + 2, 0);
        break;
    }
    if (lock) SDL_UnlockMutex(lock);
    if (log_masi && fn != 0x13 && fn != 0x06 && fn != 0x08)
        logmsg("masi: fn %02x args %04x %04x %08x", fn, a1, a2, RD32(B + 4));
}
