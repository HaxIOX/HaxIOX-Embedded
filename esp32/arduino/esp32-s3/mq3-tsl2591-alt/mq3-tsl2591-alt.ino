// #include <Arduino.h>
// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEServer.h>
// #include <BLE2902.h>

// BLEServer *pServer = NULL;
// BLECharacteristic *pCharacteristic = NULL;

// void setup() {
//     Serial.begin(115200);
    
//     // 初始化 BLE 设备
//     BLEDevice::init("ESP32-S3-BLE");

//     // 创建 BLE 服务器
//     pServer = BLEDevice::createServer();
    
//     // 创建 BLE 服务
//     BLEService *pService = pServer->createService(BLEUUID((uint16_t)0xFFE0));

//     // 创建 BLE 特征值（添加 Notify 以支持通知）
//     pCharacteristic = pService->createCharacteristic(
//                         BLEUUID((uint16_t)0xFFE1),
//                         BLECharacteristic::PROPERTY_READ | 
//                         BLECharacteristic::PROPERTY_WRITE | 
//                         BLECharacteristic::PROPERTY_NOTIFY // 添加 Notify 以支持通知
//                       );

//     // 添加 CCCD 使 Notify 可用
//     pCharacteristic->addDescriptor(new BLE2902());

//     // 启动 BLE 服务
//     pService->start();

//     // 启用 BLE 广播
//     BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
//     pAdvertising->addServiceUUID(BLEUUID((uint16_t)0xFFE0));
//     pAdvertising->start();

//     Serial.println("BLE UART 初始化完成，等待连接...");
// }

// void loop() {
//     if (pCharacteristic->getValue().length() > 0) {
//         String received = pCharacteristic->getValue().c_str();
//         Serial.println("收到 BLE 数据: " + received);

//         // 发送回显数据并触发通知
//         pCharacteristic->setValue(received.c_str());
//         pCharacteristic->notify(); // 触发通知
//         pCharacteristic->setValue("");
//     }
//     delay(100);
// }

// #include <Arduino.h>
// #include <Wire.h>
// #include <Adafruit_Sensor.h>
// #include <Adafruit_TSL2591.h>

// #include <BLEDevice.h>
// #include <BLEServer.h>
// #include <BLEUtils.h>
// #include <BLE2902.h>

// // 初始化 TSL2591 传感器
// Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);
// #define MQ3_PIN 4  // 酒精传感器 GPIO4

// #define MIN_VOLTAGE 1.9
// #define MAX_VOLTAGE 5.0

// // 定义 BLE 服务 UUID
// #define SERVICE_UUID "12345678-1234-5678-1234-56789abcdef0"
// #define CHARACTERISTIC_UUID "abcdef01-1234-5678-1234-56789abcdef0"

// BLEServer* pServer = nullptr;
// BLECharacteristic* pCharacteristic = nullptr;
// bool deviceConnected = false;

// // 🔹 服务器回调（用于 BLE 设备连接/断开）
// class MyServerCallbacks : public BLEServerCallbacks {
//     void onConnect(BLEServer* pServer) override {
//         deviceConnected = true;
//         Serial.println("✅ 设备已连接");
//     }

//     void onDisconnect(BLEServer* pServer) override {
//         deviceConnected = false;
//         Serial.println("❌ 设备已断开");
//     }
// };

// // 🔹 初始化光照传感器
// void TSL2591_init() {
//     Wire.begin(8, 9);  // SDA: GPIO8, SCL: GPIO9（ESP32-S3 标准 I2C 引脚）
//     if (!tsl.begin()) {
//         Serial.println("❌ 未检测到 TSL2591 传感器，请检查接线");
//         while (1);
//     }
//     Serial.println("✅ TSL2591 传感器初始化完成");
//     tsl.setGain(TSL2591_GAIN_MED);  // 设置增益
//     tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
// }

// // 🔹 初始化 MQ-3 传感器
// void MQ_3_init() {
//     analogReadResolution(12);
//     analogSetAttenuation(ADC_11db);
//     Serial.println("✅ MQ-3 酒精传感器已初始化");
// }

