/*
 * FluxGarage LED Animator: engine and effects (independent of the LED library).
 * Don't include this file directly, include <FluxGarage_LEDAnimator.h>.
 *
 * Copyright (C) 2026 Dennis Hoelscher, FluxGarage. Licensed under the GNU GPL v3 or later, see LICENSE.txt.
 */

#ifndef FLUXGARAGE_LEDANIMATOR_CORE_H
#define FLUXGARAGE_LEDANIMATOR_CORE_H

#include <Arduino.h>

#define LEDANIMATOR_VERSION "1.0.0"

// ---------- LED modules ----------
// Family of a module; decides how its LEDs are laid out.
enum : uint8_t { LA_SINGLE, LA_JEWEL, LA_RING, LA_STICK, LA_MATRIX };

struct LedModule {
  uint8_t  family;
  uint16_t numLeds;
  uint8_t  cols;     // matrices only: LEDs per row
  uint8_t  order;    // matrices only: LA_ZIGZAG and/or LA_TOPRIGHT, 0 = every row left to right
};

// LED order of a matrix (flags in LedModule::order)
#define LA_ZIGZAG   1   // every second row runs the other way
#define LA_TOPRIGHT 2   // the first LED sits top right instead of top left

// LED order: jewel = center first, then clockwise from the top; ring = clockwise from the top;
// stick = left to right; matrix = row by row from the top, starting top left (see the variants below).
static const LedModule SINGLE_LED = { LA_SINGLE, 1, 0, 0 };
static const LedModule JEWEL_3    = { LA_JEWEL, 3, 0, 0 };
static const LedModule JEWEL_7    = { LA_JEWEL, 7, 0, 0 };
static const LedModule RING_8     = { LA_RING, 8, 0, 0 };
static const LedModule RING_12    = { LA_RING, 12, 0, 0 };
static const LedModule RING_16    = { LA_RING, 16, 0, 0 };
static const LedModule RING_24    = { LA_RING, 24, 0, 0 };
static const LedModule STICK_2    = { LA_STICK, 2, 0, 0 };
static const LedModule STICK_8    = { LA_STICK, 8, 0, 0 };

// Every matrix comes in four variants:
//   MATRIX_8X8                   every row left to right, first LED top left
//   MATRIX_8X8_ZIGZAG            every second row right to left, first LED top left
//   MATRIX_8X8_TOPRIGHT          every row right to left, first LED top right
//   MATRIX_8X8_ZIGZAG_TOPRIGHT   every second row left to right, first LED top right
#define LA_MATRIX_VARIANTS(NAME, COLS) \
  static const LedModule NAME                   = { LA_MATRIX, (COLS) * (COLS), COLS, 0 }; \
  static const LedModule NAME##_ZIGZAG          = { LA_MATRIX, (COLS) * (COLS), COLS, LA_ZIGZAG }; \
  static const LedModule NAME##_TOPRIGHT        = { LA_MATRIX, (COLS) * (COLS), COLS, LA_TOPRIGHT }; \
  static const LedModule NAME##_ZIGZAG_TOPRIGHT = { LA_MATRIX, (COLS) * (COLS), COLS, LA_ZIGZAG | LA_TOPRIGHT };
LA_MATRIX_VARIANTS(MATRIX_2X2, 2)
LA_MATRIX_VARIANTS(MATRIX_4X4, 4)
LA_MATRIX_VARIANTS(MATRIX_5X5, 5)
LA_MATRIX_VARIANTS(MATRIX_8X8, 8)
LA_MATRIX_VARIANTS(MATRIX_16X16, 16)

// ---------- Settings ----------
#define LOOP_FOREVER 0          // repeats for startEffect(): play until stopEffect()
enum : uint8_t { ACROSS_STRAND = 0, PER_MODULE = 1 };
#define COLOR_WHITE 256         // value for "color": white instead of a hue

// Where one LED sits, as the effects see it.
struct LedInfo {
  uint16_t li;      // number of the LED inside its module
  uint16_t ln;      // number of LEDs of its module
  uint8_t  mi;      // number of the module in the chain (0 = first)
  bool     spread;  // true for 2D-ish modules (jewel, stick, matrix): effects use the distance from the center
  float    nx, ny;  // position inside the module, 0..1 (left to right, top to bottom)
  float    a;       // angle around the module center, clockwise from the top, 0..1 (only with info(i, true))
  float    r;       // distance from the module center, 0..1
};

class LedAnimatorCore;

