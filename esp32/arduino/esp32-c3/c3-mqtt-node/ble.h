#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <NimBLEDevice.h>   // ← 必须先让编译器看到 NimBLEScan 的定义
extern bool enableBLEProvisioning;
extern char *mqttServer;
extern int mqttPort;
extern String globalClientId;
extern PubSubClient client;
extern NimBLEScan* pBLEScan;
void ble_init();
void ble_loop();
