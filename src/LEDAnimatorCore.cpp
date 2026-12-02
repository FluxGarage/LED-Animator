// FluxGarage LED Animator: engine, module geometry and color helpers.
// The geometry and math match the LED Animator preview in the browser.
// Copyright (C) 2026 Dennis Hoelscher, FluxGarage. Licensed under the GNU GPL v3 or later, see LICENSE.txt.

#include "LEDAnimatorCore.h"
#include "LEDAnimatorMath.h"

// ---------- Geometry ----------
// Same schematic layout as the browser preview (units of the preview drawing).
// Sizes of a module, cached with their inverses: divisions and atan2 are slow on 8-bit boards.
void LedAnimatorCore::locate(uint16_t s) const {
  uint16_t start = 0;
  uint8_t mi = 0;
  while (mi < moduleCount - 1 && s >= start + modules[mi].numLeds) { start += modules[mi].numLeds; mi++; }
  const LedModule& m = modules[mi];
  uint16_t n = m.numLeds;
  float w, h, maxR;
  switch (m.family) {
    case LA_SINGLE: w = h = 13; maxR = 1e-6f; break;
    case LA_STICK: w = (n - 1) * 7.5f + 11; h = 11; maxR = (n - 1) * 7.5f / 2; break;
    case LA_MATRIX: w = h = (m.cols - 1) * 8 + 11; maxR = (m.cols - 1) * 8 / 2.0f * 1.41421356f; break;
    case LA_RING: { float r = n * 8 / (2 * LA_PI); w = h = (r + 5.5f) * 2; maxR = r; break; }
    default: { float R = n == 7 ? 14 : 11; w = h = R * 2; maxR = n == 7 ? 8.5f : 5.5f; }   // jewel
  }
  cMi = mi; cStart = start; cN = n;
  cW = w; cH = h; cIW = 1 / w; cIH = 1 / h; cIMaxR = 1 / maxR;
}

LedInfo LedAnimatorCore::info(uint16_t s, bool angle) const {
  if (!cN || s < cStart || s >= cStart + cN) locate(s);
  const LedModule& m = modules[cMi];
  LedInfo l;
  uint16_t i = s - cStart, n = m.numLeds;
  l.li = i; l.ln = n; l.mi = cMi;
  l.spread = m.family == LA_JEWEL || m.family == LA_MATRIX || m.family == LA_STICK;
  float x, y;
  switch (m.family) {
    case LA_SINGLE: x = y = 6.5f; break;
    case LA_STICK: x = 5.5f + i * 7.5f; y = 5.5f; break;
    case LA_MATRIX: {
      uint8_t c = m.cols, row = i / c, k = i % c;
      uint8_t col = ((m.order & LA_ZIGZAG) && (row & 1)) ? c - 1 - k : k;
      if (m.order & LA_TOPRIGHT) col = c - 1 - col;
      x = 5.5f + col * 8; y = 5.5f + row * 8; break; }
    case LA_RING: {
      float r = n * 8 / (2 * LA_PI), ro = r + 5.5f;
      float a = -LA_PI / 2 + (float)i / n * 2 * LA_PI;
      x = ro + cosf(a) * r; y = ro + sinf(a) * r; break; }
    default: { // jewel: center first, then the outer LEDs clockwise from the top
      uint8_t outer = n == 7 ? 6 : 3;
      float r = n == 7 ? 8.5f : 5.5f, R = n == 7 ? 14 : 11;
      if (n == 7 && i == 0) { x = y = R; }
      else {
        uint8_t k = n == 7 ? i - 1 : i;
        float a = -LA_PI / 2 + (float)k / outer * 2 * LA_PI;
        x = R + cosf(a) * r; y = R + sinf(a) * r;
      }
    }
  }
  l.nx = x * cIW; l.ny = y * cIH;
  float dx = x - cW / 2, dy = y - cH / 2;
  l.r = n == 1 ? 0 : sqrtf(dx * dx + dy * dy) * cIMaxR;
  l.a = angle ? la_fmod(atan2f(dx, -dy) * (1 / (2 * LA_PI)) + 1, 1) : 0;
  return l;
}

LedInfo LedFrame::info(uint16_t i, bool angle) const { return core->info(offset + i, angle); }
void LedFrame::set(uint16_t i, float r, float g, float b) { core->setColor(offset + i, r, g, b); }

// ---------- Engine ----------
void LedAnimatorCore::init(const LedModule* m, uint8_t count) {
  modules = m; moduleCount = count; total = 0; cN = 0;
  for (uint8_t k = 0; k < count; k++) total += m[k].numLeds;
}

