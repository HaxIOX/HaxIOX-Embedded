#include <Arduino.h>
#include "beep.h"

// Initialize buzzer
void beep_init() {
    pinMode(BEEP_PIN, OUTPUT);
    digitalWrite(BEEP_PIN, LOW);
}

// Fast beep mode: Quick beep BEEP_COUNT times
void beep_fast() {
    for (uint8_t i = 0; i < BEEP_COUNT; i++) {
        digitalWrite(BEEP_PIN, HIGH);
        delay(FAST_BEEP_DELAY);
        digitalWrite(BEEP_PIN, LOW);
        delay(FAST_BEEP_DELAY);
    }
}

// Slow beep mode: Slow beep BEEP_COUNT times
void beep_slow() {
    for (uint8_t i = 0; i < BEEP_COUNT; i++) {
        digitalWrite(BEEP_PIN, HIGH);
        delay(SLOW_BEEP_DELAY);
        digitalWrite(BEEP_PIN, LOW);
        delay(SLOW_BEEP_DELAY);
    }
}

// Long beep mode: Continuous beep for 2 seconds
void beep_long() {
    digitalWrite(BEEP_PIN, HIGH);
    delay(2000);
    digitalWrite(BEEP_PIN, LOW);
}

// Stop buzzer
void beep_stop() {
    digitalWrite(BEEP_PIN, LOW);
}
