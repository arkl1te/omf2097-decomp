/* PC hardware seen through I/O ports: PIT, PIC, keyboard controller, VGA, joystick, Sound Blaster stub. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "os.h"
#include "runtime.h"

int poll_counter = 1;
uint32_t poll_addr;
volatile int quit_requested;

static uint64_t held_at;

/* Let the clock stand still at `at`, so that a picture that is drawn more than once is the same each time; 0 = it goes on. */
void clock_hold(uint64_t at) { held_at = at; }

uint64_t now_ns(void) {
    if (held_at) return held_at;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint64_t cycles_per_ms = 14500;  /* guest CPU speed limit, see cpu_throttle() */
static int particles_cost_time;         /* OMF_PARTICLE_COST=1: no work is free, as in the original */
static int loading_costs_time;          /* OMF_LOADING_COST=1: the same for loading */

/* ---- PIT ----------------------------------------------------------------- */
#define PIT_HZ 1193182ull
static struct {
    uint32_t reload;           /* channel 0 divisor (0 = 65536) */
    int write_lo;              /* lobyte/hibyte access state */
    uint8_t latch_lo;
    uint64_t next_tick_ns;
    uint8_t ch2_mode;
} pit = {65536, 0, 0, 0, 0};

static uint64_t pit_period_ns(void) {
    uint32_t r = pit.reload ? pit.reload : 65536;
    return r * 1000000000ull / PIT_HZ;
}

/* ---- PIC ------------------------------------------------------------------ */
static uint8_t pic_mask = 0xB8;          /* IRQ0, 1, 2, 6 enabled like a booted PC */
static uint8_t pic2_mask = 0xFF;

/* ---- keyboard controller --------------------------------------------------- */
static uint8_t kbd_queue[64];
static unsigned kbd_head, kbd_tail;
static uint8_t kbd_data;                 /* value at port 0x60 */
static int kbd_irq_pending;
static uint8_t port61;

void kbd_push_scancode(uint8_t sc) {
    unsigned nt = (kbd_tail + 1) % sizeof kbd_queue;
    if (nt == kbd_head) return;
    kbd_queue[kbd_tail] = sc;
    kbd_tail = nt;
}

/* A key press or release (set-1 code, >= 0x100 for E0-prefixed keys). Like a real keyboard,
   the most recently pressed key repeats while held (typematic). Host key-repeat events are not
   used: they arrive at the desktop's rate, quantised to frames.
   The menus (f_057970) drop an event equal to the previous one and idle for 3 ticks (~52 ms)
   after an empty poll, so each cursor step needs two polls that find a key. Any repeat rate
   slower than the game's poll loop (real keyboards top out at 30/s) beats against it and the
   cursor staggers between ~80 and ~130 ms steps. So the default period is short, and a repeat
   is only generated once the game has read the previous key, which keeps keys from piling up
   (and overshooting after release) in screens that read one key per poll. */
static int typ_code;
static uint64_t typ_next, typ_delay_ns = 500000000ull, typ_period_ns = 16000000ull;

static void kbd_push_code(int code, int down) {
    if (code & 0x100) kbd_push_scancode(0xE0);
    kbd_push_scancode((uint8_t)((code & 0x7F) | (down ? 0 : 0x80)));
}

void kbd_key(int code, int down) {
    if (!code) return;
    kbd_push_code(code, down);
    if (down) { typ_code = code; typ_next = now_ns() + typ_delay_ns; }
    else if (code == typ_code) typ_code = 0;
}

void kbd_set_typematic(unsigned delay_ms, unsigned period_ms) {
    typ_delay_ns = delay_ms * 1000000ull;
    typ_period_ns = (period_ms ? period_ms : 1) * 1000000ull;
}

static void kbd_typematic(uint64_t t) {
    if (!typ_code || t < typ_next) return;
    if (kbd_head != kbd_tail || RD16(BDA_BASE + 0x1A) != RD16(BDA_BASE + 0x1C)) return;
    kbd_push_code(typ_code, 1);
    typ_next = t + typ_period_ns;
}

/* Default IRQ1 handler: translate the scancode into the BIOS key buffer and shift flags. */
static const char sc_ascii[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 8, 9,
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 13, 0, 'a', 's',
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
    'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ', 0,
};
static const char sc_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 8, 9,
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', 13, 0, 'A', 'S',
    'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' ', 0,
};
static int kbd_e0;

