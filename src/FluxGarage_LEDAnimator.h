/*
 * FluxGarage LED Animator
 * Non-blocking animations for WS2812 LED modules (rings, jewels, sticks, matrices).
 * Made to work together with the LED Animator: https://fluxgarage.com/led-animator/
 *
 * Works with either "Adafruit NeoPixel" or "FastLED". Include one of them BEFORE this file:
 *
 *   #include <Adafruit_NeoPixel.h>
 *   #include <FluxGarage_LEDAnimator.h>
 *
 * Only the included LED library needs to be installed.
 * If both are included, Adafruit NeoPixel is used. To use FastLED anyway, add
 *   #define LEDANIMATOR_USE_FASTLED
 * before including this file.
 *
 * Version 1.0.0
 *
 * Copyright (C) 2026 Dennis Hoelscher, FluxGarage (https://fluxgarage.com)
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details: LICENSE.txt or <https://www.gnu.org/licenses/>.
 */

#ifndef FLUXGARAGE_LEDANIMATOR_H
#define FLUXGARAGE_LEDANIMATOR_H

#include "LEDAnimatorCore.h"

// ---------- Output to the LEDs ----------
#if defined(ADAFRUIT_NEOPIXEL_H) && !defined(LEDANIMATOR_USE_FASTLED)

template <int16_t PIN>
class LedAnimator : public LedAnimatorCore {
public:
  template <size_t M>
  LedAnimator(const LedModule (&m)[M]) : strip(countLeds(m, M), PIN, NEO_GRB + NEO_KHZ800) { init(m, M); }
  void begin(uint8_t brightness = 32) { strip.begin(); strip.setBrightness(brightness); strip.clear(); strip.show(); }
  void setBrightness(uint8_t b) { strip.setBrightness(b); }
protected:
  void writePixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b) override { strip.setPixelColor(i, r, g, b); }
  void showPixels() override {
    strip.show();
#if defined(__AVR__)
    // On AVR boards show() switches interrupts off for about 30 us per LED, so millis() misses timer ticks
    // (only one is caught up afterwards). Without this, big setups would play their effects too slowly.
    uint32_t off = (uint32_t)total * 30;
    if (off > 1024) addLostMicros(off - 1024);
#endif
  }
private:
  static uint16_t countLeds(const LedModule* m, size_t c) { uint16_t n = 0; for (size_t k = 0; k < c; k++) n += m[k].numLeds; return n; }
  Adafruit_NeoPixel strip;
};

#elif defined(FASTLED_VERSION)

template <uint8_t PIN>
class LedAnimator : public LedAnimatorCore {
public:
  template <size_t M>
  LedAnimator(const LedModule (&m)[M]) { init(m, M); }
  void begin(uint8_t brightness = 32) {
    leds = (CRGB*)calloc(total, sizeof(CRGB));
    FastLED.addLeds<WS2812B, PIN, GRB>(leds, total);
    FastLED.setBrightness(brightness);
    FastLED.show();
  }
  void setBrightness(uint8_t b) { FastLED.setBrightness(b); }
protected:
  void writePixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b) override { if (leds) leds[i] = CRGB(r, g, b); }
  void showPixels() override { FastLED.show(); }
private:
  CRGB* leds = nullptr;
};

#else
#error "FluxGarage LED Animator: please include <Adafruit_NeoPixel.h> or <FastLED.h> before <FluxGarage_LEDAnimator.h>."
#endif

#endif
