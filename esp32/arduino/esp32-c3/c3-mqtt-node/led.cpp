#include <Arduino.h>
#include "led.h"
// LED driver example - Three modes: fast blink, slow blink, always on
const uint8_t LED_PIN = 3;        // GPIO pin for LED
const uint16_t FAST_DELAY = 100;  // Half period of fast blink, 100 ms
const uint16_t SLOW_DELAY = 500;  // Half period of slow blink, 500 ms
const uint8_t BLINK_COUNT = 10;   // Number of blinks

void led_init() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
}

// void led_buling() {
// }


// Fast blink: Loop BLINK_COUNT times, 50% duty cycle
void fastBlink() {
  for (uint8_t i = 0; i < BLINK_COUNT; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(FAST_DELAY);
    digitalWrite(LED_PIN, LOW);
    delay(FAST_DELAY);
  }
}

// Slow blink: Loop BLINK_COUNT times, 50% duty cycle
void slowBlink() {
  for (uint8_t i = 0; i < BLINK_COUNT; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(SLOW_DELAY);
    digitalWrite(LED_PIN, LOW);
    delay(SLOW_DELAY);
  }
}

// Turn LED always on
void alwaysOn() {
  digitalWrite(LED_PIN, HIGH);
}