void LedAnimatorCore::startEffect(LedEffect& e, uint16_t r) {
  fx = &e; repeats = r; et = 0; active = true;
  lastMs = millis() + lostMs; lastFrame = 0;
  fx->reset();
}

void LedAnimatorCore::stopEffect() {
  active = false;
  clearAll();
}

void LedAnimatorCore::clearAll() {
  for (uint16_t i = 0; i < total; i++) writePixel(i, 0, 0, 0);
  showPixels();
}

// Gamma correction: squares the brightness but keeps any non-zero value above zero.
// Makes fades look smooth on real LEDs (the preview shows the corrected look).
static uint8_t gammaDim(uint8_t x) {
  if (x == 0) return 0;
  return (uint8_t)(((uint16_t)x * x) >> 8) + 1;
}

void LedAnimatorCore::setColor(uint16_t s, float r, float g, float b) {
  if (s >= total) return;
  float c[3] = { r, g, b };
  if (shiftDeg != 0) la_shiftHue(c, shiftDeg);
  uint8_t o[3];
  for (uint8_t k = 0; k < 3; k++) {
    float v = c[k] * bright;
    v = v < 0 ? 0 : v > 1 ? 1 : v;
    o[k] = gammaDim((uint8_t)(v * 255 + 0.5f));
  }
  writePixel(s, o[0], o[1], o[2]);
}

void LedAnimatorCore::update() {
  if (!active || !fx) return;
  uint32_t now = millis() + lostMs;
  if (now - lastFrame < 16) return;           // about 60 frames per second, no delay()
  lastFrame = now;
  float dt = (float)(now - lastMs);
  // Big LED setups can take longer than 100 ms per frame on 8-bit boards: the effect still keeps its
  // speed (fewer frames), only a pause of more than a second (blocking code) is not caught up.
  if (dt > 1000) dt = 1000;
  lastMs = now;
  dt *= fx->speed;
  et += dt;

  // one-shot effects stop after their repeats
  uint32_t cyc = fx->cycleMs();
  if (cyc && repeats != LOOP_FOREVER && et >= (float)cyc * repeats) { stopEffect(); return; }

  drawAt(et, dt);
}

void LedAnimatorCore::drawAt(float ms, float dt) {
  if (!fx) return;
  shiftDeg = fx->shiftDegrees();
  bright = fx->brightness;
  LedFrame f;
  f.core = this; f.t = ms; f.dt = dt;
  bool perModule = fx->scopeFixed() || fx->scope == PER_MODULE;
  if (perModule) {
    uint16_t start = 0;
    for (uint8_t k = 0; k < moduleCount; k++) {
      f.offset = start; f.n = modules[k].numLeds;
      fx->run(f);
      start += modules[k].numLeds;
    }
  } else {
    f.offset = 0; f.n = total;
    fx->run(f);
  }
  showPixels();
}

// ---------- Color helpers ----------
void la_hsv(float h, float s, float v, float* out) {
  h = la_fmod(la_fmod(h, 1) + 1, 1);
  int i = (int)floorf(h * 6);
  float f = h * 6 - i, p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s);
  switch (i % 6) {
    case 0: out[0] = v; out[1] = t; out[2] = p; break;
    case 1: out[0] = q; out[1] = v; out[2] = p; break;
    case 2: out[0] = p; out[1] = v; out[2] = t; break;
    case 3: out[0] = p; out[1] = q; out[2] = v; break;
    case 4: out[0] = t; out[1] = p; out[2] = v; break;
    default: out[0] = v; out[1] = p; out[2] = q;
  }
}

void la_shiftHue(float* c, float deg) {
  float mx = max(c[0], max(c[1], c[2])), mn = min(c[0], min(c[1], c[2])), d = mx - mn;
  if (d < 1e-6f || mx <= 0) return;
  float h = mx == c[0] ? la_fmod((c[1] - c[2]) / d, 6) : mx == c[1] ? (c[2] - c[0]) / d + 2 : (c[0] - c[1]) / d + 4;
  la_hsv(h / 6 + deg / 360, d / mx, mx, c);
}

float la_rnd(int32_t seed) {
  uint32_t x = (uint32_t)seed;
  x = ((x >> 16) ^ x) * 0x45d9f3bUL;
  x = ((x >> 16) ^ x) * 0x45d9f3bUL;
  x = (x >> 16) ^ x;
  return (x >> 8) / 16777216.0f;
}

void LedEffectColor::mainColor(float* c) {
  if (color >= COLOR_WHITE) { c[0] = c[1] = c[2] = 1; return; }
  la_hsv(color / 256.0f, 1, 1, c);
}
