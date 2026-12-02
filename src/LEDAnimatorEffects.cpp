// FluxGarage LED Animator: the effects.
// Each effect is ported 1:1 from the browser preview, so the LEDs look like the preview.
// Times are in ms of effect time (already scaled by the effect's speed).
// Unused effects cost no flash memory: the linker removes every effect your sketch doesn't create.
// Copyright (C) 2026 Dennis Hoelscher, FluxGarage. Licensed under the GNU GPL v3 or later, see LICENSE.txt.

#include "LEDAnimatorCore.h"
#include "LEDAnimatorMath.h"

static inline void setScaled(LedFrame& f, uint16_t i, const float* c, float b) { f.set(i, c[0] * b, c[1] * b, c[2] * b); }

// ---------- Scanner ----------
// 2 s per back-and-forth at speed 1.0, linear tail behind the light.
void ScannerEffect::run(LedFrame& f) {
  float col[3]; mainColor(col);
  uint16_t N = f.n; float t = f.t, tl = tail + 1, head; bool fwd = true;
  if (bounce) {
    float ph = la_fmod(t, 2000) / 2000; fwd = ph < .5f;
    head = (fwd ? ph * 2 : 2 - ph * 2) * (N - 1);
  } else head = (la_fmod(t, 2000) / 2000) * N;           // runs around and wraps
  for (uint16_t i = 0; i < N; i++) {
    float d = i - head;
    if (!bounce) d = la_fmod(la_fmod(d, N) + N + N / 2.0f, N) - N / 2.0f;   // shortest way around the ring
    if (!fwd) d = -d;
    float b = 0;
    if (d >= 0) { if (d < 1) b = 1 - d; }
    else if (-d < tl) b = 1 - (-d) / tl;
    setScaled(f, i, col, b);
  }
}

// ---------- Thruster ----------
void ThrusterEffect::run(LedFrame& f) {
  for (uint16_t i = 0; i < f.n; i++) {
    float p1 = la_rnd(i) * 6.28f, p2 = la_rnd(i + 99) * 6.28f;
    float b = la_clamp01(.55f + .25f * sinf(f.t * .011f + p1) + .2f * sinf(f.t * .029f + p2));
    f.set(i, b, b * (.2f + .55f * b * b), b * b * b * .25f);
  }
}

// ---------- Raygun ----------
// Charge 1250 ms, then "shots" x white shot (120 ms) with 180 ms dips in between, afterglow 530 ms.
void RaygunEffect::run(LedFrame& f) {
  float burst = shots * 120.0f + (shots - 1) * 180.0f;
  float p = la_fmod(f.t, 1250 + burst + 530);
  for (uint16_t i = 0; i < f.n; i++) {
    if (p < 1250) {
      LedInfo l = f.info(i);
      float c = p / 1250, k = la_fmod(((float)l.li / l.ln) - la_fmod(c * c * 7, 1) + 1, 1);
      float dot = l.ln > 2 && k < 1.5f / l.ln ? .8f : 0;
      float b = min(1.0f, .08f + .45f * c * c + dot * c);
      f.set(i, b * .25f, b * .65f, b);
    } else if (p < 1250 + burst) {
      float s = la_fmod(p - 1250, 300);
      if (s < 120) f.set(i, 1, 1, 1);
      else { float e = 1 - (s - 120) / 180 * .6f, b = e * e; f.set(i, b * .35f, b * .85f, b); }
    } else { float e = 1 - (p - 1250 - burst) / 530, b = e * e; f.set(i, b * .35f, b * .85f, b); }
  }
}

// ---------- Blink ----------
void BlinkEffect::run(LedFrame& f) {
  float ph = la_fmod(f.t, 1000) / 1000;
  float b = ph < .45f ? 1 : ph < .5f ? 1 - (ph - .45f) / .05f : 0;
  float col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) setScaled(f, i, col, b);
}

// ---------- Rainbow ----------
void RainbowEffect::run(LedFrame& f) {
  float c[3];
  for (uint16_t i = 0; i < f.n; i++) { la_hsv((float)i / f.n - f.t * .00018f, 1, 1, c); f.set(i, c[0], c[1], c[2]); }
}

