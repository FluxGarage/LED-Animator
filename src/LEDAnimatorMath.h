// FluxGarage LED Animator: small math and color helpers shared by the effects.
// They mirror the helpers of the browser preview, so both look the same.
// Copyright (C) 2026 Dennis Hoelscher, FluxGarage. Licensed under the GNU GPL v3 or later, see LICENSE.txt.

#ifndef FLUXGARAGE_LEDANIMATOR_MATH_H
#define FLUXGARAGE_LEDANIMATOR_MATH_H

#include <Arduino.h>
#include <math.h>

#define LA_PI 3.14159265f

// Remainder like JavaScript's % (keeps the sign of a)
static inline float la_fmod(float a, float b) { return fmodf(a, b); }
static inline float la_clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float la_sq(float v) { return v * v; }
static inline float la_cube(float v) { return v * v * v; }   // much faster than powf(v, 3) on 8-bit boards

void la_hsv(float h, float s, float v, float* out);          // h 0..1 (wraps), s and v 0..1
void la_shiftHue(float* c, float deg);                          // turns a color around the color wheel
float la_rnd(int32_t seed);                                     // repeatable pseudo-random 0..1

// Blends a color toward white (w = 0..1)
static inline void la_mixW(const float* c, float w, float* out) {
  for (uint8_t k = 0; k < 3; k++) out[k] = c[k] + (1 - c[k]) * w;
}
// Random number 0..1 for effects that don't need to be repeatable
static inline float la_random() { return random(0x7FFFFFFFL) / 2147483647.0f; }

#endif
