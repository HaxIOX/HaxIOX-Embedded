#include <Wire.h>
#include <iarduino_APDS9930.h>

iarduino_APDS9930 apds;  // 创建 APDS-9930 传感器对象

void setup() {
    Serial.begin(115200);
    Wire.begin(10,11);  // 设置 I2C SDA = GPIO 21, SCL = GPIO 22

    // **初始化 APDS-9930**
    if (!apds.begin()) {
        Serial.println("❌ APDS-9930 初始化失败！");
        while (1);
    }
    Serial.println("✅ APDS-9930 初始化成功！");
}

void loop() {
    // **读取环境光照**
    float light = apds.getLight();
    Serial.print("💡 光照强度 (Lux): ");
    Serial.println(light);

    // **读取接近值**
    uint8_t proximity = apds.getProximity();
    Serial.print("📡 物体接近值: ");
    Serial.println(proximity);

    delay(500);
}
