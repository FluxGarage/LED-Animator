// FluxGarage LED Animator: the same as the basic example, but with FastLED instead of Adafruit NeoPixel.
// Only the first include changes. You only need the LED library you include here.
// Design your own animation at https://fluxgarage.com/led-animator/

#include <FastLED.h>
#include <FluxGarage_LEDAnimator.h>

#define DATA_PIN   6
#define BRIGHTNESS 32

LedModule modules[] = {
  RING_16,
  JEWEL_7
};

LedAnimator<DATA_PIN> leds(modules);
PlasmaGlowEffect plasma;

void setup() {
  plasma.colorShift = 0;    // 0 to 255 turns all colors of the effect around the color wheel
  leds.begin(BRIGHTNESS);
  leds.startEffect(plasma);
}

void loop() {
  leds.update();
}