// ---------- Random ----------
// Random LEDs light up and fade out. Keeps its own color memory for the whole strand.
void RandomEffect::reset() { acc = 0; if (mem) memset(mem, 0, memN * 3); }
void RandomEffect::run(LedFrame& f) {
  uint16_t total = f.core->numLeds();
  if (!mem || memN != total) { free(mem); mem = (uint8_t*)calloc(total, 3); memN = mem ? total : 0; }
  if (!mem) return;
  float col[3]; mainColor(col);
  if (f.offset == 0) acc += f.dt;                 // advance once per frame, also when playing per module
  // a new LED about every 110 ms (per module when playing per module)
  float steps = 0; for (float a = acc; a > 110; a -= 110) steps++;
  if (f.offset + f.n >= total) while (acc > 110) acc -= 110;
  for (uint8_t s = 0; s < steps; s++) {
    uint16_t i = f.offset + random(f.n);
    float c[3];
    if (monochrome) { float b = .35f + .65f * la_random(); c[0] = col[0] * b; c[1] = col[1] * b; c[2] = col[2] * b; }
    else la_hsv(la_random(), 1, 1, c);
    for (uint8_t k = 0; k < 3; k++) mem[i * 3 + k] = (uint8_t)(c[k] * 255);
  }
  float k = expf(-f.dt / 380);
  for (uint16_t i = 0; i < f.n; i++) {
    uint8_t* m = mem + (f.offset + i) * 3;
    for (uint8_t j = 0; j < 3; j++) m[j] = (uint8_t)(m[j] * k);
    f.set(i, m[0] / 255.0f, m[1] / 255.0f, m[2] / 255.0f);
  }
}

// ---------- Firefly ----------
// Every 2.4 s a new round: "fireflies" (1-10) random LEDs glow up, each slightly delayed.
// Two rounds overlap, so the glow never stops completely.
void FireflyEffect::run(LedFrame& f) {
  float col[3]; mainColor(col);
  const float per = 2400; uint16_t N = f.n; uint8_t k = min((uint16_t)fireflies, N); if (k > 10) k = 10;
  uint16_t led[2][10]; float bri[2][10];
  for (uint8_t r = 0; r < 2; r++) {
    int32_t round = (int32_t)floorf(f.t / per) - r; float s = f.t - round * per;
    for (uint8_t q = 0; q < k; q++) {
      uint16_t l = (uint16_t)(la_rnd(round * 31 + q * 7) * N), tries = 0;
      bool used = true;
      while (used && tries++ <= N) { used = false; for (uint8_t u = 0; u < q; u++) if (led[r][u] == l) { used = true; l = (l + 1) % N; break; } }
      led[r][q] = l;
      float x = (s - la_rnd(round * 17 + q * 3) * 900) / 1300;   // glow lasts 1.3 s
      bri[r][q] = (x <= 0 || x >= 1) ? 0 : la_sq(sinf(x * LA_PI));
    }
  }
  for (uint16_t i = 0; i < N; i++) {
    float b = 0;
    for (uint8_t r = 0; r < 2; r++) for (uint8_t q = 0; q < k; q++) if (led[r][q] == i && bri[r][q] > b) b = bri[r][q];
    setScaled(f, i, col, b);
  }
}

// ---------- Plasma Glow ----------
void PlasmaGlowEffect::run(LedFrame& f) {
  float c[3];
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i);
    float v = sinf(i * .45f + f.t * .0021f) + sinf((l.nx * 3.1f + l.ny * 2.3f) * 2 + f.t * .0013f) + sinf(f.t * .0017f + l.li * .7f);
    float b = .45f + .55f * (.5f + .5f * sinf(v * 1.3f));
    la_hsv(.78f + .12f * v / 3, .85f, b, c);
    f.set(i, c[0], c[1], c[2]);
  }
}

// ---------- Time Machine ----------
// A light spins faster and faster, then flashes and glows out.
void TimeMachineEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 4200);
  for (uint16_t i = 0; i < f.n; i++) {
    if (p < 3300) {
      LedInfo l = f.info(i, true);
      float q = p / 3300, head = la_fmod(6 * powf(q, 2.6f), 1), tl = .08f + .55f * q;
      float d = la_fmod(head - l.a + 2, 1);
      float b = d < tl ? la_sq(1 - d / tl) : 0;
      b = min(1.0f, b + .12f * q + (l.r < .19f ? .6f * q * q : 0)); // .19, not .2: on a 16x16 matrix four LEDs sit exactly on .2
      f.set(i, b * (.25f + .75f * q), b * (.55f + .45f * q), b);
    } else if (p < 3450) f.set(i, 1, 1, 1);
    else { float e = la_sq(1 - (p - 3450) / 750); f.set(i, e, e * .6f, e * .15f); }
  }
}