void kbd_set_data(uint8_t code) {
    kbd_data = code;
    kbd_e0 = 0;
}

void bios_kbd_irq(void) {
    uint8_t sc = kbd_data;
    if (sc == 0xE0) { kbd_e0 = 1; return; }
    int e0 = kbd_e0;
    kbd_e0 = 0;
    uint8_t flags = RD8(BDA_BASE + 0x17);
    uint8_t code = sc & 0x7F;
    int up = sc & 0x80;
    uint8_t bit = code == 0x2A ? 0x02 : code == 0x36 ? 0x01 : code == 0x1D ? 0x04 : code == 0x38 ? 0x08 : 0;
    if (bit) {
        WR8(BDA_BASE + 0x17, up ? flags & ~bit : flags | bit);
        return;
    }
    if (up) return;
    char ch = (flags & 3) ? sc_shift[code] : sc_ascii[code];
    if (e0 || code >= 0x3B) ch = 0;             /* function, cursor and keypad keys */
    uint16_t key = (uint16_t)(code << 8 | (uint8_t)ch);
    uint16_t tail = RD16(BDA_BASE + 0x1C), nt = tail + 2;
    if (nt >= RD16(BDA_BASE + 0x82)) nt = RD16(BDA_BASE + 0x80);
    if (nt == RD16(BDA_BASE + 0x1A)) return;
    WR16(BDA_BASE + tail, key);
    WR16(BDA_BASE + 0x1C, nt);
}

/* ---- VGA ---------------------------------------------------------------------- */
static struct {
    uint8_t dac[256][3];
    uint8_t dac_widx, dac_ridx, dac_wcomp, dac_rcomp, dac_wbuf[3];
    uint8_t crtc[32], crtc_idx;
    uint8_t seq[8], seq_idx;
    uint8_t gc[16], gc_idx;
    uint8_t attr[32], attr_idx, attr_flip;
    uint8_t misc;
    int mode;
} vga;

static const uint8_t mode13_crtc[25] = {
    0x5F, 0x4F, 0x50, 0x82, 0x54, 0x80, 0xBF, 0x1F, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x9C, 0x0E, 0x8F, 0x28, 0x40, 0x96, 0xB9, 0xA3, 0xFF,
};

void vga_set_mode(int mode) {
    vga.mode = mode;
    WR8(BDA_BASE + 0x49, (uint8_t)mode);
    note_write(BDA_BASE + 0x49, 1);
    logmsg("video mode %02x", mode);
    if (mode == 0x13) {
        memcpy(vga.crtc, mode13_crtc, sizeof mode13_crtc);
        vga.seq[2] = 0x0F; vga.seq[4] = 0x0E;
        vga.attr[0x10] = 0x41; vga.attr[0x13] = 0;
        memset(mem + VGA_BASE, 0, 0x10000);
        note_write(VGA_BASE, 0x10000);
        /* default palette: just a grey ramp is enough before the game uploads its own */
        for (int i = 0; i < 256; i++) vga.dac[i][0] = vga.dac[i][1] = vga.dac[i][2] = (uint8_t)(i >> 2);
    }
}

int vga_mode(void) { return vga.mode; }

void vga_palette_set(int i, uint8_t r, uint8_t g, uint8_t b) {
    vga.dac[i & 255][0] = r & 63; vga.dac[i & 255][1] = g & 63; vga.dac[i & 255][2] = b & 63;
}

