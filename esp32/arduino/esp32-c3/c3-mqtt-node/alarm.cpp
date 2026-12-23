#include <Arduino.h>
#include "alarm.h"
#include <ArduinoJson.h>

// Global variables
static AlarmState alarmState = {false};  // Alarm state
static bool alarmRinging = false;        // Alarm ringing status
static Preferences alarmPreferences;      // Alarm configuration storage

// Initialize alarm
void alarm_init() {
    alarmPreferences.begin("alarm", false);
    alarmState.enabled = alarmPreferences.getBool("enabled", false);
    Serial.println("[ALARM] Initialization completed");
    Serial.printf("[ALARM] Current state: %s\n", alarmState.enabled ? "ENABLED" : "DISABLED");
    Serial.println("[ALARM] Module ready");
}

// Set alarm state
void alarm_set(bool enabled) {
    Serial.printf("[ALARM] Setting state to: %s\n", enabled ? "ENABLED" : "DISABLED");
    
    alarmState.enabled = enabled;
    
    // Save to storage
    alarmPreferences.putBool("enabled", enabled);
    
    // If enabled, start ringing immediately
    if (enabled) {
        alarmRinging = true;
        Serial.println("[ALARM] Triggered");
    } else {
        alarmRinging = false;
        beep_stop();
        Serial.println("[ALARM] Stopped");
    }
}

// Stop alarm
void alarm_stop() {
    if (alarmRinging) {
        alarmRinging = false;
        alarmState.enabled = false;
        beep_stop();
        Serial.println("[ALARM] Stopped by user");
    }
}

// Handle MQTT messages
void alarm_handle_mqtt(const char* topic, const char* payload) {
    // Parse JSON format
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);
    
    if (error) {
        Serial.printf("[ALARM] JSON parsing error: %s\n", error.c_str());
        return;
    }
    
    // Check command type
    String command = doc["command"];
    if (command != "alarm") {
        return;  // Not an alarm command, return
    }
    
    // Check action type
    String action = doc["action"];
    if (action == "enable") {
        alarm_set(true);
    } else if (action == "disable") {
        alarm_set(false);
    } else if (action == "stop") {
        alarm_stop();
    } else if (action == "clear") {
        alarm_clear_settings();
    } else {
        Serial.println("[ALARM] Unknown operation");
    }
}

// Handle key events
void alarm_handle_key() {
    key_scan();
    
    if (alarmRinging) {
        // If alarm is ringing, check for long press
        if (key_is_long_pressed()) {
            alarm_stop();
            Serial.println("[ALARM] Stopped by long press");
        }
    } else {
        // If alarm is not ringing, check for click
        if (key_is_clicked()) {
            // Clear WiFi and MQTT configuration
            preferences.begin("wifi-config", false);
            preferences.clear();
            preferences.end();
            
            preferences.begin("mqtt-config", false);
            preferences.clear();
            preferences.end();
            
            Serial.println("[SYSTEM] WiFi and MQTT configurations cleared");
            
            // Restart device
            ESP.restart();
        }
    }
}

// Clear settings
void alarm_clear_settings() {
    alarmPreferences.remove("enabled");
    alarmState.enabled = false;
    alarmRinging = false;
    beep_stop();
    Serial.println("[ALARM] Settings cleared");
}

// Handle alarm ringing (called in main loop)
void alarm_ring() {
    if (alarmRinging) {
        Serial.println("[ALARM] Ringing...");
        beep_fast();  // Use fast beep mode
    }
}

// Get alarm ringing status
bool alarm_is_ringing() {
    return alarmRinging;
} 