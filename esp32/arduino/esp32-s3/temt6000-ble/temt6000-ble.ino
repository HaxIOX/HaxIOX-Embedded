#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define TEMT6000_PIN 19  // 模拟引脚接 TEMT6000

#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;

#define LED_A 10
#define LED_B 11

void led_init() {
  pinMode(LED_A, OUTPUT);
  pinMode(LED_B, OUTPUT);
  digitalWrite(LED_A, LOW);
  digitalWrite(LED_B, LOW);
}

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) {
    String rxValue = pChar->getValue().c_str();
    if (rxValue.length() > 0) {
      Serial.print("📩 收到 BLE 指令: ");
      Serial.println(rxValue.c_str());

      if (rxValue == "1") {
        digitalWrite(LED_A, HIGH);
        Serial.println("💡 LED 已点亮");
        pChar->setValue("ok");
        pChar->notify();
      } else {
        Serial.println("⚠️ 无效指令");
      }
    }
  }
};

void ble_init() {
  BLEDevice::init("ESP32-BLE");
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(BLEUUID((uint16_t)0xFFE0));

  pCharacteristic = pService->createCharacteristic(
    BLEUUID((uint16_t)0xFFE1),
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  pCharacteristic->setValue("Hello BLE!");
  pCharacteristic->addDescriptor(new BLE2902());
  pCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(BLEUUID((uint16_t)0xFFE0));
  pAdvertising->start();

  Serial.println("📡 等待 BLE 连接...");
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  ble_init();
  led_init();
}

void loop() {
  int rawValue = analogRead(TEMT6000_PIN);
  float voltage = rawValue * (3.3 / 4095.0);  // 转为电压
  float lux = voltage * 200.0;  // 简易估算

  String data = "temt6000 | ADC: " + String(rawValue) +
                " | Voltage: " + String(voltage, 2) +
                "V | Lux: " + String(lux, 2);

  Serial.println(data);
  pCharacteristic->setValue(data.c_str());
  pCharacteristic->notify();

  delay(1000);
}
