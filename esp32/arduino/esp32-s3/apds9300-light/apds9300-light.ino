// // #include <Wire.h>

// // #define APDS_ADDR  0x39
// // #define CDATAL     0x94  // CH0 低字节
// // #define CDATAH     0x95  // CH0 高字节

// // TwoWire I2C_APDS = TwoWire(1);

// // void setup() {
// //   Serial.begin(115200);
// //   I2C_APDS.begin(10, 11);  // SDA, SCL

// //   // 启用电源和ALS（光感）功能
// //   I2C_APDS.beginTransmission(APDS_ADDR);
// //   I2C_APDS.write(0x80);  // ENABLE 寄存器
// //   I2C_APDS.write(0x03);  // PON=1, AEN=1
// //   I2C_APDS.endTransmission();

// //   delay(10); // 等待开机
// // }

// // void loop() {
// //   // 读取 CH0 数据（光照）
// //   I2C_APDS.beginTransmission(APDS_ADDR);
// //   I2C_APDS.write(CDATAL);
// //   I2C_APDS.endTransmission(false);
// //   I2C_APDS.requestFrom(APDS_ADDR, 2);

// //   if (I2C_APDS.available() == 2) {
// //     uint16_t ch0 = I2C_APDS.read();
// //     ch0 |= (I2C_APDS.read() << 8);
// //     Serial.printf("🌞 光照强度 (CH0): %u\n", ch0);
// //   } else {
// //     Serial.println("❌ 光照读取失败");
// //   }

// //   delay(1000);
// // }


// #include <Wire.h>
// #include <Adafruit_TSL2591.h>

// // ------- APDS9930 定义 -------
// #define APDS_ADDR  0x39
// #define CDATAL     0x94  // CH0 低字节
// #define CDATAH     0x95  // CH0 高字节

// TwoWire I2C_APDS = TwoWire(1);  // 使用 Wire1

// // ------- TSL2591 实例 -------
// Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);

// // ------- 初始化 -------
// void setup() {
//   Serial.begin(115200);

//   // ✅ 初始化 APDS9930（使用 GPIO10/11）
//   I2C_APDS.begin(10, 11);
//   I2C_APDS.beginTransmission(APDS_ADDR);
//   I2C_APDS.write(0x80);  // ENABLE 寄存器
//   I2C_APDS.write(0x03);  // PON=1, AEN=1
//   I2C_APDS.endTransmission();
//   delay(10);
//   Serial.println("✅ APDS9930 初始化完成");

//   // ✅ 初始化 TSL2591（默认 Wire 引脚）
//   Wire.begin();  // 默认 SDA/SCL
//   if (!tsl.begin()) {
//     Serial.println("❌ 未检测到 TSL2591，请检查接线！");
//   } else {
//     Serial.println("✅ TSL2591 初始化完成");
//     tsl.setGain(TSL2591_GAIN_MED);
//     tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
//   }
// }

// // ------- 主循环 -------
// void loop() {
//   // ------- APDS9930 读取 ------
//   I2C_APDS.beginTransmission(APDS_ADDR);
//   I2C_APDS.write(CDATAL);
//   I2C_APDS.endTransmission(false);
//   I2C_APDS.requestFrom(APDS_ADDR, 2);

//   if (I2C_APDS.available() == 2) {
//     uint16_t ch0 = I2C_APDS.read();
//     ch0 |= (I2C_APDS.read() << 8);
//     Serial.printf("📟 APDS9930 光照 (CH0): %u\n", ch0);
//   } else {
//     Serial.println("❌ APDS 光照读取失败");
//   }

//   // ------- TSL2591 读取 -------
//   uint16_t vis = tsl.getLuminosity(TSL2591_VISIBLE);
//   uint16_t ir  = tsl.getLuminosity(TSL2591_INFRARED);
//   float lux = tsl.calculateLux(vis, ir);

//   Serial.printf("💡 TSL2591: 可见光=%u, 红外光=%u, Lux=%.2f\n", vis, ir, lux);

//   delay(1000);
// }
#include <Wire.h>
#include <Adafruit_TSL2591.h>

// -------------------- 常量定义 --------------------
#define APDS_ADDR  0x39
#define CDATAL     0x94  // CH0 低字节
#define CDATAH     0x95  // CH0 高字节
#define APDS_SDA   10
#define APDS_SCL   11

// -------------------- 对象实例 --------------------
TwoWire I2C_APDS = TwoWire(1);           // 用于 APDS9930
Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);  // 默认使用 Wire

// -------------------- 初始化函数 --------------------
void init_APDS9930() {
  I2C_APDS.begin(APDS_SDA, APDS_SCL);
  delay(10);

  I2C_APDS.beginTransmission(APDS_ADDR);
  I2C_APDS.write(0x80);  // ENABLE 寄存器
  I2C_APDS.write(0x03);  // PON=1, AEN=1
  I2C_APDS.endTransmission();

  Serial.println("✅ APDS9930 初始化完成");
}

void init_TSL2591() {
  Wire.begin();  // 默认引脚
  if (!tsl.begin()) {
    Serial.println("❌ 未检测到 TSL2591，请检查接线！");
  } else {
    Serial.println("✅ TSL2591 初始化完成");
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
}

String  read_TSL2591_Lux() {
  uint16_t visible = tsl.getLuminosity(TSL2591_VISIBLE);
  uint16_t infrared = tsl.getLuminosity(TSL2591_INFRARED);
  float lux = tsl.calculateLux(visible, infrared);

  String info = "TSL2591\n";
  info += "可见光: " + String(visible) + "\n";
  info += "红外光: " + String(infrared) + "\n";
  info += "Lux值: " + String(lux, 2) + " lx\n";
  return info;
  
}

// -------------------- 示例 loop 调用 --------------------
void setup() {
  Serial.begin(115200);
  init_APDS9930();
  init_TSL2591();
}

void loop() {
  uint16_t apds_light = read_APDS9930();
  String tsl_lux = read_TSL2591_Lux();

  Serial.printf("APDS9930: %u\n", apds_light);
  Serial.printf("%s\n", tsl_lux.c_str());

  delay(1000);
}