// ---------- Lava Flow ----------
void LavaFlowEffect::run(LedFrame& f) {
  uint16_t N = f.n;
  for (uint16_t i = 0; i < N; i++) {
    LedInfo l = f.info(i);
    float v = sinf(i * .35f + f.t * .0007f) + sinf(l.nx * 4 - f.t * .0005f + l.li * .2f) + sinf(l.ny * 3.5f + f.t * .0009f);
    float b = .5f + .5f * sinf(v);
    float k = .3f + .7f * b, g = .06f + .5f * b * b;
    if (bubbles > 0) {
      // Lava bubbles: now and then an LED swells and "pops", then sinks back into the flow.
      // "bubbles" 0-10 = how often, independent of the number of LEDs (5 = about 2.7 per second).
      float rate = .8f * bubbles;
      float per = N * 1500 / rate * (.6f + .8f * la_rnd(i * 13)), ph = la_fmod(f.t + la_rnd(i * 29) * per, per);
      if (ph < 1500) {
        float pop = ph < 450 ? la_sq(ph / 450) : expf(-(ph - 450) / 380);
        // "bubbleIntensity" 1-10: 1 = just visible, 10 = bright yellow pop
        float it = 5 + (bubbleIntensity - 1) * 5 / 9.0f;
        k = min(1.0f, k + pop * .09f * it * (1 - k)); g = min(.45f + .05f * it, g + pop * .06f * it);
      }
    }
    f.set(i, k, k * g, k * .03f * b);
  }
}

// ---------- Ball Lightning ----------
void BallLightningEffect::run(LedFrame& f) {
  uint16_t N = f.n;
  float pos = (N - 1) * (.5f + .32f * sinf(f.t * .0013f) + .14f * sinf(f.t * .0041f + 1)) + (la_random() - .5f) * .6f;
  bool burst = la_fmod(f.t, 3100) < 160;
  for (uint16_t i = 0; i < N; i++) {
    float d = fabsf(i - pos);
    float b = expf(-d * d / 1.1f);
    if (d < 3.5f && la_random() < .12f) b = max(b, .5f + la_random() * .5f);
    if (burst && la_random() < .5f) b = max(b, la_random());
    f.set(i, b * .75f, b * .85f, b);
  }
}

// ---------- Neutrino ----------
// Almost invisible particles race through the strand, now and then one is "detected".
void NeutrinoEffect::run(LedFrame& f) {
  uint16_t N = f.n;
  int32_t k = (int32_t)floorf(f.t / 900); float s = la_fmod(f.t, 900); bool rev = la_rnd(k) < .5f;
  float pos = s < 280 ? (s / 280) * (N + 6) - 3 : -99;
  float col[3], soft[3]; mainColor(col); la_mixW(col, .35f, soft);
  uint16_t hit = (uint16_t)(la_rnd(k * 3 + 1) * N); float flash = s > 300 ? expf(-(s - 300) / 130) : 0;
  for (uint16_t i = 0; i < N; i++) {
    float x = rev ? N - 1 - i : i, d = pos - x;
    float b = d >= 0 && d < 4 ? .85f * la_sq(1 - d / 4) : 0;
    float c[3] = { soft[0] * b, soft[1] * b, soft[2] * b };
    if (i == hit && flash > 0) for (uint8_t j = 0; j < 3; j++) c[j] = max(c[j], col[j] * flash);
    f.set(i, c[0], c[1], c[2]);
  }
}

// ---------- Warp Core ----------
void WarpCoreEffect::run(LedFrame& f) {
  float col[3], c[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i); float u = l.spread ? l.r : (float)i / f.n;
    float b = .2f + .8f * la_sq(la_sq(.5f + .5f * sinf(f.t * .006f - u * 6.5f)));
    la_mixW(col, b * b * .5f, c); setScaled(f, i, c, b);
  }
}

