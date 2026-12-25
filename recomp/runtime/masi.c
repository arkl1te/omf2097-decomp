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
#define FADE_IN 32           /* frames of ramp at a voice's start ... */
#define FADE_OUT 256         /* ... and when it is stopped early (~6 ms), so cuts don't click */
#define RING_OUT RATE        /* frames an effect may go on after its screen is gone */
#define MUSIC_FADE (RATE * 3 / 10)      /* frames in which music gets silent, at the fastest */
#define LIMIT 32000.0f       /* output limiter ceiling */
#define HANDLE_MAGIC 0x4D534300u     /* "\0CSM" + id in the music handle the game keeps */

/* Fields of the 0x60-byte sample descriptor the game passes to load/play. */
#define D_DATA   0x2D   /* dword: where MASI keeps the sample (guest address) */
#define D_LEN    0x36   /* dword: length in bytes */
#define D_PAN    0x43   /* byte */
#define D_VOL    0x44   /* byte: 0..127 */
#define D_RATE   0x45   /* word: playback rate in Hz */

/* Every sample loaded so far. The game frees and reloads its sounds for each match; they are kept
   and handed out again instead (a freed one may still be playing), so this holds at most one entry
   per sound of the game (300). */
static struct sample { uint32_t key; uint8_t *pcm; uint32_t len, offset; char file[96]; } samples[MAX_SAMPLES];
static int nsamples;

static struct voice {
    const struct sample *s;
    uint64_t pos;          /* 32.32 fixed point */
    uint64_t step;
    int vol;               /* 0..127 */
    int pan;               /* -124..124 */
    int active;
    int age;               /* frames played, for the fade-in */
    int fade;              /* frames left of a fade-out; 0 = none */
    int rings;             /* nobody controls it any more, see masi_ring_out: its volume includes sfx_volume, */
    int left;              /* and it is stopped after so many frames */
    int dies_away;         /* see masi_effects_fade */
    float low;             /* what is left of it without its high tones */
} voices[VOICES],
  tails[VOICES];           /* stopped voices still fading out */

static openmpt_module *songs[MAX_SONGS];
static openmpt_module *playing;
static int music_volume = 255, sfx_volume = 255;     /* 0..255, set by the game */
/* The game turns music down along with the progress of loading, which now takes a few ms only. So it follows its
   volume at a limited pace, and if it is stopped before it is silent, the rest of the fade is kept here. */
static float music_level = 255;
static int16_t music_rest[MUSIC_FADE * 2];
static int rest_at, rest_end;                        /* frames */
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

/* Not part of the original: thunder is loud for most of its sample and then ends quickly. Let it get quieter from soon after the start,
   and lose its high tones, as if it rolled away. */
static int effects_die_away;
static int die_away(struct voice *vc, int x) {
    const float LOUD = 0.12f, HIGHEST = 5000, LOWEST = 250;                    /* of its length; Hz */
    float part = ((float)(vc->pos >> 32) / (float)vc->s->len - LOUD) / (1 - LOUD);
    if (part < 0) part = 0;
    float tone = HIGHEST * SDL_powf(LOWEST / HIGHEST, part);
    vc->low += ((float)x - vc->low) * (1 - SDL_expf(-6.2832f * tone / RATE));
    return (int)(vc->low * SDL_powf(1 - part, 1.5f));
}
void masi_effects_fade(bool on) {
    if (lock) SDL_LockMutex(lock);
    effects_die_away = on;
    if (lock) SDL_UnlockMutex(lock);
}

static void mix_voice(struct voice *vc, int32_t *acc, int n) {
    int g = vc->rings ? vc->vol : vc->vol * sfx_volume / 255;                  /* 0..127 */
    int gl = g * (124 - vc->pan) / 124, gr = g * (124 + vc->pan) / 124;   /* 0..254 */
    for (int i = 0; i < n; i++) {
        uint32_t idx = (uint32_t)(vc->pos >> 32);
        if (idx >= vc->s->len) { vc->active = 0; break; }
        int x = (int)vc->s->pcm[idx] - 128;
        if (vc->dies_away) x = die_away(vc, x);
        if (vc->age < FADE_IN) x = x * vc->age++ / FADE_IN;
        if (vc->left && !--vc->left) vc->fade = FADE_OUT;
        if (vc->fade) {
            x = x * vc->fade / FADE_OUT;
            if (!--vc->fade) { vc->active = 0; break; }
        }
        acc[2 * i] += x * gl;
        acc[2 * i + 1] += x * gr;
        vc->pos += vc->step;
    }
}

/* Move a playing voice to the tails so it fades out instead of stopping dead. */
static void stop_voice(int ch) {
    if (!voices[ch].active) return;
    int t = 0;
    for (int i = 0; i < VOICES; i++) {
        if (!tails[i].active) { t = i; break; }
        if (tails[i].fade < tails[t].fade) t = i;
    }
    tails[t] = voices[ch];
    tails[t].fade = FADE_OUT;
    tails[t].left = 0;
    voices[ch].active = 0;
}

