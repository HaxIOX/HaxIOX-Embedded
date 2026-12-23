// mqtt.h
#pragma once
#include <Arduino.h>
#include "ble.h"
#include <NimBLEDevice.h>

extern NimBLEScan* pBLEScan;
extern bool enableBLEProvisioning;
void setupMQTT();
void mqttLoop();
void MQTT_init(const char* server, uint16_t port, const char* clientId, const char* subTopic, void (*callback)(char*, byte*, unsigned int));
String getUniqueClientId() ;
void mqttPublish(const char* topic, const char* payload);
void mqttCallback(char* topic, byte* payload, unsigned int length);