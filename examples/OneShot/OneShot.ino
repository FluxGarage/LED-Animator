// FluxGarage LED Animator: one-shot example
// The Raygun fires once every 4 seconds. In your robot, a button or a sensor would trigger it.
// Design your own animation at https://fluxgarage.com/led-animator/

#include <Adafruit_NeoPixel.h>
#include <FluxGarage_LEDAnimator.h>

#define DATA_PIN   6
#define BRIGHTNESS 32

LedModule modules[] = {
  RING_24
};

LedAnimator<DATA_PIN> leds(modules);
RaygunEffect raygun;

void setup() {
  raygun.shots = 1;         // 1 to 5 shots after charging
  leds.begin(BRIGHTNESS);
}

void loop() {
  static unsigned long lastShot = 0;
  if (millis() - lastShot >= 4000) {
    lastShot = millis();
    leds.startEffect(raygun, 1);   // play once (LOOP_FOREVER = keep playing)
  }
  // leds.effectDone() tells you when the shot is over
  leds.update();
}