// ---------- Hyperspace Jump ----------
void HyperspaceJumpEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 3600); uint16_t N = f.n;
  float col[3], c[3]; mainColor(col); la_mixW(col, .55f, c);
  for (uint16_t i = 0; i < N; i++) {
    float b;
    if (p < 1400) b = la_rnd(i * 5) < .3f ? .25f + .2f * sinf(f.t * .01f + i) : .02f;
    else if (p < 2800) {
      float q = (p - 1400) / 1400, fr = la_fmod(((float)i / N) * 3 - q * q * 9 + 99, 1);
      b = fr < .25f ? (1 - fr / .25f) * (.4f + .6f * q) : .03f;
    } else if (p < 2950) b = 1;
    else b = la_sq(1 - (p - 2950) / 650) * .7f;
    if (p >= 2800 && p < 2950) f.set(i, 1, 1, 1); else setScaled(f, i, c, b);
  }
}

// ---------- Reactor Meltdown ----------
void ReactorMeltdownEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 8000), q = p / 8000, c[3];
  for (uint16_t i = 0; i < f.n; i++) {
    if (q > .85f) { float on = la_fmod(p, 300) < 150 ? 1 : .05f; f.set(i, on, 0, 0); continue; }
    float b = .55f + .45f * sinf(f.t * (.003f + .03f * q * q) + i * .4f * q);
    la_hsv(.33f * (1 - q / .85f), 1, b, c); f.set(i, c[0], c[1], c[2]);
  }
}

// ---------- Self Destruct ----------
void SelfDestructEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 6500), q = p / 6500;
  for (uint16_t i = 0; i < f.n; i++) {
    if (q < .8f) { float ph = la_fmod(la_sq(q / .8f) * 26, 1); f.set(i, ph < .4f ? 1 : 0, 0, 0); }
    else if (q < .95f) { float e = 1 - (q - .8f) / .15f; f.set(i, e, e * e * .8f, e * e * e * e * .6f); }
    else f.set(i, 0, 0, 0);
  }
}

// ---------- Tractor Beam ----------
void TractorBeamEffect::run(LedFrame& f) {
  float col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    float b = .12f + .88f * la_cube(.5f + .5f * sinf(i * .8f - f.t * .004f));
    setScaled(f, i, col, b);
  }
}

// ---------- Force Field ----------
// Bright shimmer; a hit sends a wave with a white core through the field.
void ForceFieldEffect::run(LedFrame& f) {
  float col[3], c[3]; mainColor(col);
  int32_t k = (int32_t)floorf(f.t / 2500); float s = la_fmod(f.t, 2500), hit = la_rnd(k * 11) * (f.n - 1);
  for (uint16_t i = 0; i < f.n; i++) {
    float front = s * .02f, d = fabsf(i - hit);
    float wave = expf(-la_sq(d - front) * 1.2f) * expf(-s / 1100);
    float b = min(1.0f, .38f + .14f * sinf(f.t * .003f + i * 1.3f) + wave);
    la_mixW(col, .45f * wave, c); setScaled(f, i, c, b);
  }
}

// ---------- Teleporter ----------
void TeleporterEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 3200), q = p / 3200; int32_t slot = (int32_t)floorf(f.t / 55);
  float col[3], c[3]; mainColor(col);
  float dens = q < .45f ? q / .45f : q < .6f ? 1 : 1 - (q - .6f) / .4f;
  float glow = q > .4f && q < .65f ? sinf((q - .4f) / .25f * LA_PI) : 0;
  la_mixW(col, .35f + .5f * glow, c);
  for (uint16_t i = 0; i < f.n; i++) {
    float sp = la_rnd(i * 31 + slot) < dens * .7f ? .4f + .6f * la_rnd(i + slot * 7) : 0;
    float b = min(1.0f, sp * (1 - glow) + glow);
    setScaled(f, i, c, b);
  }
}

// ---------- Supernova ----------
void SupernovaEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 3800), mid = (f.n - 1) / 2.0f;
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i);
    float d = l.spread ? l.r * 3 : fabsf(i - mid) / max(1.0f, mid) * 3, b;
    float c[3];
    if (p < 1100) { float q = p / 1100; b = expf(-d * d * 3) * q; c[0] = 1; c[1] = .85f; c[2] = .5f; }
    else if (p < 1220) { b = 1; c[0] = c[1] = c[2] = 1; }
    else { float s = (p - 1220) / 2580, front = s * 4; b = expf(-la_sq(d - front) * 4) * (1 - s); c[0] = 1; c[1] = .4f + .3f * (1 - s); c[2] = .1f; }
    setScaled(f, i, c, b);
  }
}