// One frame of an effect: the effect asks for LED positions and sets colors (0.0 to 1.0 per channel).
class LedFrame {
public:
  uint16_t n;        // number of LEDs the effect plays on (whole strand, or one module)
  float t;           // effect time in ms (already scaled by speed)
  float dt;          // time since the last frame in ms (scaled by speed)
  // angle = true also computes LedInfo::a (only the effects that turn around the module center need it;
  // it is the slowest part on 8-bit boards)
  LedInfo info(uint16_t i, bool angle = false) const;
  void set(uint16_t i, float r, float g, float b);
  uint16_t strandIndex(uint16_t i) const { return offset + i; }
  // internal
  LedAnimatorCore* core;
  uint16_t offset;
};

// ---------- Effects ----------
// Common settings of every effect. Each effect adds its own (see the effect classes below).
class LedEffect {
public:
  float speed = 1.0;        // 0.2 to 2.0
  float brightness = 1.0;   // 0.0 to 1.0, on top of the global BRIGHTNESS
  uint8_t scope = ACROSS_STRAND;
  virtual void run(LedFrame& f) = 0;
  virtual uint32_t cycleMs() { return 0; }        // length of one run of a one-shot effect, 0 = endless loop
  virtual float shiftDegrees() { return 0; }      // "Color shift" of palette effects
  virtual bool scopeFixed() { return false; }     // true = the effect always plays per module
  virtual void reset() {}
};

// Effects with one main color ("Color": 0-255 around the color wheel, COLOR_WHITE = white)
class LedEffectColor : public LedEffect {
public:
  uint16_t color = 0;
protected:
  void mainColor(float* c);
};

// Effects with their own palette ("Color shift": 0-255 turns all colors around the color wheel)
class LedEffectPalette : public LedEffect {
public:
  uint8_t colorShift = 0;
  float shiftDegrees() override { return colorShift * 360.0f / 256.0f; }
};

class ScannerEffect : public LedEffectColor {
public: uint8_t tail = 3; bool bounce = true;
  ScannerEffect() { color = 0; }
  void run(LedFrame& f) override; };
class ThrusterEffect : public LedEffectPalette { public: void run(LedFrame& f) override; };
class RaygunEffect : public LedEffectPalette {
public: uint8_t shots = 1;
  RaygunEffect() { scope = PER_MODULE; }
  bool scopeFixed() override { return true; }
  uint32_t cycleMs() override { return 1250 + shots * 120 + (shots - 1) * 180 + 530; }
  void run(LedFrame& f) override; };
class BlinkEffect : public LedEffectColor { public: BlinkEffect() { color = 21; } void run(LedFrame& f) override; };
class RainbowEffect : public LedEffect { public: void run(LedFrame& f) override; };
class RandomEffect : public LedEffectColor {
public: bool monochrome = true;
  RandomEffect() { color = 213; }
  void run(LedFrame& f) override; void reset() override;
private: uint8_t* mem = nullptr; uint16_t memN = 0; float acc = 0; };
class FireflyEffect : public LedEffectColor {
public: uint8_t fireflies = 3;
  FireflyEffect() { color = 32; }
  void run(LedFrame& f) override; };
class PlasmaGlowEffect : public LedEffectPalette { public: void run(LedFrame& f) override; };
class TimeMachineEffect : public LedEffectPalette {
public: TimeMachineEffect() { scope = PER_MODULE; }
  bool scopeFixed() override { return true; }
  uint32_t cycleMs() override { return 4200; }
  void run(LedFrame& f) override; };
class LavaFlowEffect : public LedEffectPalette {
public: uint8_t bubbles = 5; uint8_t bubbleIntensity = 4;
  LavaFlowEffect() { speed = 1.4; }
  void run(LedFrame& f) override; };
class BallLightningEffect : public LedEffectPalette { public: void run(LedFrame& f) override; };
class NeutrinoEffect : public LedEffectColor { public: NeutrinoEffect() { color = 139; } void run(LedFrame& f) override; };
class WarpCoreEffect : public LedEffectColor { public: WarpCoreEffect() { color = 164; scope = PER_MODULE; } void run(LedFrame& f) override; };
class HyperspaceJumpEffect : public LedEffectColor {
public: HyperspaceJumpEffect() { color = 149; }
  uint32_t cycleMs() override { return 3600; }
  void run(LedFrame& f) override; };
class ReactorMeltdownEffect : public LedEffectPalette {
public: uint32_t cycleMs() override { return 8000; } void run(LedFrame& f) override; };
class SelfDestructEffect : public LedEffectPalette {
public: uint32_t cycleMs() override { return 6500; } void run(LedFrame& f) override; };
class TractorBeamEffect : public LedEffectColor { public: TractorBeamEffect() { color = 104; } void run(LedFrame& f) override; };
class ForceFieldEffect : public LedEffectColor { public: ForceFieldEffect() { color = 144; } void run(LedFrame& f) override; };
class TeleporterEffect : public LedEffectColor {
public: TeleporterEffect() { color = 145; }
  uint32_t cycleMs() override { return 3200; }
  void run(LedFrame& f) override; };
