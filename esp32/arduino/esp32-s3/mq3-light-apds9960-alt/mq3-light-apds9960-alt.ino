// #include <Arduino.h>
// #include <Wire.h>
// #include <Adafruit_Sensor.h>
// #include <Adafruit_TSL2591.h>
// #include <Adafruit_APDS9960.h>
// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEServer.h>
// #include <BLE2902.h>

// #define I2C_SDA        10
// #define I2C_SCL        11

// #define MQ3_PIN        19
// #define TEMT6000_PIN   4

// // -------------------- 常量定义 --------------------
// #define APDS_ADDR  0x39
// #define CDATAL     0x94  // CH0 低字节
// #define CDATAH     0x95  // CH0 高字节
// #define APDS_SDA   10
// #define APDS_SCL   11

// // -------------------- 对象实例 --------------------
// TwoWire I2C_APDS = TwoWire(1);           // 用于 APDS9930
// Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);  // 默认使用 Wire
// // TwoWire Wire1(1);

// BLECharacteristic* pCharacteristic;
// char bleCommand = '0';  // 默认模式

// #define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
// #define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

// // ---------- 初始化 ----------
// void MQ3_init() {
//   analogReadResolution(12);
//   analogSetAttenuation(ADC_11db);
//   Serial.println("MQ-3 初始化完成");
// }

// void TEMT6000_init() {
//   analogReadResolution(12);
//   Serial.println("TEMT6000 初始化完成");
// }

// void APDS9960_init() {
//   I2C_APDS.begin(APDS_SDA, APDS_SCL);
//   delay(10);

//   I2C_APDS.beginTransmission(APDS_ADDR);
//   I2C_APDS.write(0x80);  // ENABLE 寄存器
//   I2C_APDS.write(0x03);  // PON=1, AEN=1
//   I2C_APDS.endTransmission();

//   Serial.println("APDS9930 初始化完成");
// }

// void TSL2591_init() {
//   Wire.begin();  // 默认引脚
//   if (!tsl.begin()) {
//     Serial.println("❌ 未检测到 TSL2591，请检查接线！");
//   } else {
//     Serial.println("✅TSL2591 初始化完成");
//     tsl.setGain(TSL2591_GAIN_MED);
//     tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
//   }
// }

// // -------------------- 读取函数 --------------------
// uint16_t read_APDS9930() {
//   I2C_APDS.beginTransmission(APDS_ADDR);
//   I2C_APDS.write(CDATAL);
//   I2C_APDS.endTransmission(false);
//   I2C_APDS.requestFrom(APDS_ADDR, 2);

//   if (I2C_APDS.available() == 2) {
//     uint16_t ch0 = I2C_APDS.read();
//     ch0 |= (I2C_APDS.read() << 8);
//     return ch0;
//   } else {
//     Serial.println("❌ APDS 光照读取失败");
//     return 0;
//   }
// }

// String  read_TSL2591_Lux() {
//   uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
//   uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
//   float lux = tsl.calculateLux(visible, infrared);

//   String info = "TSL2591\n";
//   info += "可见光强度: " + String(visible) + "\n";
//   info += "红外光强度: " + String(infrared) + "\n";
//   info += "Lux 值: " + String(lux, 2) + " lx\n";
//   return info;
  
// }

// // ---------- 读取 ----------
// float read_MQ3_percentage() {
//   int adc = analogRead(MQ3_PIN);
//   float voltage = adc * (3.3 / 4095.0);
//   voltage = constrain(voltage, 1.9, 3.3);
//   float percent = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
//   return constrain(percent, 0, 100);
// }

// float read_TEMT6000_voltage() {
//   int adc = analogRead(TEMT6000_PIN);
//   return adc * (3.3 / 4095.0);
// }


// // ---------- setup ----------
// void setup() {
//   Serial.begin(115200);
//   Wire1.begin(I2C_SDA, I2C_SCL);

//   MQ3_init();
//   TEMT6000_init();
//   TSL2591_init();
//   APDS9960_init();

//   BLEDevice::init("ESP32-S3-BLE");
//   BLEServer *pServer = BLEDevice::createServer();
//   BLEService *pService = pServer->createService(SERVICE_UUID);
//   pCharacteristic = pService->createCharacteristic(
//     CHARACTERISTIC_UUID,
//     BLECharacteristic::PROPERTY_READ |
//     BLECharacteristic::PROPERTY_WRITE |
//     BLECharacteristic::PROPERTY_NOTIFY);
//   pCharacteristic->addDescriptor(new BLE2902());
//   pService->start();
//   BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
//   pAdvertising->addServiceUUID(SERVICE_UUID);
//   pAdvertising->start();

//   Serial.println("✅ BLE 初始化完成，等待连接...");
// }

