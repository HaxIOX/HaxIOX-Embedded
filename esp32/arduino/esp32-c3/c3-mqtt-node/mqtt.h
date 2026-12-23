// mqtt.h
#pragma once
#include <Arduino.h>
#include "ble.h"
#include <NimBLEDevice.h>
#include <Preferences.h>
extern Preferences preferences;
extern NimBLEScan *pBLEScan;
extern bool enableBLEProvisioning;
extern bool enableMQTT;
extern const char *mqttTopic;
extern const char *mqttStatus;

void setupMQTT();
void mqttLoop();
void MQTT_init(const char *server, uint16_t port, const char *clientId, const char *subTopic, void (*callback)(char *, byte *, unsigned int));
String getUniqueClientId();
void mqttPublish(const char *topic, const char *payload);
void mqttCallback(char *topic, byte *payload, unsigned int length);
void MQTT_save(const char *server, int port);
void MQTT_getServerInfo(String *server, int *port);
void mqtt_subscribe(const char* topic);