void vga_palette_get(int i, uint8_t *r, uint8_t *g, uint8_t *b) {
    *r = vga.dac[i & 255][0]; *g = vga.dac[i & 255][1]; *b = vga.dac[i & 255][2];
}

/* Scan out the chained 256-colour frame buffer the way the CRTC would: start address,
   line offset, pixel panning and the line-compare split all come from the registers. */
/* Fade a picture that is on the game's 320 x 200 screen in rows `top` to `bottom`, without changing the palette: its pixels are
   shown `level`/64 of the way to palette entry `to`. `picture` has the entry of each of its pixels, -1 for those that aren't part of
   it, and has to stay there; 0 = none. Where the screen has something else now, it isn't faded. */
static struct { const int16_t *picture; int top, bottom, to, level; } fade;
void vga_fade(const int16_t *picture, int top, int bottom, int to, int level) {
    fade.picture = level ? picture : NULL;
    fade.top = top, fade.bottom = bottom, fade.to = to, fade.level = level;
}

static uint32_t mix(uint32_t from, uint32_t to, int level) {
    uint32_t mixed = 0xFF000000u;
    for (int shift = 0; shift < 24; shift += 8) {
        int a = from >> shift & 0xFF, b = to >> shift & 0xFF;
        mixed |= (uint32_t)(a + (b - a) * level / 64) << shift;
    }
    return mixed;
}

void vga_render(uint8_t *rgba, int *w, int *h) {
    if (vga.mode != 0x13) { *w = 320; *h = 200; memset(rgba, 0, 320 * 200 * 4); return; }
    int width = (vga.crtc[1] + 1) * 4;
    int vde = vga.crtc[0x12] | ((vga.crtc[7] & 0x02) << 7) | ((vga.crtc[7] & 0x40) << 3);
    int scan_rep = (vga.crtc[9] & 0x1F) + 1;
    if (vga.crtc[9] & 0x80) scan_rep *= 2;
    int lines = (vde + 1) / scan_rep;
    if (width > 640) width = 640;
    if (lines > 480) lines = 480;
    int pitch = vga.crtc[0x13] * 8;
    uint32_t start = (((uint32_t)vga.crtc[0x0C] << 8) | vga.crtc[0x0D]) * 4;
    int line_cmp = vga.crtc[0x18] | ((vga.crtc[7] & 0x10) << 4) | ((vga.crtc[9] & 0x40) << 3);
    int pan = (vga.attr[0x13] & 7) >> 1;
    uint32_t pal[256];
    for (int i = 0; i < 256; i++) {
        uint32_t r = vga.dac[i][0] * 255 / 63, g = vga.dac[i][1] * 255 / 63, b = vga.dac[i][2] * 255 / 63;
        pal[i] = r | g << 8 | b << 16 | 0xFF000000u;
    }
    uint32_t addr = start;
    int split = 0;
    for (int y = 0; y < lines; y++) {
        if (!split && y * scan_rep > line_cmp) {     /* line compare: rest of the screen restarts at 0 */
            split = 1;
            addr = 0;
            if (vga.attr[0x10] & 0x20) pan = 0;
        }
        uint32_t *row = (uint32_t *)(rgba + (size_t)y * width * 4);
        for (int x = 0; x < width; x++) row[x] = pal[mem[VGA_BASE + ((addr + x + pan) & 0xFFFF)]];
        if (fade.picture && width == 320 && y >= fade.top && y < fade.bottom) {
            const int16_t *picture = fade.picture + (y - fade.top) * 320;
            for (int x = 0; x < 320; x++)
                if (picture[x] == mem[VGA_BASE + ((addr + x + pan) & 0xFFFF)]) row[x] = mix(row[x], pal[fade.to], fade.level);
        }
        addr += pitch;
    }
    *w = width;
    *h = lines;
}

/* The address of the pixel in the window's corner. */
uint32_t vga_origin(void) {
    return VGA_BASE + (((uint32_t)vga.crtc[0x0C] << 8) | vga.crtc[0x0D]) * 4 + ((vga.attr[0x13] & 7) >> 1);
}