class SupernovaEffect : public LedEffectPalette {
public: SupernovaEffect() { scope = PER_MODULE; }
  uint32_t cycleMs() override { return 3800; }
  void run(LedFrame& f) override; };
class CryoSleepEffect : public LedEffectColor { public: CryoSleepEffect() { color = 146; } void run(LedFrame& f) override; };
class BootSequenceEffect : public LedEffectColor {
public: BootSequenceEffect() { color = 51; }
  uint32_t cycleMs() override { return 5500; }
  void run(LedFrame& f) override; };
class AlienSignalEffect : public LedEffectColor { public: AlienSignalEffect() { color = 78; } void run(LedFrame& f) override; };
class GlitchEffect : public LedEffectColor {
public: bool monochrome = true;
  GlitchEffect() { color = 51; }
  void run(LedFrame& f) override; };
class DataRainEffect : public LedEffectColor {
public: DataRainEffect() { color = 93; scope = PER_MODULE; }
  bool scopeFixed() override { return true; }
  void run(LedFrame& f) override; };
class HeartbeatEffect : public LedEffectColor { public: void run(LedFrame& f) override; };
class SpinnerEffect : public LedEffectColor {
public: SpinnerEffect() { color = 51; scope = PER_MODULE; }
  bool scopeFixed() override { return true; }
  void run(LedFrame& f) override; };
class RadarSweepEffect : public LedEffectColor {
public: RadarSweepEffect() { color = 88; scope = PER_MODULE; }
  bool scopeFixed() override { return true; }
  void run(LedFrame& f) override; };
class RippleEffect : public LedEffectColor { public: RippleEffect() { color = 178; scope = PER_MODULE; } void run(LedFrame& f) override; };
class FireEffect : public LedEffectPalette {
public: FireEffect() { scope = PER_MODULE; }
  bool scopeFixed() override { return true; }
  void run(LedFrame& f) override; };
class AlarmEffect : public LedEffectPalette {
public: AlarmEffect() { speed = 1.6; }
  void run(LedFrame& f) override; };
class CyberpunkEffect : public LedEffectPalette {
public: uint8_t flicker = 4;
  void run(LedFrame& f) override; };
class ProgressEffect : public LedEffectColor {
public: ProgressEffect() { color = 51; }
  uint32_t cycleMs() override { return 4200; }
  void run(LedFrame& f) override; };

// ---------- Engine (independent of the LED library) ----------
class LedAnimatorCore {
public:
  // Starts an effect. repeats: LOOP_FOREVER (default) or how often a one-shot effect plays.
  // Loop effects (cycleMs() == 0) always play until stopEffect().
  void startEffect(LedEffect& fx, uint16_t repeats = LOOP_FOREVER);
  void stopEffect();
  bool effectDone() const { return !active; }
  // Call as often as possible in loop(). Draws a new frame about every 16 ms, never blocks.
  void update();
  // Draws the frame at effect time ms right away (for tests; update() does this for you).
  void drawAt(float ms, float dt = 16);
  uint16_t numLeds() const { return total; }

  // internal
  LedInfo info(uint16_t strandIndex, bool angle = false) const;
  void setColor(uint16_t strandIndex, float r, float g, float b);
protected:
  void init(const LedModule* m, uint8_t count);
  virtual void writePixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b) = 0;
  virtual void showPixels() = 0;
  void clearAll();
  const LedModule* modules = nullptr;
  uint8_t moduleCount = 0;
  uint16_t total = 0;
  // Time the clock (millis) lost while the LED library had interrupts off; added to millis() by update().
  uint32_t lostMs = 0;
  uint16_t lostUs = 0;
  void addLostMicros(uint32_t us) { us += lostUs; lostMs += us / 1000; lostUs = us % 1000; }
private:
  LedEffect* fx = nullptr;
  bool active = false;
  uint16_t repeats = 0;
  float et = 0;
  uint32_t lastMs = 0, lastFrame = 0;
  float shiftDeg = 0, bright = 1;
  // Geometry of the module looked up last: effects ask LED by LED, so it is nearly always the same one.
  void locate(uint16_t strandIndex) const;
  mutable uint8_t cMi = 0;
  mutable uint16_t cStart = 0, cN = 0;
  mutable float cW = 1, cH = 1, cIW = 1, cIH = 1, cIMaxR = 1;
};

#endif