// // 🔹 读取 MQ-3 数据
// float MQ_3_read() {
//     int adcValue = analogRead(MQ3_PIN);
//     float voltage = adcValue * (3.3 / 4095.0);
//     voltage = constrain(voltage, MIN_VOLTAGE, MAX_VOLTAGE);
//     float percentage = ((voltage - MIN_VOLTAGE) / (MAX_VOLTAGE - MIN_VOLTAGE)) * 100.0;
//     percentage = constrain(percentage, 0, 100);
    
//     Serial.printf("🍺 酒精浓度: ADC=%d, Voltage=%.2fV, Percentage=%.2f%%\n", adcValue, voltage, percentage);
//     return percentage;
// }

// // 🔹 读取光照传感器数据
// float TSL2591_read() {
//     uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
//     uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
//     float lux = tsl.calculateLux(visible, infrared);
    
//     Serial.printf("💡 光照强度: 可见光=%d, 红外光=%d, Lux=%.2f\n", visible, infrared, lux);
//     return lux;
// }

// // 🔹 设置 BLE 并广播
// void setup() {
//     Serial.begin(115200);
//     MQ_3_init();
//     TSL2591_init();
//     Serial.println("🔵 正在启动 BLE 服务...");

//     // 初始化 BLE 设备
//     BLEDevice::init("ESP32-S3-BLE");
//     pServer = BLEDevice::createServer();
//     pServer->setCallbacks(new MyServerCallbacks());

//     // 创建 BLE 服务
//     BLEService* pService = pServer->createService(SERVICE_UUID);

//     // 创建 BLE 特征值（支持 Notify）
//     pCharacteristic = pService->createCharacteristic(
//                         CHARACTERISTIC_UUID,
//                         BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    
//     // 添加 CCCD 使 Notify 可用
//     pCharacteristic->addDescriptor(new BLE2902());

//     // 启动服务 & 广播
//     pService->start();
//     BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
//     pAdvertising->addServiceUUID(SERVICE_UUID);
//     pAdvertising->start();

//     Serial.println("✅ BLE 服务已启动，等待设备连接...");
// }

// // 🔹 主要循环
// void loop() {
//     if (deviceConnected) {
//         float alcohol = MQ_3_read();
//         float lux = TSL2591_read();

//         // 组合数据并发送
//         String data = "酒精浓度: " + String(alcohol, 2) + "% | 光照: " + String(lux, 2) + " Lux";
//         pCharacteristic->setValue(data.c_str());
//         pCharacteristic->notify();

//         Serial.println("📡 发送数据: " + data);
//     }

//     delay(1000);  // 每秒读取一次
// }



// #include <Arduino.h>
// #include <Wire.h>
// #include <Adafruit_Sensor.h>
// #include <Adafruit_TSL2591.h>
// #include <BLEDevice.h>
// #include <BLEServer.h>
// #include <BLEUtils.h>
// #include <BLE2902.h>

// // **传感器 & BLE 配置**
// Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);
// #define MQ3_PIN 4  // 酒精传感器 GPIO4

// #define SERVICE_UUID        "12345678-1234-5678-1234-56789abcdef0"
// #define CHARACTERISTIC_UUID "abcdef01-1234-5678-1234-56789abcdef0"

// BLEServer* pServer = nullptr;
// BLECharacteristic* pCharacteristic = nullptr;
// bool deviceConnected = false;

// // **BLE 设备回调**
// class MyServerCallbacks : public BLEServerCallbacks {
//     void onConnect(BLEServer* pServer) override {
//         deviceConnected = true;
//         Serial.println("✅ 设备已连接，开始发送数据...");
//     }

//     void onDisconnect(BLEServer* pServer) override {
//         deviceConnected = false;
//         Serial.println("❌ 设备已断开，停止发送数据...");
//     }
// };

