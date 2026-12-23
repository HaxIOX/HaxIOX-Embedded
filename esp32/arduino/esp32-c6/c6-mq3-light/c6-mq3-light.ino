#include <BTAddress.h>
#include <BTAdvertisedDevice.h>
#include <BTScan.h>
#include <BluetoothSerial.h>

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_TSL2591.h>
// #include "BluetoothSerial.h"

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// 初始化 TSL2591 传感器
Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);
#define MQ3_PIN 4   // 传感器接入 GPIO4
// #define MIN_VOLTAGE 0.5  // 假设最小电压为 0.1V
#define MIN_VOLTAGE 1.9  // 假设最小电压为 0.1V
// #define MAX_VOLTAGE 3.3  // 假设最大电压为 2.5V（根据实际校准）
#define MAX_VOLTAGE 5.0

// 定义 BLE 服务 UUID
#define SERVICE_UUID        "12345678-1234-5678-1234-56789abcdef0"
#define CHARACTERISTIC_UUID "abcdef01-1234-5678-1234-56789abcdef0"

BLEServer* pServer = nullptr;
BLECharacteristic* pCharacteristic = nullptr;
bool deviceConnected = false;


void TSL2591_init(void){
   // 初始化 I2C，ESP32-C6 使用 GPIO8 和 GPIO9
  Wire.begin(8, 9); // SDA, SCL
  // 初始化 TSL2591
  if (!tsl.begin()) {
    Serial.println("TSL2591 not found. read your wiring!");
    while (1);
  }
  Serial.println("TSL2591 sensor initialized.");
  // 设置传感器增益和积分时间
  tsl.setGain(TSL2591_GAIN_MED);                      // 可选: LOW, MED, HIGH, MAX
  tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);       // 可选: 100ms, 200ms, 300ms...
} 
void MQ_3_init(void){
  analogReadResolution(12);    // 设置 ADC 分辨率为 12 位
  analogSetAttenuation(ADC_11db); // 设置 ADC 衰减，支持 0-3.3V
  Serial.println("ESP32 MQ-3 Sensor Initialized");
}
void MQ_3_read(void){
  int adcValue = analogRead(MQ3_PIN); // 读取 ADC 值
  // 将 ADC 值转换为电压
  float voltage = adcValue * (3.3 / 4095.0);
  // 如果电压低于最小电压，设置为最小电压
  if (voltage < MIN_VOLTAGE) {
    voltage = MIN_VOLTAGE;
  }
  // 将电压换算成百分比
  float percentage = ((voltage - MIN_VOLTAGE) / (MAX_VOLTAGE - MIN_VOLTAGE)) * 100.0;
  percentage = constrain(percentage, 0, 100); // 限制百分比范围在 0-100%
  // 打印结果
  Serial.print("酒精浓度： ");
  Serial.print("ADC Value: ");
  Serial.print(adcValue);
  Serial.print(" | Voltage: ");
  Serial.print(voltage, 2);
  Serial.print("V | Percentage: ");
  Serial.print(percentage, 2);
  Serial.println("%");
}
void TSL2591_read(void){
// 读取光照数据
  uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
  uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
  uint32_t fullSpectrum = tsl.getFullLuminosity();
  float lux = tsl.calculateLux(visible, infrared);
  // 输出数据
  Serial.print("光照强度： ");
  Serial.print("Visible: ");
  Serial.print(visible);
  Serial.print(" | Infrared: ");
  Serial.print(infrared);
  Serial.print(" | Lux: ");
  Serial.println(lux, 2);
}
void setup() {
  MQ_3_init();
  TSL2591_init();
    Serial.begin(115200);
    Serial.println("Starting BLE...");

    BLEDevice::init("ESP32-C6-BLE");
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService* pService = pServer->createService(SERVICE_UUID);
    pCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID,
                        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
                      );

    pService->start();
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->start();
    
    Serial.println("BLE Service Started. Waiting for connections...");
 
}

// 服务器回调
class MyServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("Device Connected!");
    }
    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("Device Disconnected!");
    }
};
void loop() {
    if (deviceConnected) {
        static int counter = 0;
        String message = "Hello BLE #" + String(counter++);
        pCharacteristic->setValue(message.c_str());
        pCharacteristic->notify();
        Serial.println("Sent: " + message);
    }
  MQ_3_read();
  TSL2591_read();
  delay(1000);  // 每秒读取一次
}