void masi_ring_out(void) {
    if (lock) SDL_LockMutex(lock);
    for (int i = 0; i < VOICES; i++) {
        struct voice *vc = &voices[i];
        if (!vc->active || vc->rings) continue;
        vc->vol = vc->vol * sfx_volume / 255;
        vc->rings = 1;
        vc->left = RING_OUT;
    }
    if (lock) SDL_UnlockMutex(lock);
}

/* The next frames of the song at its volume; at most 4096 at a time. Returns how many there were. */
static int read_music(int16_t *to, int n) {
    int got = (int)openmpt_module_read_interleaved_stereo(playing, RATE, (size_t)n, to);
    for (int i = 0; i < got; i++) {
        if (music_level > (float)music_volume) music_level -= 255.0f / MUSIC_FADE;
        if (music_level < (float)music_volume) music_level = (float)music_volume;
        to[2 * i] = (int16_t)((float)to[2 * i] * music_level / 255);
        to[2 * i + 1] = (int16_t)((float)to[2 * i + 1] * music_level / 255);
    }
    return got;
}

static void stop_music(void) {
    if (playing && stream && music_level > (float)music_volume) {
        rest_at = rest_end = 0;
        while (rest_end < MUSIC_FADE && music_level > (float)music_volume) {
            int got = read_music(music_rest + 2 * rest_end, SDL_min(MUSIC_FADE - rest_end, 1024));
            if (!got) break;
            rest_end += got;
        }
    }
    playing = NULL;
}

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
            int got = read_music(music, n);
            for (int i = 0; i < 2 * got; i++) acc[i] = music[i];
        }
        for (int i = 0; i < n && rest_at < rest_end; i++, rest_at++) {
            acc[2 * i] += music_rest[2 * rest_at];
            acc[2 * i + 1] += music_rest[2 * rest_at + 1];
        }
        for (int v = 0; v < VOICES; v++) {
            if (voices[v].active) mix_voice(&voices[v], acc, n);
            if (tails[v].active) mix_voice(&tails[v], acc, n);
        }
        SDL_UnlockMutex(lock);
        /* A single effect at full volume already reaches about full scale, so overlapping ones
           (a held menu key restarts the cursor sound every 80 ms) would clip hard and crackle.
           Limit instead: the gain drops at once to fit a peak and recovers over ~50 ms. */
        static int16_t out[4096 * 2];
        static float gain = 1.0f;
        for (int i = 0; i < n; i++) {
            float l = (float)acc[2 * i], r = (float)acc[2 * i + 1];
            float peak = SDL_max(SDL_fabsf(l), SDL_fabsf(r));
            if (peak * gain > LIMIT) gain = LIMIT / peak;
            l *= gain; r *= gain;
            gain += (1.0f - gain) * 0.00045f;
            out[2 * i] = (int16_t)SDL_clamp(l, -32768.0f, 32767.0f);
            out[2 * i + 1] = (int16_t)SDL_clamp(r, -32768.0f, 32767.0f);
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

/* MENU.PSM sweeps the sample offset of a looped sample (effect 0x29) up to 0x6400, far past
   the sample's 0x3290 bytes. MASI's mixer wraps such a start position into the loop, but
   libopenmpt drops the note, leaving 31 silent rows in each of four patterns. Rewrite those
   offsets in place to where the wrapped position lands. Instruments are tracked per channel
   in pattern storage order, which is also the play order of the game's songs. */
static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static void psm_wrap_offsets(uint8_t *d, size_t len) {
    struct { uint32_t start, end; } loops[256] = {{0, 0}};     /* by sample number; end 0 = no loop */
    if (len < 12 || memcmp(d, "PSM ", 4)) return;
    for (size_t p = 12; p + 8 <= len; p += 8 + le32(d + p + 4)) {
        const uint8_t *s = d + p + 8;
        if (memcmp(d + p, "DSMP", 4) || p + 8 + 0x42 > len || !(s[0] & 0x80)) continue;
        uint16_t n = s[0x34] | s[0x35] << 8;
        if (n < 256) { loops[n].start = le32(s + 0x3A); loops[n].end = le32(s + 0x3E); }
    }
    int ins[256];
    memset(ins, -1, sizeof ins);
    for (size_t p = 12; p + 8 <= len; p += 8 + le32(d + p + 4)) {
        size_t clen = le32(d + p + 4);
        if (memcmp(d + p, "PBOD", 4) || p + 8 + clen > len || clen < 10) continue;
        uint8_t *c = d + p + 8, *end = c + clen;
        uint8_t *r = c + (memcmp(c + 4, "PATT", 4) ? 8 : 12);
        unsigned rows = r[0] | r[1] << 8;
        r += 2;
        for (unsigned row = 0; row < rows && r + 2 <= end; row++) {
            unsigned rs = r[0] | r[1] << 8;
            if (rs < 2 || r + rs > end) break;
            uint8_t *e = r + 2, *rend = r + rs;
            while (e + 2 <= rend) {
                uint8_t fl = e[0], ch = e[1];
                e += 2;
                if (fl & 0x80) e++;
                if (fl & 0x40) { if (e >= rend) break; ins[ch] = *e++; }
                if (fl & 0x20) e++;
                if (fl & 0x10) {
                    if (e + 2 > rend) break;
                    uint8_t cmd = *e;
                    e += 2;
                    if (cmd != 0x29) continue;
                    /* 24-bit offset: the param byte plus two more. */
                    if (e + 2 > rend) break;
                    uint32_t off = e[-1] | e[0] << 8 | e[1] << 16;
                    if (ins[ch] >= 0 && loops[ins[ch]].end > loops[ins[ch]].start && off >= loops[ins[ch]].end) {
                        uint32_t ls = loops[ins[ch]].start, ll = loops[ins[ch]].end - ls;
                        off = ls + (off - ls) % ll;
                        e[-1] = (uint8_t)off; e[0] = (uint8_t)(off >> 8); e[1] = (uint8_t)(off >> 16);
                    }
                    e += 2;
                }
            }
            r += rs;
        }
    }
}

/* ---- MASI functions ------------------------------------------------------------- */
static void load_music(void) {
    char name[96];
    guest_name(B + 2, name, sizeof name);
    size_t len;
    uint8_t *d = read_file(name, &len);
    if (d) psm_wrap_offsets(d, len);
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
    for (int i = 0; i < nsamples; i++)
        if (samples[i].offset == offset && samples[i].len == len && !strcasecmp(samples[i].file, name)) {
            WR32(desc + D_DATA, samples[i].key);
            WR16(B + 2, 0);
            if (log_masi) logmsg("masi: sample @%u len %u rate %u -> %06x again", offset, len, RD16(desc + D_RATE), samples[i].key);
            return;
        }
    static uint8_t *file;
    static size_t file_len;
    static char file_name[96];
    if (!file || strcasecmp(file_name, name)) {
        free(file);
        file = read_file(name, &file_len);
        snprintf(file_name, sizeof file_name, "%s", name);
    }
    /* A guest-visible copy too: the game reads it back when it manages samples itself. */
    uint32_t key = 0;
    if (file && (uint64_t)offset + len <= file_len && nsamples < MAX_SAMPLES) key = heap_alloc(len ? len : 1);
    if (!key) {
        logmsg("masi: cannot load sample %s @%u (%u bytes), %d loaded", name, offset, len, nsamples);
        WR16(B + 2, 2);
        return;
    }
    memcpy(mem + key, file + offset, len);
    note_write(key, len);
    struct sample *s = &samples[nsamples++];
    s->key = key;
    s->len = len;
    s->offset = offset;
    snprintf(s->file, sizeof s->file, "%s", name);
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

void masi_stats(int *sample_count, int *song_count) {
    *sample_count = nsamples;
    *song_count = 0;
    for (int i = 0; i < MAX_SONGS; i++) *song_count += songs[i] != NULL;
}

static uint64_t rate_step(uint32_t hz) { return ((uint64_t)hz << 32) / RATE; }

static void play_sample(void) {
    uint32_t desc = B + 4;
    const struct sample *s = find_sample(RD32(desc + D_DATA));
    /* Hand out channels round-robin. The game stops a voice's channel when its own estimate of
       the play time runs out, which can be after the mixer has already finished the sample; a
       freed channel reused at once would then cut off the new sound (e.g. "You Win" after an
       explosion). Rotating keeps a stale stop on a long-idle channel. */
    static int next_ch;
    int ch = -1;
    if (s) {
        for (int i = 0; i < VOICES; i++) {
            int v = (next_ch + i) % VOICES;
            if (!voices[v].active) { ch = v; break; }
        }
        if (ch < 0) ch = next_ch;
        next_ch = (ch + 1) % VOICES;
        stop_voice(ch);
        struct voice *vc = &voices[ch];
        vc->s = s;
        vc->pos = 0;
        vc->age = 0;
        vc->fade = 0;
        vc->rings = vc->left = 0;
        vc->dies_away = effects_die_away;
        vc->low = 0;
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
    if (SELFTEST) { selftest_masi(fn); return; }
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
            if (playing == songs[id]) stop_music();
            openmpt_module_destroy(songs[id]);
            songs[id] = NULL;
        }
        break;
    }
    case 0x08: load_sample(); break;
    case 0x09: WR16(B + 2, 0); break;                    /* free sample: kept for the next load */
    case 0x0A: WR16(B + 2, 0); break;                    /* samples stay with the driver */
    case 0x0F: {                                         /* play music */
        int id = handle_song(B + 2);
        if (id >= 0) {
            openmpt_module_set_position_seconds(songs[id], 0);
            playing = songs[id];
            music_level = (float)music_volume;
        }
        WR8(B + 2, id >= 0 ? 0 : 1);
        if (log_masi) logmsg("masi: play song %d", id);
        break;
    }
    case 0x10: stop_music(); break;                    /* stop music */
    case 0x13: play_sample(); break;
    case 0x14: if (a1 < VOICES) stop_voice(a1); break;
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
