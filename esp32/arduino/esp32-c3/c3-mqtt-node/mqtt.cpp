#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "mqtt.h"
#include "radar.h"
#include "ota.h"
#include <esp_system.h>
#include "led.h"
#include "alarm.h"

WiFiClient espClient;
PubSubClient client(espClient);

const char *subscribeTopic = nullptr;
const char *client_id = nullptr;

void mqtt_subscribe(const char* topic) {
    if (client.connected()) {
        client.subscribe(topic);
        Serial.printf("[MQTT] Subscribed to topic: %s\n", topic);
    } else {
        Serial.println("[MQTT] Not connected, cannot subscribe");
    }
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++)
    message += (char)payload[i];
  Serial.printf("[MQTT] Received message: %s\n", message.c_str());
  Serial.printf("[MQTT] Topic: %s\n", topic);

  // Parse JSON format
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, message);
  if (err) {
    Serial.printf("[MQTT] JSON parsing failed: %s\n", err.c_str());
    return;
  }

  String command = doc["command"];
  String action = doc["action"];
  String url = doc["url"];
  bool enable = (action == "enable");

  Serial.printf("[MQTT] Parsed - Command: %s, Action: %s\n", command.c_str(), action.c_str());

  // Handle alarm commands
  if (command == "alarm") {
    Serial.println("[MQTT] Processing alarm command");
    if (action == "enable") {
      alarm_set(true);
    } else if (action == "disable") {
      alarm_set(false);
    } else if (action == "stop") {
      alarm_stop();
    } else if (action == "clear") {
      alarm_clear_settings();
    } else {
      Serial.println("[MQTT] Unknown alarm operation");
    }
  }
  // Handle other commands
  else if (command == "sleep")
    sendCommand(CTRL_SLEEP, enable);
  else if (command == "heart")
    sendCommand(CTRL_HEART, enable);
  else if (command == "breath")
    sendCommand(CTRL_BREATH, enable);
  else if (command == "presence")
    sendCommand(CTRL_PRESENCE, enable);
  else if (command == "ota")
    performOTA(doc["url"]);
  else if (command == "ble") {
    enableBLEProvisioning = enable;
    if (enableBLEProvisioning) {
      Serial.println("[BLE] Provisioning enabled");
    } else {
      Serial.println("[BLE] Provisioning disabled");
      if (pBLEScan && pBLEScan->isScanning()) {
        pBLEScan->stop();
        Serial.println("[BLE] Scan stopped");
      }
    }
  } else
    Serial.println("[MQTT] Unknown command");
}

void MQTT_getServerInfo(String *server, int *port) {
  preferences.begin("mqtt-config", true);
  if (!preferences.isKey("mqtt_server") || !preferences.isKey("mqtt_port")) {
    Serial.println("[MQTT] No stored configuration found");
    preferences.end();
    return;
  } else {
    *server = preferences.getString("mqtt_server", "");
    *port = preferences.getUShort("mqtt_port", 0);
    preferences.end();
  }
}

void MQTT_init(const char *server, uint16_t port, const char *clientId, const char *subTopic, void (*callback)(char *, byte *, unsigned int)) {
  subscribeTopic = subTopic;
  client_id = clientId;
  client.setServer(server, port);
  client.setCallback(callback);
  setupMQTT();
}

void MQTT_save(const char *server, int port) {
  preferences.begin("mqtt-config", false);
  preferences.putString("mqtt_server", server);
  preferences.putUShort("mqtt_port", port);
  preferences.end();
  Serial.println("[MQTT] Configuration saved");
}

String getUniqueClientId() {
  uint64_t chipId = ESP.getEfuseMac();  // Get 64-bit chip MAC address
  char idStr[32];
  snprintf(idStr, sizeof(idStr), "ESP32Client-%08X", (uint32_t)(chipId & 0xFFFFFFFF));
  return String(idStr);
}

void mqttPublish(const char *topic, const char *payload) {
  if (client.connected()) {
    client.publish(topic, payload);
  } else {
    Serial.println("[MQTT] Not connected, publish failed");
  }
}

// Global variables
unsigned long lastMqttReconnectAttempt = 0;
const unsigned long mqttReconnectInterval = 2000;  // Reconnect every 2 seconds

void setupMQTT() {
  Serial.printf("[MQTT] Attempting connection, ClientID: %s\n", client_id);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[MQTT] WiFi not connected");
    return;
  }
  fastBlink();
  if (client.connect(client_id)) {
    Serial.println("[MQTT] Connection successful");
    alwaysOn(); 
    if (subscribeTopic) {
      client.subscribe(subscribeTopic);
      Serial.printf("[MQTT] Subscribed to: %s\n", subscribeTopic);
    }
    enableBLEProvisioning = false;  // Disable BLE provisioning after successful connection
  } else {
    Serial.printf("[MQTT] Connection failed, error code: %d\n", client.state());
    enableBLEProvisioning = true;  // Enable BLE provisioning
  }
}

void mqttLoop() {
  client.loop();
  if (!enableMQTT || client.connected()) {
    if (client.connected() && enableBLEProvisioning) {
      Serial.println("[MQTT] Connected, stopping BLE scan");
      enableBLEProvisioning = false;
      pBLEScan->stop();
    }
    return;
  }
  fastBlink();
  unsigned long now = millis();
  if (now - lastMqttReconnectAttempt < mqttReconnectInterval) {
    return;  // Not time to reconnect yet
  }
  lastMqttReconnectAttempt = now;
  Serial.printf("[MQTT] Reconnecting, ClientID: %s\n", client_id);
  bool ok = client.connect(client_id);
  if (ok) {
    Serial.println("[MQTT] Reconnection successful");
    alwaysOn(); 
    if (subscribeTopic) {
      client.subscribe(subscribeTopic);
      Serial.printf("[MQTT] Resubscribed to: %s\n", subscribeTopic);
    }
  } else {
    Serial.printf("[MQTT] Reconnection failed, error code: %d\n", client.state());
  }
}