/* Retrace timing for port 0x3DA: 70 Hz frames with a ~1.4 ms vertical blank.
   The game's retrace waits only poll until the retrace bit is set. On real hardware the work
   after each wait (palette upload over ISA, etc.) outlasted the retrace, so a fade step per
   wait meant one step per frame; native code would run a whole fade inside one blank. So each
   frame's retrace is reported once: after the guest has seen the bit set, it reads clear until
   the next frame. */
#define FRAME_NS 14268000ull
#define VBLANK_NS 1430000ull
static uint64_t t0;
static uint64_t last_frame_index;
static uint64_t retrace_seen = (uint64_t)-1;    /* frame whose retrace the guest already saw */

static uint8_t vga_status(void) {
    uint64_t t = now_ns() - t0;
    uint64_t phase = t % FRAME_NS, frame = t / FRAME_NS;
    static int hflip;
    hflip ^= 1;
    if (phase < FRAME_NS - VBLANK_NS || frame == retrace_seen) return (uint8_t)hflip;
    retrace_seen = frame;
    return 0x09;
}

/* Time until the next retrace the guest hasn't seen yet. */
static uint64_t until_next_retrace(uint64_t t) {
    uint64_t phase = (t - t0) % FRAME_NS, frame = (t - t0) / FRAME_NS;
    if (phase >= FRAME_NS - VBLANK_NS && frame != retrace_seen) return 0;
    if (phase >= FRAME_NS - VBLANK_NS) return 2 * FRAME_NS - VBLANK_NS - phase;
    return FRAME_NS - VBLANK_NS - phase;
}

/* ---- port dispatch --------------------------------------------------------------- */
static int warned[0x10000 / 8];
static void warn_port(const char *dir, uint16_t port, uint32_t v) {
    if (warned[port >> 3] & (1 << (port & 7))) return;
    warned[port >> 3] |= 1 << (port & 7);
    logmsg("unhandled port %s 0x%04x (value 0x%x)", dir, port, v);
}

static uint8_t in8(uint16_t port) {
    switch (port) {
    case 0x20: return 0;
    case 0x21: return pic_mask;
    case 0xA1: return pic2_mask;
    case 0x40: return (uint8_t)(now_ns() >> 10);
    case 0x60: return kbd_data;
    case 0x61: return port61;
    case 0x64: return kbd_head != kbd_tail ? 0x1D : 0x1C;
    case 0x201: return SELFTEST ? selftest_joystick(0) : 0xF0;                    /* no joystick axes, no buttons */
    case 0x3C1: return vga.attr[vga.attr_idx & 0x1F];
    case 0x3C5: return vga.seq[vga.seq_idx & 7];
    case 0x3C7: return 3;
    case 0x3C8: return vga.dac_widx;
    case 0x3C9: {
        uint8_t v = vga.dac[vga.dac_ridx][vga.dac_rcomp];
        if (++vga.dac_rcomp == 3) { vga.dac_rcomp = 0; vga.dac_ridx++; }
        return v;
    }
    case 0x3CC: return vga.misc;
    case 0x3CF: return vga.gc[vga.gc_idx & 15];
    case 0x3D5: return vga.crtc[vga.crtc_idx & 31];
    case 0x3DA: {
        vga.attr_flip = 0;
        IRQ_POLL();
#ifdef OMF_TRACE
        if (SELFTEST) return selftest_retrace() ? 0x09 : 0x00;     /* nobody looks: don't wait for real frames */
#endif
        uint8_t st = vga_status();
        /* A tight retrace-wait loop: sleep instead of spinning, but wake for the next timer tick. */
        static unsigned spins;
        if (st & 0x08) spins = 0;
        else if (++spins > 64) {
            spins = 0;
            uint64_t t = now_ns(), until = t + until_next_retrace(t);
#ifdef OMF_TRACE
            if (!snap_active())                          /* which holds the timer back */
#endif
            if (pit.next_tick_ns < until) until = pit.next_tick_ns;
            if (until > t + 200000) os_sleep(until - t);
            irq_check();
            st = vga_status();
        }
        return st;
    }
    }
    if (port >= 0x220 && port <= 0x28F) return 0xFF;   /* no Sound Blaster yet */
    warn_port("in", port, 0);
    return 0xFF;
}

