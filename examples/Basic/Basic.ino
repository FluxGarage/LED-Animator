// FluxGarage LED Animator: basic example
// A Scanner on two 8 LED Sticks. Design your own animation at https://fluxgarage.com/led-animator/

#include <Adafruit_NeoPixel.h>        // include the LED library first ...
#include <FluxGarage_LEDAnimator.h>   // ... then the LED Animator

#define DATA_PIN   6    // pin of the data line; on ESP32 and Pico boards this is the GPIO number
#define BRIGHTNESS 32   // 0 (off) to 255 (maximum). 32 looks about like the preview in the LED Animator.

// Your LED modules, in the order they are chained (the first one is connected to DATA_PIN)
LedModule modules[] = {
  STICK_8,
  STICK_8
};

LedAnimator<DATA_PIN> leds(modules);
ScannerEffect scanner;

void setup() {
  scanner.color = 0;        // 0 to 255 around the color wheel, COLOR_WHITE = white
  scanner.tail = 3;         // 0 to 10
  scanner.bounce = true;    // false = runs around in a circle
  leds.begin(BRIGHTNESS);
  leds.startEffect(scanner);
}

void loop() {
  leds.update();            // non-blocking: call it as often as possible, never use delay()
  // Room for everything else: servos, sensors, RoboEyes ...
}
