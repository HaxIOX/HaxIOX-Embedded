#include <Arduino.h>
#include <Adafruit_Sensor.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define MQ_3_PIN 4

#define SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;

void MQ_3_init() {
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  Serial.println("\u2705 MQ-3 酒精初始化");
}

float MQ_3_read() {
  int val = analogRead(MQ_3_PIN);
  float voltage = val * (3.3 / 4095.0);
  voltage = constrain(voltage, 1.9, 3.3);
  float percent = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
  percent = constrain(percent, 0, 100);
  // Serial.printf("MQ-3: ADC=%d, Voltage=%.2fV, %%=%.2f%%\n", val, voltage, percent);
  return percent;
}

void setup() {
  Serial.begin(115200);
  MQ_3_init();

  BLEDevice::init("MQ-3_Sensor");
  pServer = BLEDevice::createServer();
  BLEService* pService = pServer->createService(BLEUUID((uint16_t)0xFFE0));

  pCharacteristic = pService->createCharacteristic(
    BLEUUID((uint16_t)0xFFE1),
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY);
  pCharacteristic->addDescriptor(new BLE2902());

  pService->start();
  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(BLEUUID((uint16_t)0xFFE0));
  pAdvertising->start();

  Serial.println("\u2705 BLE 启动完成");
}



void loop() {
  int raw = analogRead(MQ_3_PIN);

  float voltage = raw * (3.3 / 4095.0);

  float percent = MQ_3_read();

  String payload = "adc=" + String(raw) + ", vol=" + String(voltage, 2) + "V"+"\n";
  // String payload = "adc=" + String(raw) + ", vol=" + String(voltage, 2) + "V, %=" + String(percent, 2) + "%"+"\n";
  Serial.println(payload);
  pCharacteristic->setValue(payload.c_str());
  pCharacteristic->notify();

  delay(1000);
}
