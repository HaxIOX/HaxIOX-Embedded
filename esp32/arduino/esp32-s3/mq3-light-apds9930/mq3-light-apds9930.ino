// #include <Arduino.h>
// #include <Wire.h>
// #include <Adafruit_Sensor.h>
// #include <Adafruit_TSL2591.h>
// #include <iarduino_APDS9930.h>
// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEServer.h>
// #include <BLE2902.h>

// #define TEMT6000_PIN 4  // TEMT6000 传感器接 GPIO4
// #define MQ_3_PIN 19     // MQ-3 酒精传感器 GPIO12
// #define TSL2591_SDA 8
// #define TSL2591_SCL 9
// #define APDS9930_SDA 10
// #define APDS9930_SCL 11

// // **传感器配置**
// Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);
// iarduino_APDS9930 apds;

// // **定义 BLE UUID**
// #define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
// #define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

// BLEServer* pServer = NULL;
// BLECharacteristic* pCharacteristic = NULL;

// TwoWire Wire_TSL = TwoWire(0);
// TwoWire Wire_APDS = TwoWire(1);

// // **初始化 TSL2591 传感器**
// void TSL2591_init() {
//     Wire.begin(TSL2591_SDA, TSL2591_SCL);
//     if (!tsl.begin()) {
//         Serial.println("❌ 未检测到 TSL2591 传感器，请检查接线！");
//         while(1);
//     }
//     Serial.println("✅ TSL2591 传感器初始化完成");
//     tsl.setGain(TSL2591_GAIN_MED);
//     tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
// }

// // **初始化 APDS-9930 传感器**
// void APDS9930_init() {
//     Wire.begin(APDS9930_SDA, APDS9930_SCL);
//     if (!apds.begin()) {
//         Serial.println("❌ 未检测到 APDS-9930 传感器，请检查接线！");
//         while(1);
//     }
//     Serial.println("✅ APDS-9930 传感器初始化完成");
// }

// // **初始化 TEMT6000**
// void TEMT6000_init() {
//     analogReadResolution(12);
//     Serial.println("✅ TEMT6000 光照传感器初始化完成");
// }

// // **初始化 MQ-3 传感器**
// void MQ_3_init() {
//     analogReadResolution(12);
//     analogSetAttenuation(ADC_11db);
//     Serial.println("✅ MQ-3 酒精传感器已初始化");
// }

// // **读取 TSL2591 光照数据**
// float TSL2591_read() {
//     uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
//     uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
//     float lux = tsl.calculateLux(visible, infrared);
    
//     Serial.printf("💡 TSL2591 光照: 可见光=%d, 红外光=%d, Lux=%.2f\n", visible, infrared, lux);
//     return lux;
// }

// // **读取 APDS-9930 光照数据**
// float APDS9930_Light_read() {
//     float light = apds.getLight();
//     Serial.printf("💡 APDS-9930 光照: Lux=%.2f\n", light);
//     return light;
// }

// // **读取 TEMT6000 光照数据**
// float TEMT6000_read() {
//     int sensorValue = analogRead(TEMT6000_PIN);
//     float voltage = sensorValue * (3.3 / 4095.0);
//     Serial.printf("💡 TEMT6000 光照: ADC=%d, Voltage=%.2fV\n", sensorValue, voltage);
//     return voltage;
// }

// // **读取 MQ-3 酒精浓度**
// float MQ_3_read() {
//     int adcValue = analogRead(MQ_3_PIN);
//     float voltage = adcValue * (3.3 / 4095.0);
//     voltage = constrain(voltage, 1.9, 3.3);
//     float percentage = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
//     percentage = constrain(percentage, 0, 100);
    
//     Serial.printf("🍺 MQ-3 酒精浓度: ADC=%d, Voltage=%.2fV, Percentage=%.2f%%\n", adcValue, voltage, percentage);
//     return percentage;
// }

// // **初始化 BLE**
// void setup() {
//     Serial.begin(115200);


//     TEMT6000_init();
//     MQ_3_init();
//     APDS9930_init();
//         TSL2591_init();
//     Serial.println("🔵 正在启动 BLE 服务...");

//     BLEDevice::init("ESP32-S3oooo");
//     pServer = BLEDevice::createServer();

//     BLEService* pService = pServer->createService(BLEUUID((uint16_t)0xFFE0));
//     pCharacteristic = pService->createCharacteristic(
//                         BLEUUID((uint16_t)0xFFE1),
//                         BLECharacteristic::PROPERTY_READ | 
//                         BLECharacteristic::PROPERTY_WRITE | 
//                         BLECharacteristic::PROPERTY_NOTIFY);

//     pCharacteristic->addDescriptor(new BLE2902());

//     pService->start();
//     BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
//     pAdvertising->addServiceUUID(BLEUUID((uint16_t)0xFFE0));
//     pAdvertising->start();

//     Serial.println("✅ BLE UART 初始化完成，等待连接...");
// }

// char bleCommand = '0';  // 默认发送 TSL2591 光照数据

// void loop() {
//     // **检查 BLE 指令**
//     if (pCharacteristic->getValue().length() > 0) {
//         String received = pCharacteristic->getValue().c_str();
//         received.trim();

//         Serial.println("📩 收到 BLE 数据: " + received);

