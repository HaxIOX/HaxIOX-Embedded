#include <Arduino.h>
#include "key.h"
#include <Preferences.h>
#include "alarm.h"

// Global variables
static KeyState keyState = {false, false, false, 0, 0, false};
static bool keyClicked = false;

// Initialize key
void key_init() {
    pinMode(KEY_PIN, INPUT_PULLUP);  // Set as input with pull-up
    keyState.currentState = digitalRead(KEY_PIN);
    keyState.lastState = keyState.currentState;
    keyState.debouncedState = keyState.currentState;
    keyState.isLongPress = false;
}

// Key scan (with debounce)
void key_scan() {
    // Read current key state
    bool reading = digitalRead(KEY_PIN);
    
    // If state changed, reset debounce timer
    if (reading != keyState.lastState) {
        keyState.lastDebounceTime = millis();
    }
    
    // If key state is stable for longer than debounce time
    if ((millis() - keyState.lastDebounceTime) > DEBOUNCE_TIME) {
        // If debounced state changed
        if (reading != keyState.debouncedState) {
            keyState.debouncedState = reading;
            
            // Detect key press
            if (keyState.debouncedState == KEY_PRESSED) {
                keyState.pressStartTime = millis();
                keyState.isLongPress = false;
            }
            // Detect key release
            else if (keyState.debouncedState == KEY_RELEASED) {
                // If press time is less than long press threshold, consider it as a click
                if (millis() - keyState.pressStartTime < LONG_PRESS_TIME) {
                    keyClicked = true;
                }
                keyState.isLongPress = false;
            }
        }
    }
    
    // Detect long press
    if (keyState.debouncedState == KEY_PRESSED && !keyState.isLongPress) {
        if (millis() - keyState.pressStartTime >= LONG_PRESS_TIME) {
            keyState.isLongPress = true;
        }
    }
    
    // Update state
    keyState.currentState = reading;
    keyState.lastState = reading;
}

// Get if key is pressed
bool key_is_pressed() {
    return (keyState.debouncedState == KEY_PRESSED);
}

// Get if key is released
bool key_is_released() {
    return (keyState.debouncedState == KEY_RELEASED);
}

// Get if key is clicked
bool key_is_clicked() {
    if (keyClicked) {
        keyClicked = false;  // Clear click flag
        return true;
    }
    return false;
}

// Get if key is long pressed
bool key_is_long_pressed() {
    return keyState.isLongPress;
}

// Key handling function
void key_handle() {
    key_scan();
    
    if (alarm_is_ringing()) {
        // If alarm is ringing, detect long press
        if (key_is_long_pressed()) {
            alarm_stop();
            Serial.println("[KEY] Alarm stopped by long press");
        }
    } else {
        // If alarm is not ringing, detect click
        if (key_is_clicked()) {
            // Clear WiFi and MQTT configuration
            preferences.begin("wifi-config", false);
            preferences.clear();
            preferences.end();
            
            preferences.begin("mqtt-config", false);
            preferences.clear();
            preferences.end();
            
            Serial.println("[KEY] WiFi and MQTT configurations cleared");
            
            // Restart device
            ESP.restart();
        }
    }
}