/* Port reads are logged inside snapshot windows so difftest.py can replay them. */
#ifdef OMF_TRACE
#define LOG_IN(p, n, v) do { if (snap_active()) snap_port_read(p, n, v); } while (0)
#else
#define LOG_IN(p, n, v) ((void)0)
#endif
/* What DOSBox counts for reaching a port, besides the instruction (measured): the bus of an old PC is slow, and the game sends
   the palette and scrolls through it. Not for the wait for the retrace, which takes real time already. */
enum { PORT_RETRACE = 0x3DA, READ_CYCLES = 14, WRITE_CYCLES = 11 };
static void port_cost(uint16_t port, uint32_t cycles) { if (port != PORT_RETRACE) icount += cycles; }

uint8_t io_in8(uint16_t port) {
    port_cost(port, READ_CYCLES);
    uint8_t v = in8(port);
    LOG_IN(port, 1, v);
    return v;
}
uint16_t io_in16(uint16_t port) {
    uint16_t v = (uint16_t)(in8(port) | in8(port + 1) << 8);
    LOG_IN(port, 2, v);
    return v;
}
uint32_t io_in32(uint16_t port) {
    uint32_t v = in8(port) | (uint32_t)in8(port + 1) << 8 | (uint32_t)in8(port + 2) << 16 | (uint32_t)in8(port + 3) << 24;
    LOG_IN(port, 4, v);
    return v;
}

void io_out8(uint16_t port, uint8_t v) {
    port_cost(port, WRITE_CYCLES);
    if (SELFTEST) selftest_note("out", port, v, NULL, 0);
    switch (port) {
    case 0x20: case 0xA0: return;                /* EOI */
    case 0x21: pic_mask = v; return;
    case 0xA1: pic2_mask = v; return;
    case 0x43:
        if ((v & 0xC0) == 0) { pit.write_lo = 0; }
        else if ((v & 0xC0) == 0x80) pit.ch2_mode = v;
        return;
    case 0x40:
        if (!pit.write_lo) { pit.latch_lo = v; pit.write_lo = 1; }
        else {
            pit.reload = pit.latch_lo | (uint32_t)v << 8;
            pit.write_lo = 0;
            logmsg("PIT channel 0 reload %u (%.1f Hz)", pit.reload, (double)PIT_HZ / (pit.reload ? pit.reload : 65536));
        }
        return;
    case 0x42: return;
    case 0x61: port61 = v; return;
    case 0x201: if (SELFTEST) selftest_joystick(1); return;
    case 0x3C0:
        if (!vga.attr_flip) vga.attr_idx = v;
        else vga.attr[vga.attr_idx & 0x1F] = v;
        vga.attr_flip ^= 1;
        return;
    case 0x3C2: vga.misc = v; return;
    case 0x3C4: vga.seq_idx = v; return;
    case 0x3C5:
        vga.seq[vga.seq_idx & 7] = v;
        if ((vga.seq_idx & 7) == 4 && !(v & 0x08)) logmsg("warning: VGA chain-4 disabled (planar mode not emulated)");
        return;
    case 0x3C6: return;
    case 0x3C7: vga.dac_ridx = v; vga.dac_rcomp = 0; return;
    case 0x3C8: vga.dac_widx = v; vga.dac_wcomp = 0; return;
    case 0x3C9:
        vga.dac_wbuf[vga.dac_wcomp++] = v & 63;
        if (vga.dac_wcomp == 3) {
            memcpy(vga.dac[vga.dac_widx], vga.dac_wbuf, 3);
            vga.dac_wcomp = 0;
            vga.dac_widx++;
        }
        return;
    case 0x3CE: vga.gc_idx = v; return;
    case 0x3CF: vga.gc[vga.gc_idx & 15] = v; return;
    case 0x3D4: vga.crtc_idx = v; return;
    case 0x3D5: vga.crtc[vga.crtc_idx & 31] = v; return;
    }
    if (port >= 0x220 && port <= 0x28F) return;
    warn_port("out", port, v);
}