// // ---------- loop ----------
// void loop() {
//   if (pCharacteristic->getValue().length() > 0) {
//     String received = pCharacteristic->getValue().c_str();
//     received.trim();
//     if (received == "0") bleCommand = '0';
//     else if (received == "1") bleCommand = '1';
//     else if (received == "2") bleCommand = '2';
//     else if (received == "3") bleCommand = '3';
//     Serial.println("📩 切换到模式: " + String(bleCommand));
//   }

//   String data;
//   if (bleCommand == '0') {
//   String lux = read_TSL2591_Lux();
//   data = "💡 " + read_TSL2591_Lux();  // 不要再转换了
//   } else if (bleCommand == '1') {
//     float alcohol = read_MQ3_percentage();
//     data = "🍺 MQ-3 酒精浓度: " + String(alcohol, 2) + "%\n";
//   } else if (bleCommand == '2') {
//     uint16_t ch0 = read_APDS9930();
//   data = "📟 APDS9930: CH0 = " + String(ch0) + "\n";
//   } else if (bleCommand == '3') {
//     float voltage = read_TEMT6000_voltage();
//     data = "🔆 TEMT6000: " + String(voltage, 2) + " V\n";
//   }
//   Serial.print(data);
//   pCharacteristic->setValue(data.c_str());
//   pCharacteristic->notify();
//   delay(1000);
// }



#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_TSL2591.h>
#include <Adafruit_APDS9960.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define I2C_SDA        10
#define I2C_SCL        11

#define MQ3_PIN        19
#define TEMT6000_PIN   4

// -------------------- 常量定义 --------------------
#define APDS_ADDR  0x39
#define CDATAL     0x94  // CH0 低字节
#define CDATAH     0x95  // CH0 高字节
#define APDS_SDA   10
#define APDS_SCL   11

// -------------------- 对象实例 --------------------
TwoWire I2C_APDS = TwoWire(1);           // 用于 APDS9930
Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);  // 默认使用 Wire
// TwoWire Wire1(1);

char bleCommand = '2';  // 默认模式
// **定义 BLE UUID**
#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;


// BLECharacteristic* pCharacteristic;
// #define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
// #define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

// ---------- 初始化 ----------
void MQ3_init() {
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  Serial.println("MQ-3 初始化完成");
}

void TEMT6000_init() {
  analogReadResolution(12);
  Serial.println("TEMT6000 初始化完成");
}

void APDS9960_init() {
  I2C_APDS.begin(APDS_SDA, APDS_SCL);
  delay(10);

  I2C_APDS.beginTransmission(APDS_ADDR);
  I2C_APDS.write(0x80);  // ENABLE 寄存器
  I2C_APDS.write(0x03);  // PON=1, AEN=1
  I2C_APDS.endTransmission();

  Serial.println("APDS9930 初始化完成");
  //   I2C_APDS.begin(APDS_SDA, APDS_SCL);
  // delay(10);

  // // 1. 先开启 Power 和 ALS 功能（ENABLE 寄存器）
  // I2C_APDS.beginTransmission(APDS_ADDR);
  // I2C_APDS.write(0x80);  // ENABLE
  // I2C_APDS.write(0x03);  // PON=1, AEN=1
  // I2C_APDS.endTransmission();
  // delay(10);

  // // 2. 设置采样时间（ATIME）为较长值，比如 100ms
  // I2C_APDS.beginTransmission(APDS_ADDR);
  // I2C_APDS.write(0x81);  // ATIME
  // I2C_APDS.write(0xF6);  // 对应 27ms，可以调成 0xD6 = 100ms
  // I2C_APDS.endTransmission();
  // delay(10);

  Serial.println("✅ APDS9930 初始化完成");
}

void TSL2591_init() {
  Wire.begin();  // 默认引脚
  if (!tsl.begin()) {
    Serial.println("❌ 未检测到 TSL2591，请检查接线！");
  } else {
    Serial.println("✅TSL2591 初始化完成");
    tsl.setGain(TSL2591_GAIN_MED);
    tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
  }
}

// -------------------- 读取函数 --------------------
uint16_t read_APDS9930() {
  I2C_APDS.beginTransmission(APDS_ADDR);
  I2C_APDS.write(CDATAL);
  I2C_APDS.endTransmission(false);
  I2C_APDS.requestFrom(APDS_ADDR, 2);

  if (I2C_APDS.available() == 2) {
    uint16_t ch0 = I2C_APDS.read();
    ch0 |= (I2C_APDS.read() << 8);
    return ch0;
  } else {
    Serial.println("❌ APDS 光照读取失败");
    return 0;
  }
  //   delay(100);  // 等待光照数据采集完成（ATIME设置时间）
  // I2C_APDS.beginTransmission(APDS_ADDR);
  // I2C_APDS.write(CDATAL);
  // I2C_APDS.endTransmission(false);
  // I2C_APDS.requestFrom(APDS_ADDR, 2);

  // if (I2C_APDS.available() == 2) {
  //   uint16_t ch0 = I2C_APDS.read();
  //   ch0 |= (I2C_APDS.read() << 8);
  //   Serial.printf("✅ APDS9930 光照读取成功: %u\n", ch0);
  //   return ch0;
  // } else {
  //   Serial.println("❌ APDS 光照读取失败（无数据）");
  //   return 0;
  // }
}

