# FluxGarage LED Animator

Non-blocking animations for any combination of WS2812 LED modules: rings, jewels, sticks and matrices.
Design your animation in the browser with a live preview in the [LED Animator](https://fluxgarage.com/led-animator/), export the sketch and enjoy the glow.

![LED Animator: Plasma Glow on two 8x8 matrices, a 24 LED ring and a 7 LED jewel](extras/led-animator.png)

## Quick start

```cpp
#include <Adafruit_NeoPixel.h>        // or <FastLED.h>, include it first
#include <FluxGarage_LEDAnimator.h>

#define DATA_PIN   6
#define BRIGHTNESS 32

LedModule modules[] = { RING_24, JEWEL_7 };   // in chain order
LedAnimator<DATA_PIN> leds(modules);
RaygunEffect raygun;

void setup() {
  leds.begin(BRIGHTNESS);
  leds.startEffect(raygun);                   // LOOP_FOREVER by default
}

void loop() {
  leds.update();                              // never use delay()
}
```

## LED library

Works with **Adafruit NeoPixel** or **FastLED**. Include one of them before this library; only that one needs to be installed. If both are included, Adafruit NeoPixel is used, unless you add `#define LEDANIMATOR_USE_FASTLED` before including this library.

## Modules

`SINGLE_LED`, `JEWEL_3`, `JEWEL_7`, `RING_8`, `RING_12`, `RING_16`, `RING_24`, `STICK_2`, `STICK_8`, `MATRIX_2X2`, `MATRIX_4X4`, `MATRIX_5X5`, `MATRIX_8X8`, `MATRIX_16X16`.

Matrices are wired differently depending on the maker. Each matrix comes in four variants:

| Constant | First LED | Rows |
| --- | --- | --- |
| `MATRIX_8X8` | top left | every row left to right |
| `MATRIX_8X8_ZIGZAG` | top left | every second row right to left |
| `MATRIX_8X8_TOPRIGHT` | top right | every row right to left |
| `MATRIX_8X8_ZIGZAG_TOPRIGHT` | top right | every second row left to right |

Effects that run along the strand (like Scanner or Rainbow) always follow the wiring, so they look the same with every variant. Effects that use the position of each LED (like Plasma Glow, Data Rain or Radar Sweep) need the right variant to look correct.

## Controlling effects

| Call | What it does |
| --- | --- |
| `leds.startEffect(fx)` | plays an effect in a loop |
| `leds.startEffect(fx, 3)` | plays a one-shot effect 3 times (Raygun, Time Machine, Hyperspace Jump, Reactor Meltdown, Self Destruct, Teleporter, Supernova, Boot Sequence, Progress) |
| `leds.stopEffect()` | stops and switches the LEDs off |
| `leds.effectDone()` | true when nothing is playing |
| `leds.update()` | call in every `loop()`, draws about 60 frames per second |

## Settings

Every effect: `speed` (0.2 to 2.0), `brightness` (0.0 to 1.0, on top of `BRIGHTNESS`), `scope` (`ACROSS_STRAND` or `PER_MODULE`).

Effects with one main color have `color` (0 to 255 around the color wheel, `COLOR_WHITE`). Effects with their own palette have `colorShift` (0 to 255).

| Effect | Own settings |
| --- | --- |
| `ScannerEffect` | `color`, `tail` (0 to 10), `bounce` |
| `ThrusterEffect` | `colorShift` |
| `RaygunEffect` | `colorShift`, `shots` (1 to 5) |
| `BlinkEffect` | `color` |
| `RainbowEffect` | none |
| `RandomEffect` | `color`, `monochrome` |
| `FireflyEffect` | `color`, `fireflies` (1 to 10) |
| `PlasmaGlowEffect` | `colorShift` |
| `TimeMachineEffect` | `colorShift` |
| `LavaFlowEffect` | `colorShift`, `bubbles` (0 to 10), `bubbleIntensity` (1 to 10) |
| `BallLightningEffect` | `colorShift` |
| `NeutrinoEffect` | `color` |
| `WarpCoreEffect` | `color` |
| `HyperspaceJumpEffect` | `color` |
| `ReactorMeltdownEffect` | `colorShift` |
| `SelfDestructEffect` | `colorShift` |
| `TractorBeamEffect` | `color` |
| `ForceFieldEffect` | `color` |
| `TeleporterEffect` | `color` |
| `SupernovaEffect` | `colorShift` |
| `CryoSleepEffect` | `color` |
| `BootSequenceEffect` | `color` |
| `AlienSignalEffect` | `color` |
| `GlitchEffect` | `color`, `monochrome` |
| `DataRainEffect` | `color` |
| `HeartbeatEffect` | `color` |
| `SpinnerEffect` | `color` |
| `RadarSweepEffect` | `color` |
| `RippleEffect` | `color` |
| `FireEffect` | `colorShift` |
| `AlarmEffect` | `colorShift` |
| `CyberpunkEffect` | `colorShift`, `flicker` (0 to 10) |
| `ProgressEffect` | `color` |

Effects you don't create in your sketch don't use any flash memory.

## Good to know

- Real LEDs are much brighter than any screen. `BRIGHTNESS 32` looks about like the preview in the LED Animator, 255 is the maximum.
- Above a few hundred mA, power the LEDs from an external 5 V supply, not from USB. Connect all GNDs.
- A 330 Ω resistor in the data line and a 1000 µF capacitor across 5 V and GND protect your LEDs.
- FastLED 3.10.7 and 3.10.8 don't compile for ESP32-C3 and ESP32-C6 boards. If you get compile errors from FastLED there, install FastLED 3.10.6.
- ESP32 and Pico boards send 3.3 V data signals. That often works, a level shifter (e.g. 74AHCT125) makes it reliable.

## Feedback

Found a bug, or tried the library on a board that isn't tested yet? Please open an issue on [GitHub](https://github.com/FluxGarage/LED-Animator/issues). Tested on Arduino Nano, Pro Micro, Mega, ESP32-C3, ESP32-C6 and Raspberry Pi Pico.

## License

Copyright (C) 2026 Dennis Hoelscher, [FluxGarage](https://fluxgarage.com).

This library is free software under the GNU General Public License v3.0 or later, see [LICENSE.txt](LICENSE.txt).