void io_out16(uint16_t port, uint16_t v) {
    io_out8(port, (uint8_t)v);
    io_out8(port + 1, (uint8_t)(v >> 8));
}

void io_out32(uint16_t port, uint32_t v) { io_out16(port, (uint16_t)v); io_out16(port + 2, (uint16_t)(v >> 16)); }

void io_init(void) {
    t0 = now_ns();
    if (getenv("OMF_CYCLES")) cycles_per_ms = strtoull(getenv("OMF_CYCLES"), NULL, 10);
    if (getenv("OMF_PARTICLE_COST")) particles_cost_time = atoi(getenv("OMF_PARTICLE_COST"));
#ifdef OMF_TRACE
    loading_costs_time = keep_mistakes;                 /* whole runs are compared with the original then */
#endif
    if (getenv("OMF_LOADING_COST")) loading_costs_time = atoi(getenv("OMF_LOADING_COST"));
    pit.next_tick_ns = t0 + pit_period_ns();
    vga_set_mode(0x03);
}

/* Called by hooks when the guest is just waiting for time to pass. */
void idle_until_next_tick(void) {
    if (getenv("OMF_NO_IDLE")) return;
    uint64_t t = now_ns(), until = pit.next_tick_ns;
    if (until > t + 20000000ull) until = t + 20000000ull;
    if (until > t + 100000) os_sleep(until - t);
    irq_check();
}

/* ---- CPU speed ---------------------------------------------------------------------------
   The game doesn't pace everything itself: a fight runs one game tick per loop pass as fast as
   the CPU allows (only lower speed settings add a delay), so its speed depended on the PC.
   Limit the guest to a fixed instruction rate the way DOSBox's fixed cycles do; 14500 cycles
   is the speed the OMF speedrunning community standardised on. Idle time isn't banked.
   OMF_CYCLES overrides it (cycles per millisecond as in DOSBox, 0 = unlimited); see cycles_per_ms.

   Not all of these cycles were the game's, so a counted instruction takes a little more than one. Measured in DOSBox-X with
   its Sound Blaster 16 and without a joystick, playing the same recordings: the sound driver mixes music and effects on the
   same CPU (about 5%), DOS4GW passes on timer interrupts and BIOS calls (1%), and copying a block takes 5 cycles for 4 items,
   not one for each (2%). Always the same, also without sound: network games need the same pace on both sides. */
#define CYCLES_PER_100_INSTRUCTIONS 108
static uint64_t vclock, vcount;          /* guest time implied by instructions run so far */

/* Drawing the window takes the game's processor away for up to a few milliseconds, 70 times per second. The guest may run faster
   afterwards until it has made up for that, or fights would get slower the more there is to see. */
static uint64_t drawing_ns;              /* what it hasn't made up for yet */

/* Work that is counted, but takes no guest time. */
int cost_free_depth;                     /* only of the work on particles, see cell_mark() in src/screen.c */
static int free_depth;                   /* of all */
static uint64_t free_count, free_from;   /* its instructions so far, and where the current part began */

static void free_begin(void) { if (!free_depth++) free_from = icount; }
static void free_end(void) { if (!--free_depth) free_count += icount - free_from; }

void cost_free_begin(void) {
    if (particles_cost_time) return;
    cost_free_depth++;
    free_begin();
}

void cost_free_end(void) {
    if (particles_cost_time) return;
    cost_free_depth--;
    free_end();
}