// // **初始化 TSL2591 光照传感器**
// void TSL2591_init() {
//     Wire.begin(8, 9);  // SDA: GPIO8, SCL: GPIO9（ESP32-S3 标准 I2C）
//     if (!tsl.begin()) {
//         Serial.println("❌ 未检测到 TSL2591 传感器，请检查接线！");
//         while (1);
//     }
//     Serial.println("✅ TSL2591 传感器初始化完成");
//     tsl.setGain(TSL2591_GAIN_MED);
//     tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
// }

// // **初始化 MQ-3 酒精传感器**
// void MQ_3_init() {
//     analogReadResolution(12);
//     analogSetAttenuation(ADC_11db);
//     Serial.println("✅ MQ-3 酒精传感器已初始化");
// }

// // **读取 MQ-3 传感器数据**
// float MQ_3_read() {
//     int adcValue = analogRead(MQ3_PIN);
//     float voltage = adcValue * (3.3 / 4095.0);
//     voltage = constrain(voltage, 1.9, 5.0);
//     float percentage = ((voltage - 1.9) / (5.0 - 1.9)) * 100.0;
//     percentage = constrain(percentage, 0, 100);
    
//     Serial.printf("🍺 酒精浓度: ADC=%d, Voltage=%.2fV, Percentage=%.2f%%\n", adcValue, voltage, percentage);
//     return percentage;
// }

// // **读取光照传感器数据**
// float TSL2591_read() {
//     uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
//     uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
//     float lux = tsl.calculateLux(visible, infrared);
    
//     Serial.printf("💡 光照强度: 可见光=%d, 红外光=%d, Lux=%.2f\n", visible, infrared, lux);
//     return lux;
// }

// // **初始化 BLE**
// void setup() {
//     Serial.begin(115200);
//     MQ_3_init();
//     TSL2591_init();
//     Serial.println("🔵 正在启动 BLE 服务...");

//     // 初始化 BLE 设备
//     BLEDevice::init("ESP32-S3-BLE");
//     pServer = BLEDevice::createServer();
//     pServer->setCallbacks(new MyServerCallbacks());

//     // 创建 BLE 服务
//     BLEService* pService = pServer->createService(SERVICE_UUID);

//     // 创建 BLE 特征值（支持 Notify）
//     pCharacteristic = pService->createCharacteristic(
//                         CHARACTERISTIC_UUID,
//                         BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    
//     // **添加 CCCD 使 Notify 可用**
//     pCharacteristic->addDescriptor(new BLE2902());

//     // 启动服务 & 广播
//     pService->start();
//     BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
//     pAdvertising->addServiceUUID(SERVICE_UUID);
//     pAdvertising->start();

//     Serial.println("✅ BLE 服务已启动，等待设备连接...");
// }

// // **自动发送数据**
// void loop() {
//     if (deviceConnected) {
//         float alcohol = MQ_3_read();
//         float lux = TSL2591_read();

//         // 组合数据
//         String data = "酒精: " + String(alcohol, 2) + "% | 光照: " + String(lux, 2) + " Lux";
//         pCharacteristic->setValue(data.c_str());
//         pCharacteristic->notify();  // **自动发送数据**

//         Serial.println("📡 发送数据: " + data);
//     }

//     delay(1000);  // 每秒发送一次
// }

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_TSL2591.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// **传感器配置**
Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);
#define MQ3_PIN 4  // 酒精传感器 GPIO4

// **定义 BLE UUID**
#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;

// **初始化 TSL2591 传感器**
void TSL2591_init() {
    Wire.begin(8, 9);  // **ESP32-S3 标准 I2C 引脚**（SDA: GPIO8, SCL: GPIO9）
    if (!tsl.begin()) {
        Serial.println("❌ 未检测到 TSL2591 传感器，请检查接线！");
        while (1);
    }
    Serial.println("✅ TSL2591 传感器初始化完成");
    tsl.setGain(TSL2591_GAIN_HIGH);
    tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
}

// **初始化 MQ-3 传感器**
void MQ_3_init() {
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    Serial.println("✅ MQ-3 酒精传感器已初始化");
}