// ---------- Cryo Sleep ----------
void CryoSleepEffect::run(LedFrame& f) {
  float b = .08f + .92f * la_sq(.5f - .5f * cosf(f.t * 2 * LA_PI / 5200));
  float col[3], c[3]; mainColor(col); la_mixW(col, .3f, c);
  for (uint16_t i = 0; i < f.n; i++) setScaled(f, i, c, b);
}

// ---------- Boot Sequence ----------
void BootSequenceEffect::run(LedFrame& f) {
  float p = la_fmod(f.t, 5500), col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    if (p < 2000) setScaled(f, i, col, i < (p / 2000) * f.n ? 1 : 0);
    else if (p < 2700) { bool on = ((int)floorf((p - 2000) / 175)) % 2 == 0; f.set(i, on, on, on); }
    else setScaled(f, i, col, .75f);
  }
}

// ---------- Alien Signal ----------
void AlienSignalEffect::run(LedFrame& f) {
  static const char code[] = "1011001110100110";
  const int32_t len = 16;
  int32_t slot = (int32_t)floorf(f.t / 170);
  float col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    bool bit = code[((slot - i / 3 + 999 * len) % len + len) % len] == '1';
    setScaled(f, i, col, bit ? 1 : .06f);
  }
}

// ---------- Glitch ----------
void GlitchEffect::run(LedFrame& f) {
  int32_t w = (int32_t)floorf(f.t / 180), fr = (int32_t)floorf(f.t / 40);
  bool burst = la_rnd(w * 13) < .35f;
  float col[3], c[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    c[0] = col[0] * .6f; c[1] = col[1] * .6f; c[2] = col[2] * .6f;
    if (burst) {
      float r = la_rnd(i * 7 + fr * 3);
      if (r < .25f) c[0] = c[1] = c[2] = 0;
      // monochrome: glitches stay in the chosen color, otherwise random colors
      else if (r < .45f) { if (monochrome) { float b = .3f + .7f * la_rnd(i + fr); c[0] = col[0] * b; c[1] = col[1] * b; c[2] = col[2] * b; } else la_hsv(la_rnd(i + fr), 1, 1, c); }
      else if (r < .55f) c[0] = c[1] = c[2] = 1;
    }
    f.set(i, c[0], c[1], c[2]);
  }
}

// ---------- Data Rain ----------
void DataRainEffect::run(LedFrame& f) {
  float col[3], head[3]; mainColor(col); la_mixW(col, .7f, head);
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i); int32_t lane = (int32_t)roundf(l.nx * 12) + l.mi * 17;
    float sp = .00035f + la_rnd(lane) * .0004f, pos = la_fmod(f.t * sp + la_rnd(lane * 3), 1.6f);
    float d = pos - l.ny;
    float b = d >= 0 && d < .6f ? la_sq(1 - d / .6f) : 0;
    setScaled(f, i, d >= 0 && d < .08f ? head : col, b);
  }
}

// ---------- Heartbeat ----------
void HeartbeatEffect::run(LedFrame& f) {
  float s = la_fmod(f.t, 1200), b = min(1.0f, expf(-la_sq(s / 80)) + .7f * expf(-la_sq((s - 260) / 90)));
  float col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) setScaled(f, i, col, b);
}

// ---------- Spinner ----------
void SpinnerEffect::run(LedFrame& f) {
  float head = la_fmod(f.t / 900, 1), col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i, true); float d = la_fmod(head - l.a + 2, 1);
    float b = l.spread || l.ln > 2 ? (d < .3f ? powf(1 - d / .3f, 1.5f) : 0) : .5f + .5f * sinf(f.t * .007f);
    setScaled(f, i, col, b);
  }
}

// ---------- Radar Sweep ----------
void RadarSweepEffect::run(LedFrame& f) {
  float head = la_fmod(f.t / 2200, 1), col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i, true); float d = la_fmod(head - l.a + 2, 1);
    float b = expf(-d * 6) * (l.ln > 2 ? 1 : .5f);
    if (la_rnd(i * 17) < .15f && d < .35f) b = max(b, 1 - d / .35f);
    setScaled(f, i, col, b);
  }
}

// ---------- Ripple ----------
void RippleEffect::run(LedFrame& f) {
  float col[3]; mainColor(col);
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i); float u = l.spread ? l.r : (float)i / f.n;
    setScaled(f, i, col, la_cube(.5f + .5f * sinf(u * 9 - f.t * .007f)));
  }
}