bool loading_is_fast(void) { return !loading_costs_time; }
void loading_begin(void) { if (!loading_costs_time) free_begin(); }
void loading_end(void) { if (!loading_costs_time) free_end(); }

static void cpu_throttle(void) {
    if (!cycles_per_ms || SELFTEST) return;      /* a self-test needs no pace */
    uint64_t t = now_ns(), count = (free_depth ? free_from : icount) - free_count;
    vclock += (count - vcount) * (CYCLES_PER_100_INSTRUCTIONS * 10000ull) / cycles_per_ms;
    vcount = count;
    enum { LATE = 300000 };              /* a busy guest can be so far behind when it looks at the clock */
    if (vclock >= t) drawing_ns = 0;
    else if (vclock + drawing_ns + (drawing_ns ? LATE : 0) < t) vclock = t, drawing_ns = 0;     /* it waits for something */
    if (vclock > t + 1000000) os_sleep(vclock - t);
}

/* ---- time-driven events --------------------------------------------------------------- */
/* Loop turns between two looks at the clock. Interrupts can only arrive then, so it also is how late
   they can be: a turn of a loop that waits for the timer may cost a few hundred instructions, and at
   2048 turns such waits ended more than a timer tick late. */
#define POLL_INTERVAL 256
static int in_check;

void irq_check(void) {
    poll_counter = POLL_INTERVAL;
    if (in_check) return;
    in_check = 1;
    cpu_throttle();
    uint64_t t = now_ns();
    if (getenv("OMF_COUNT_POLL")) {
        static uint32_t hist[4096][2];
        static uint64_t last;
        for (int i = 0; i < 4096; i++)
            if (hist[i][0] == poll_addr || !hist[i][0]) { hist[i][0] = poll_addr; hist[i][1]++; break; }
        if (t - last > 2000000000ull) {
            last = t;
            for (int k = 0; k < 4; k++) {
                int best = 0;
                for (int i = 1; i < 4096; i++) if (hist[i][1] > hist[best][1]) best = i;
                if (!hist[best][1]) break;
                logmsg("hot back-edge %06x: %u checks", hist[best][0], hist[best][1]);
                hist[best][1] = 0;
            }
            memset(hist, 0, sizeof hist);
        }
    }

    uint64_t frame = (t - t0) / FRAME_NS;
    if (frame != last_frame_index) {
        last_frame_index = frame;
        host_pump();
        host_present();
        enum { MOST = 12000000 };        /* when something has held up the window, that is lost */
        drawing_ns += now_ns() - t;
        if (drawing_ns > MOST) drawing_ns = MOST;
        guard_check();
    }
    if (quit_requested) { logmsg("quit requested"); _exit(0); }

#ifdef OMF_TRACE
    if (snap_active()) snap_check_time();
    if (snap_active() || SELFTEST) { in_check = 0; return; }    /* keep snapshot windows deterministic */
#endif
    kbd_typematic(t);
    if (cpu.iflag) {
        /* Keyboard: one scancode per interrupt, like the 8042. */
        if (!kbd_irq_pending && kbd_head != kbd_tail && !(pic_mask & 0x02)) {
            kbd_data = kbd_queue[kbd_head];
            kbd_head = (kbd_head + 1) % sizeof kbd_queue;
            kbd_irq_pending = 1;
        }
        if (kbd_irq_pending) {
            kbd_irq_pending = 0;
            in_check = 0;
            raise_interrupt(0x09);
            in_check = 1;
        }
        int ticks = 0;
        while (t >= pit.next_tick_ns && ticks < 4) {
            pit.next_tick_ns += pit_period_ns();
            ticks++;
            if (!(pic_mask & 0x01)) {
                in_check = 0;
                raise_interrupt(0x08);
                in_check = 1;
            }
        }
        if (t >= pit.next_tick_ns) pit.next_tick_ns = t + pit_period_ns();   /* drop backlog */
    }
    in_check = 0;
}
