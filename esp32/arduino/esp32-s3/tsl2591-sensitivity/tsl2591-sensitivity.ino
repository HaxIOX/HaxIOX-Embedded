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
    tsl.setGain(TSL2591_GAIN_MED);
    tsl.setTiming(TSL2591_INTEGRATIONTIME_200MS);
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
    voltage = constrain(voltage, 1.9, 3.3);
    float percentage = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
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

char bleCommand = '0';  // 默认发送酒精数据
// 设置 TSL2591 灵敏度模式：1=中，2=高，3=最高
void setTSL2591Mode(int mode) {
    switch (mode) {
        case 1:
            tsl.setGain(TSL2591_GAIN_MED);
            tsl.setTiming(TSL2591_INTEGRATIONTIME_200MS);
            Serial.println("📶 设置为中等灵敏度（25x / 200ms）");
            break;
        case 2:
            tsl.setGain(TSL2591_GAIN_HIGH);
            tsl.setTiming(TSL2591_INTEGRATIONTIME_300MS);
            Serial.println("📶 设置为高灵敏度（428x / 300ms）");
            break;
        case 3:
            tsl.setGain(TSL2591_GAIN_MAX);
            tsl.setTiming(TSL2591_INTEGRATIONTIME_500MS);
            Serial.println("📶 设置为最高灵敏度（9876x / 500ms）");
            break;
        default:
            Serial.println("⚠️ 无效灵敏度指令");
    }
}

void loop() {
    // 检查 BLE 是否有新指令
    if (pCharacteristic->getValue().length() > 0) {
        String received = pCharacteristic->getValue().c_str();
        received.trim();

        Serial.println("📩 收到 BLE 数据: " + received);

        // 切换功能模式
        if (received == "0") {
            bleCommand = '0';
            Serial.println("✅ 设置为：发送光照数据");
        } 
        else if (received == "1") {
            bleCommand = '1';
            Serial.println("✅ 设置为：发送光照数据");
        } 
        // 设置灵敏度
        else if (received == "2") {
            setTSL2591Mode(1); // 中等灵敏度
        } else if (received == "3") {
            setTSL2591Mode(2); // 高灵敏度
        } else if (received == "4") {
            setTSL2591Mode(3); // 最高灵敏度
        } else {
            Serial.println("⚠️ 未知指令，忽略");
        }
    }

    String data;
    if (bleCommand == '1') {
        // 发送光照数据
        uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
        uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
        float lux = tsl.calculateLux(visible, infrared);

        data = "光照强度: 可见光=" + String(visible) +
               ", 红外光=" + String(infrared) +
               ", Lux=" + String(lux, 2) + "\n";
    }
    else if (bleCommand == '0') {
        int adcValue = analogRead(MQ3_PIN);
        float voltage = adcValue * (3.3 / 4095.0);
        voltage = constrain(voltage, 1.9, 3.3);
        float percentage = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
        percentage = constrain(percentage, 0, 100);
        data = String("MQ-3: ") +"vol: "+String(voltage)+", ADC: "+String(adcValue)+", per: "+String(percentage)+ "\n";
    }
    Serial.print(data);
    pCharacteristic->setValue(data.c_str());
    pCharacteristic->notify();

    delay(1000);
}