// **读取 MQ-3 传感器数据**
float MQ_3_read() {
    int adcValue = analogRead(MQ3_PIN);
    float voltage = adcValue * (3.3 / 4095.0);
    voltage = constrain(voltage, 1.9, 5.0);
    float percentage = ((voltage - 1.9) / (5.0 - 1.9)) * 100.0;
    percentage = constrain(percentage, 0, 100);
    
    Serial.printf("🍺 酒精浓度: ADC=%d, Voltage=%.2fV, Percentage=%.2f%%\n", adcValue, voltage, percentage);
    return percentage;
}

// **读取光照传感器数据**
float TSL2591_read() {
    uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
    uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
    float lux = tsl.calculateLux(visible, infrared);
    
    Serial.printf("💡 光照强度: 可见光=%d, 红外光=%d, Lux=%.2f\n", visible, infrared, lux);
    return lux;
}

// **初始化 BLE**
void setup() {
    Serial.begin(115200);
    MQ_3_init();
    TSL2591_init();
    Serial.println("🔵 正在启动 BLE 服务...");

    // 初始化 BLE 设备
    BLEDevice::init("ESP32-S3-BLE");

    // 创建 BLE 服务器
    pServer = BLEDevice::createServer();

    // 创建 BLE 服务
    BLEService* pService = pServer->createService(BLEUUID((uint16_t)0xFFE0));

    // 创建 BLE 特征值（支持 Notify）
    pCharacteristic = pService->createCharacteristic(
                        BLEUUID((uint16_t)0xFFE1),
                        BLECharacteristic::PROPERTY_READ | 
                        BLECharacteristic::PROPERTY_WRITE | 
                        BLECharacteristic::PROPERTY_NOTIFY);

    // **添加 CCCD 使 Notify 可用**
    pCharacteristic->addDescriptor(new BLE2902());

    // 启动服务 & 广播
    pService->start();
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(BLEUUID((uint16_t)0xFFE0));
    pAdvertising->start();

    Serial.println("✅ BLE UART 初始化完成，等待连接...");
}

// **自动推送传感器数据**
void loop() {
//  if (pCharacteristic->getValue().length() > 0) {
//         String received = pCharacteristic->getValue().c_str();
//         Serial.println("📩 收到 BLE 数据: " + received);
//     }

//     // **读取传感器数据**
//     float alcohol = MQ_3_read();
//     float lux = TSL2591_read();

//     // **组合数据并回传（添加 `\n` 让 BLE 终端换行显示）**
//     String data = "酒精: " + String(alcohol, 2) + "%\n光照: " + String(lux, 2) + " Lux\n";
    
//     pCharacteristic->setValue(data.c_str());
//     pCharacteristic->notify();
//     pCharacteristic->setValue("");  // **清空值，防止重复发送**

//     delay(1000);  // 每秒读取一次
 // **读取传感器数据**
    int adcValue = analogRead(MQ3_PIN);
    float voltage = adcValue * (3.3 / 4095.0);
    voltage = constrain(voltage, 1.9, 5.0);
    float alcoholPercentage = ((voltage - 1.9) / (5.0 - 1.9)) * 100.0;
    alcoholPercentage = constrain(alcoholPercentage, 0, 100);

    uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
    uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
    float lux = tsl.calculateLux(visible, infrared);

    // **构造完整数据字符串**
    String data;
    data += "酒精: ADC=" + String(adcValue) + ", Voltage=" + String(voltage, 2) + "V, Percentage=" + String(alcoholPercentage, 2) + "%\n";
    data += "光照: 可见光=" + String(visible) + ", 红外光=" + String(infrared) + ", Lux=" + String(lux, 2) + "\n";

    // **打印到串口（确保与 BLE 发送内容一致）**
    Serial.print(data);

    // **发送到 BLE**
    pCharacteristic->setValue(data.c_str());
    pCharacteristic->notify();
    pCharacteristic->setValue("");  // **清空值，防止重复发送**

    delay(1000);  // 每秒读取一次
}
