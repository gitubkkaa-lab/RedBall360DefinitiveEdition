// Portable replacement for the PSP VFPU math helpers this Box2D copy was written against.
#ifndef _pspmath_h_
#define _pspmath_h_
#include <math.h>
static inline float vfpu_sqrtf(float x) { return sqrtf(x); }
static inline float vfpu_asinf(float x) { return asinf(x); }
static inline float vfpu_atanf(float x) { return atanf(x); }
static inline float vfpu_atan2f(float y, float x) { return atan2f(y, x); }
static inline void vfpu_sincos(float r, float *s, float *c) { *s = sinf(r); *c = cosf(r); }
#endif
