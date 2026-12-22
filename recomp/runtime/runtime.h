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
uint32_t heap_top(void);
void note_write(uint32_t addr, uint32_t len);   /* service wrote guest memory (for snapshot replay) */
void host_path(const char *dos, char *out, size_t n);   /* DOS name -> file in the game folder */
uint32_t heap_alloc(uint32_t size);                       /* guest memory from the DPMI heap */

/* sound (masi.c) */
void masi_hle_init(void);
void masi_hle_call(uint8_t fn);

/* devices (io.c) */
void io_init(void);
uint64_t now_ns(void);
void kbd_push_scancode(uint8_t sc);
void kbd_key(int code, int down);
void kbd_set_typematic(unsigned delay_ms, unsigned period_ms);
void idle_until_next_tick(void);
void vga_set_mode(int mode);
int vga_mode(void);
void vga_render(uint8_t *rgba, int *w, int *h);     /* rgba must hold 640*480*4 bytes */
void vga_palette_set(int idx, uint8_t r, uint8_t g, uint8_t b);
void vga_palette_get(int idx, uint8_t *r, uint8_t *g, uint8_t *b);
extern volatile int quit_requested;

/* host front end (host.c) */
void host_present(void);
void host_pump(void);
void host_idle_wait(void);
