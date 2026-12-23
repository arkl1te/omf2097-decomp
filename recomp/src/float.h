/* The game's floating point arithmetic, by the C library's own routines so that the results round
   the same way. They count their own cost. */
#pragma once
#include "guest.h"

static inline uint64_t dbl_bits(double d) { uint64_t v; memcpy(&v, &d, 8); return v; }
static inline double dbl_call(void (*fn)(void), uint64_t a, uint64_t b) {
    uint32_t low = call_guest(fn, (uint32_t)a, (uint32_t)(a >> 32), (uint32_t)b, (uint32_t)(b >> 32));
    uint64_t v = (uint64_t)call_guest_edx << 32 | low;
    double d;
    memcpy(&d, &v, 8);
    return d;
}
static inline uint32_t flt_bits(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }
static inline float flt_call(void (*fn)(void), uint32_t a, uint32_t b) {
    uint32_t v = call_guest(fn, a, b, 0, 0);
    float f;
    memcpy(&f, &v, 4);
    return f;
}
#define FLT(a) (*(f32a *)(mem + (uint32_t)(a)))         /* a float in guest memory */

static inline double dbl_from_int(int32_t n) { return dbl_call(w_int_to_double, (uint32_t)n, 0); }
static inline double dbl_from_uint(uint32_t n) { return dbl_call(w_uint_to_double, n, 0); }
static inline double dbl_from_flt(float f) { return dbl_call(w_float_to_double, flt_bits(f), 0); }
static inline double dbl_mul(double a, double b) { return dbl_call(w_double_mul, dbl_bits(a), dbl_bits(b)); }
static inline double dbl_div(double a, double b) { return dbl_call(w_double_div, dbl_bits(a), dbl_bits(b)); }
static inline double dbl_add(double a, double b) { return dbl_call(w_double_add, dbl_bits(a), dbl_bits(b)); }
static inline double dbl_sub(double a, double b) { return dbl_call(w_double_sub, dbl_bits(a), dbl_bits(b)); }
static inline double dbl_sin(double a) { return dbl_call(w_sin, dbl_bits(a), 0); }
static inline double dbl_cos(double a) { return dbl_call(w_cos, dbl_bits(a), 0); }
static inline int32_t dbl_to_int(double d) { return (int32_t)call_guest(w_double_to_int, (uint32_t)dbl_bits(d), (uint32_t)(dbl_bits(d) >> 32), 0, 0); }
static inline uint32_t dbl_to_uint(double d) { return call_guest(w_double_to_uint, (uint32_t)dbl_bits(d), (uint32_t)(dbl_bits(d) >> 32), 0, 0); }

static inline float flt_from_int(int32_t n) { return flt_call(w_int_to_float, (uint32_t)n, 0); }
static inline float flt_from_uint(uint32_t n) { return flt_call(w_uint_to_float, n, 0); }
static inline float flt_from_dbl(double d) { return flt_call(w_double_to_float, (uint32_t)dbl_bits(d), (uint32_t)(dbl_bits(d) >> 32)); }
static inline float flt_mul(float a, float b) { return flt_call(w_float_mul, flt_bits(a), flt_bits(b)); }
static inline float flt_div(float a, float b) { return flt_call(w_float_div, flt_bits(a), flt_bits(b)); }
static inline float flt_add(float a, float b) { return flt_call(w_float_add, flt_bits(a), flt_bits(b)); }
static inline float flt_sub(float a, float b) { return flt_call(w_float_sub, flt_bits(a), flt_bits(b)); }
static inline int32_t flt_to_int(float f) { return (int32_t)call_guest(w_float_to_int, flt_bits(f), 0, 0, 0); }

/* 24.8 fixed point, as positions and speeds use. */
static inline int32_t dbl_to_fixed(double d) { return dbl_to_int(dbl_mul(d, 256.0)); }
static inline int32_t fixed_mul(int32_t a, int32_t b) { return (int32_t)((int64_t)a * b >> 8); }
