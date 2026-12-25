/* Shared runtime declarations (not used by generated code). */
#pragma once
#include <stdint.h>

#include "cpu.h"

/* Guest memory layout (linear addresses). Code/data objects sit at their LE link bases. */
#define BDA_BASE      0x00400u
#define PSP_BASE      0x08000u
#define ENV_BASE      0x08100u
#define VGA_BASE      0xA0000u
#define DOSMEM_BASE   0xC0000u      /* conventional-memory pool for DOS/DPMI 0100h blocks */
#define DOSMEM_END    0xF0000u
#define MASI_BLOCK    0x9E000u      /* MASI parameter block (normally owned by the real-mode loader) */
#define MASI_VECTOR   0x66
#define NET_BLOCK     0x9A000u      /* the network driver's block (normally owned by NETIPX.EXE or the like) */
#define NET_VECTOR    0x61
#define HEAP_BASE     0x01000000u   /* DPMI 0501h blocks */
#define HEAP_END      0x40000000u
#define HOST_VEC_BASE 0xFFF00000u   /* fake addresses standing for the default interrupt handlers */
#define IRQ_RET_MARK  0xFFFE0000u

#define SEL_CODE 0x0C
#define SEL_DATA 0x14
#define SEL_PSP  0x24
#define SEL_ENV  0x2C

_Noreturn void fatal(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void logmsg(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
extern int log_dos;

/* selectors (cpu.c) */
uint16_t sel_alloc(uint32_t base, uint32_t limit);
void sel_define(uint16_t sel, uint32_t base, uint32_t limit);
int sel_set_base(uint16_t sel, uint32_t base);
int sel_set_limit(uint16_t sel, uint32_t limit);
int sel_base(uint16_t sel, uint32_t *base);
void sel_free(uint16_t sel);

/* interrupts (dos.c) */
extern uint32_t pm_vec[256];
extern uint16_t pm_vec_sel[256];
int host_vector_target(uint32_t t);
void dos_init(const char *game_dir, const char *cmdline);
void raise_interrupt(int vec);
void lines_reset(void);                                   /* see cpu.c */
void lines_dump(void);
uint32_t dos_open_files(void);                            /* bit mask of handles */
uint32_t heap_top(void);                                  /* end of the DPMI heap so far (never falls) */
uint32_t heap_used(void);                                 /* bytes in use */
uint64_t heap_changes(void);                              /* counts every allocation and free */
int heap_free(uint32_t addr);
void note_write(uint32_t addr, uint32_t len);   /* service wrote guest memory (for snapshot replay) */
void host_path(const char *dos, char *out, size_t n);   /* DOS name -> file in the game folder */
uint32_t heap_alloc(uint32_t size);                       /* guest memory from the DPMI heap */

/* self-test (selftest.c): while it runs, everything a function does outside guest memory (ports,
   interrupts, sound driver calls) is noted, to compare the original with the hand-written version */
extern int selftest_active;
#ifdef OMF_TRACE
#define SELFTEST selftest_active
#else
#define SELFTEST 0
#endif
void selftest_run(void);                  /* the test named by OMF_SELFTEST, once */
void selftest_enter(uint32_t addr);      /* the game enters a function: OMF_SELFTEST_IN */
void selftest_note(const char *what, uint32_t a, uint32_t b, const void *data, uint32_t len);
void selftest_keep_file(const char *path);       /* the game is about to change a file */
void selftest_masi(uint8_t fn);          /* stands in for the sound driver */
void selftest_net(uint16_t command);     /* and for the network driver */
int selftest_key(int take, uint16_t *key);
int selftest_clock(uint32_t *ticks);     /* the BIOS tick count, if the test has its own; else returns 0 */
int selftest_malloc_fails(uint32_t size);
int selftest_open_fails(void);
bool selftest_retrace(void);             /* whether the screen is in its retrace: compares the picture then */
uint8_t selftest_joystick(int start);    /* what port 0x201 reads */
void selftest_divide_error(void);        /* the same for a division by zero */
void selftest_fatal(uint32_t text, uint32_t line, uint32_t file);        /* the game stopped with an error: ends the call */
int dos_host_file(int handle);           /* the host's descriptor of an open DOS handle */
void dos_close_others(uint32_t keep);    /* close the handles not in the bit mask */
void kbd_set_data(uint8_t code);         /* what port 0x60 reads */

/* sound (masi.c) */
void masi_hle_init(void);
void masi_stats(int *sample_count, int *song_count);     /* loaded at the moment */
void masi_hle_call(uint8_t fn);
void masi_ring_out(void);                /* let the effects end by themselves */
void masi_effects_fade(bool on);         /* let those that start from now on die away, such as thunder */

/* network (net.c) */
void net_driver_start(void);
void net_driver_call(void);

/* Discord (discord.c) */
#define DISCORD_ACTIVITY_SIZE 2048
bool discord_start(bool visible);
void discord_show(const char *activity);

/* devices (io.c) */
void io_init(void);
uint64_t now_ns(void);
void clock_hold(uint64_t at);
void host_halos(uint32_t *picture);
void kbd_push_scancode(uint8_t sc);
void kbd_key(int code, int down);
void kbd_set_typematic(unsigned delay_ms, unsigned period_ms);
void idle_until_next_tick(void);
void vga_set_mode(int mode);
int vga_mode(void);
void vga_render(uint8_t *rgba, int *w, int *h);     /* rgba must hold 640*480*4 bytes */
void vga_fade(const int16_t *picture, int top, int bottom, int to, int level);
void vga_palette_set(int idx, uint8_t r, uint8_t g, uint8_t b);
void vga_palette_get(int idx, uint8_t *r, uint8_t *g, uint8_t *b);
uint32_t vga_origin(void);
extern volatile int quit_requested;

/* host front end (host.c) */
void host_present(void);
void guard_check(void);                 /* OMF_GUARD: runtime/hooks.c */
uint64_t host_elapsed_ms(void);          /* since the start of the program */
void host_pump(void);
void host_idle_wait(void);