// ---------- Fire ----------
void FireEffect::run(LedFrame& f) {
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i);
    float n = .5f + .25f * sinf(f.t * .017f + l.li * 1.7f + i) + .25f * sinf(f.t * .031f + i * 2.3f);
    float h = la_clamp01(l.ny * .55f + n * .6f - .1f);   // hotter at the bottom
    f.set(i, min(1.0f, h * 1.5f), h * h * .9f, h * h * h * h * .4f);
  }
}

// ---------- Alarm ----------
// Each half is on for 500 ms and starts with a quick flicker (three short flashes), like a beacon.
void AlarmEffect::run(LedFrame& f) {
  int ph = ((int32_t)floorf(f.t / 500)) % 2; float s = la_fmod(f.t, 500);
  bool lit = s < 180 ? la_fmod(s, 60) < 30 : true;
  // PER_MODULE: every module is halved. ACROSS_STRAND: the first half of the modules (chain order)
  // is red, the second half blue, a module in the middle is halved.
  uint8_t m0 = f.n ? f.info(0).mi : 0, M = f.n ? f.info(f.n - 1).mi - m0 + 1 : 1;
  for (uint16_t i = 0; i < f.n; i++) {
    LedInfo l = f.info(i);
    bool left = (l.mi - m0 + l.nx) / M < .5f;
    bool on = (left ? 0 : 1) == ph && lit;
    if (!on) f.set(i, 0, 0, 0); else if (left) f.set(i, 1, .02f, 0); else f.set(i, 0, .15f, 1);
  }
}

// ---------- Cyberpunk ----------
// Neon signs at night: pink tubes, a slow cyan sheen, a passing cyan "car light",
// and tubes that flicker like they are about to die ("flicker" 0-10).
void CyberpunkEffect::run(LedFrame& f) {
  static const float pink[3] = { 1, .04f, .5f }, cyan[3] = { 0, .8f, 1 };
  uint16_t N = f.n;
  int32_t carK = (int32_t)floorf(f.t / 4200); float carS = la_fmod(f.t, 4200);
  bool car = la_rnd(carK * 5) < .6f && carS < 900;
  float carPos = (carS / 900) * (N + 8) - 4;
  for (uint16_t i = 0; i < N; i++) {
    LedInfo l = f.info(i);
    float sheen = la_sq(la_cube(.5f + .5f * sinf(((float)i / N) * 9.4f - f.t * .0011f))), c[3];
    for (uint8_t j = 0; j < 3; j++) c[j] = pink[j] + (cyan[j] - pink[j]) * sheen * .65f;
    float b = .78f + .05f * sinf(f.t * .021f + i * .7f);
    if (car) {
      float d = i - carPos, w = expf(-(d * d) / 6);
      for (uint8_t j = 0; j < 3; j++) c[j] = c[j] + (cyan[j] - c[j]) * w;
      b = min(1.0f, b + .3f * w);
    }
    if (flicker > 0) {
      int32_t seg = l.mi * 4 + (l.ln >= 6 ? (l.li * 3) / l.ln : 0);
      float per = 2600 + la_rnd(seg * 3 + 1) * 3800, off = la_rnd(seg) * per;
      int32_t k = (int32_t)floorf((f.t + off) / per); float s = la_fmod(f.t + off, per);
      if (la_rnd(seg * 11 + k * 7) < flicker / 12.0f && s < 520) {
        // off, stutter on twice, then stable again
        bool on = (s > 110 && s < 160) || (s > 250 && s < 290) || s > 400;
        b *= on ? (s > 400 ? .6f + (s - 400) / 300 : .9f) : .04f;
      }
    }
    setScaled(f, i, c, b);
  }
}

// ---------- Progress ----------
void ProgressEffect::run(LedFrame& f) {
  float q = min(1.0f, la_fmod(f.t, 4200) / 3200), head = q * f.n, col[3]; mainColor(col);
  bool flash = q >= 1 && la_fmod(f.t, 300) < 150;
  for (uint16_t i = 0; i < f.n; i++) {
    if (flash) { f.set(i, 1, 1, 1); continue; }
    setScaled(f, i, col, i < head - 1 ? .7f : i < head ? 1 : .03f);
  }
}