String  read_TSL2591_Lux() {
  uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
  uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
  float lux = tsl.calculateLux(visible, infrared);

  String info = "TSL2591\n";
  info += "可见光强度: " + String(visible) + "\n";
  info += "红外光强度: " + String(infrared) + "\n";
  info += "Lux 值: " + String(lux, 2) + " lx\n";
  return info;
  
}

// ---------- 读取 ----------
String read_MQ3_percentage() {
  int adc = analogRead(MQ3_PIN);
  float voltage = adc * (3.3 / 4095.0);
  voltage = constrain(voltage, 1.9, 3.3);
  float percent = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
  percent = constrain(percent, 0, 100);
  String data = "酒精浓度: ADC=" + String(adc) + ", Voltage=" + String(voltage, 2) + "V, percent=" + String(percent, 2) + "%\n";
  return data;
}

float read_TEMT6000_voltage() {
  int adc = analogRead(TEMT6000_PIN);
  float percent = adc *3.3/ 4095.0;
  return constrain(percent, 0, 100);
}

// 处理 BLE 服务器的回调函数
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    Serial.println("✅ BLE 设备已连接");
  }
};
// ---------- setup ----------
void setup() {
  Serial.begin(115200);
  // Wire1.begin(I2C_SDA, I2C_SCL);

  MQ3_init();
  TEMT6000_init();
  TSL2591_init();
  APDS9960_init();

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

//   // BLEDevice::init("ESP32-S3-BLE");
//   // BLEServer *pServer = BLEDevice::createServer();
//   // BLEService *pService = pServer->createService(SERVICE_UUID);
//   // pCharacteristic = pService->createCharacteristic(
//   //   CHARACTERISTIC_UUID,
//   //   BLECharacteristic::PROPERTY_READ |
//   //   BLECharacteristic::PROPERTY_WRITE |
//   //   BLECharacteristic::PROPERTY_NOTIFY);
//   // pCharacteristic->addDescriptor(new BLE2902());
//   // pService->start();
//   // BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
//   // pAdvertising->addServiceUUID(SERVICE_UUID);
//   // pAdvertising->start();

// BLEDevice::init("ESP32-S3-BLE");
// BLEServer *pServer = BLEDevice::createServer();
// pServer->setCallbacks(new MyServerCallbacks());  // 添加 BLE 断线自动恢复

// BLEService *pService = pServer->createService(SERVICE_UUID);
// pCharacteristic = pService->createCharacteristic(
//   CHARACTERISTIC_UUID,
//   BLECharacteristic::PROPERTY_READ |
//   BLECharacteristic::PROPERTY_WRITE |
//   BLECharacteristic::PROPERTY_NOTIFY
// );
// pCharacteristic->addDescriptor(new BLE2902());
// pService->start();

// BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
// pAdvertising->addServiceUUID(SERVICE_UUID);
// pAdvertising->start();


//   // BLEDevice::init("ESP32-S3-BLE");
//   // BLEServer *pServer = BLEDevice::createServer();
//   // BLEService *pService = pServer->createService(SERVICE_UUID);
//   // pCharacteristic = pService->createCharacteristic(
//   //   CHARACTERISTIC_UUID,
//   //   BLECharacteristic::PROPERTY_READ |
//   //   BLECharacteristic::PROPERTY_WRITE |
//   //   BLECharacteristic::PROPERTY_NOTIFY);
//   // pCharacteristic->addDescriptor(new BLE2902());
//   // pService->start();
//   // BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
//   // pAdvertising->addServiceUUID(SERVICE_UUID);
//   // pAdvertising->start();

  Serial.println("✅ BLE 初始化完成，等待连接...");
}

// ---------- loop ----------
void loop() {
  if (pCharacteristic->getValue().length() > 0) {
    String received = pCharacteristic->getValue().c_str();
    received.trim();
    if (received == "0") bleCommand = '0';
    else if (received == "1") bleCommand = '1';
    else if (received == "2") bleCommand = '2';
    else if (received == "3") bleCommand = '3';
    Serial.println("📩 切换到模式: " + String(bleCommand));
  }

  String data;
  if (bleCommand == '0') {
  String lux = read_TSL2591_Lux();
  data = "" + read_TSL2591_Lux(); 
  } else if (bleCommand == '1') {
    data = read_MQ3_percentage();
    
  } else if (bleCommand == '2') {
    uint16_t ch0 = read_APDS9930();
  data = "APDS9930: 光照 = " + String(ch0) + "\n";
  } else if (bleCommand == '3') {
  float percent = read_TEMT6000_voltage();
  data = "TEMT6000: 光照百分比 = " + String(percent, 1) + "%\n";
  }
  Serial.print(data);
  pCharacteristic->setValue(data.c_str());
  pCharacteristic->notify();
  delay(1000);
}