//         // **设置对应模式**
//         if (received == "0") {
//             bleCommand = '0';
//             Serial.println("模式: 发送 TSL2591 光照数据");
//         } else if (received == "1") {
//             bleCommand = '1';
//             Serial.println("模式: 发送 APDS-9930 光照数据");
//         } else if (received == "2") {
//             bleCommand = '2';
//             Serial.println("模式: 发送 TEMT6000 光照数据");
//         } else if (received == "3") {
//             bleCommand = '3';
//             Serial.println("模式: 发送 MQ-3 酒精浓度");
//         } else {
//             Serial.println("❌ 无效指令，保持当前模式");
//         }
//     }

//     String data;

//     if (bleCommand == '0') { // **TSL2591 光照数据**
//         float lux = TSL2591_read();
//         data = "TSL2591光照: Lux=" + String(lux, 2) + "\n";
//     } 
//     else if (bleCommand == '1') { // **APDS-9930 光照数据**
//         float lux = APDS9930_Light_read();
//         data = "APDS-9930 光照: Lux=" + String(lux, 2) + "\n";
//     } 
//     else if (bleCommand == '2') { // **TEMT6000 光照数据**
//         float voltage = TEMT6000_read();
//         data = "TEMT6000 光照: Voltage=" + String(voltage, 2) + "V\n";
//     } 
//     else if (bleCommand == '3') { // **MQ-3 酒精浓度**
//         float alcoholPercentage = MQ_3_read();
//         data = "酒精浓度: " + String(alcoholPercentage, 2) + "%\n";
//     }

//     // **打印 & 发送数据**
//     Serial.print(data);
//     pCharacteristic->setValue(data.c_str());
//     pCharacteristic->notify();

//     delay(1000);
// }






#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_TSL2591.h>
#include <iarduino_APDS9930.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define TEMT6000_PIN 4
#define MQ_3_PIN 19
#define I2C_SDA 8
#define I2C_SCL 9

Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);
iarduino_APDS9930 apds;

#define SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;

void TSL2591_init() {
    if (!tsl.begin()) {
        Serial.println("\u274C TSL2591 初始化失败");
        while(1);
    }
    Serial.println("\u2705 TSL2591 初始化成功");
    tsl.setGain(TSL2591_GAIN_MED);
    tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
}

void APDS9930_init() {
    if (!apds.begin()) {
        Serial.println("\u274C APDS-9930 初始化失败");
        while(1);
    }
    Serial.println("\u2705 APDS-9930 初始化成功");
}

void TEMT6000_init() {
    analogReadResolution(12);
    Serial.println("\u2705 TEMT6000 光照初始化");
}

void MQ_3_init() {
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    Serial.println("\u2705 MQ-3 酒精初始化");
}

float TSL2591_read() {
    uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
    uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
    float lux = tsl.calculateLux(visible, infrared);
    Serial.printf("TSL2591: 可见=%d, 红外=%d, Lux=%.2f\n", visible, infrared, lux);
    return lux;
}

float APDS9930_Light_read() {
    float light = apds.getLight();
    Serial.printf("APDS-9930: Lux=%.2f\n", light);
    return light;
}

float TEMT6000_read() {
    int val = analogRead(TEMT6000_PIN);
    float voltage = val * (3.3 / 4095.0);
    Serial.printf("TEMT6000: ADC=%d, Voltage=%.2fV\n", val, voltage);
    return voltage;
}

float MQ_3_read() {
    int val = analogRead(MQ_3_PIN);
    float voltage = val * (3.3 / 4095.0);
    voltage = constrain(voltage, 1.9, 3.3);
    float percent = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
    percent = constrain(percent, 0, 100);
    Serial.printf("MQ-3: ADC=%d, Voltage=%.2fV, %%=%.2f%%\n", val, voltage, percent);
    return percent;
}

void setup() {
    Serial.begin(115200);
    Wire.begin(I2C_SDA, I2C_SCL);  // 使用同一 I2C 总线
    TSL2591_init();
    APDS9930_init();
    TEMT6000_init();
    MQ_3_init();

    BLEDevice::init("ESP32-S3 BLE Sensors");
    pServer = BLEDevice::createServer();
    BLEService* pService = pServer->createService(BLEUUID((uint16_t)0xFFE0));

    pCharacteristic = pService->createCharacteristic(
                        BLEUUID((uint16_t)0xFFE1),
                        BLECharacteristic::PROPERTY_READ | 
                        BLECharacteristic::PROPERTY_WRITE | 
                        BLECharacteristic::PROPERTY_NOTIFY);
    pCharacteristic->addDescriptor(new BLE2902());

    pService->start();
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(BLEUUID((uint16_t)0xFFE0));
    pAdvertising->start();

    Serial.println("\u2705 BLE 启动完成");
}

char bleCommand = '0';

void loop() {
    if (pCharacteristic->getValue().length() > 0) {
        String cmd = pCharacteristic->getValue().c_str();
        cmd.trim();
        if (cmd == "0" || cmd == "1" || cmd == "2" || cmd == "3") {
            bleCommand = cmd.charAt(0);
        }
    }

    String data;
    if (bleCommand == '0') {
        data = "TSL2591 Lux: " + String(TSL2591_read(), 2);
    } else if (bleCommand == '1') {
        data = "APDS9930 Lux: " + String(APDS9930_Light_read(), 2);
    } else if (bleCommand == '2') {
        data = "TEMT6000 V: " + String(TEMT6000_read(), 2);
    } else if (bleCommand == '3') {
        data = "MQ-3 %: " + String(MQ_3_read(), 2);
    }

    Serial.println(data);
    pCharacteristic->setValue(data.c_str());
    pCharacteristic->notify();
    delay(1000);
}




