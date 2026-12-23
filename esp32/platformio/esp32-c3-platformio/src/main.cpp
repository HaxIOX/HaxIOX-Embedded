#include <Arduino.h>
#include "my_wifi.h"
#include "my_time.h"
#include "mqtt.h"
#include "radar.h"
#include "ota.h"
#include <HardwareSerial.h>
#include "ble.h"
#include "sensor.h"

// ================= WiFi 和 MQTT 配置 =================
// const char* ssid = "VIBTEK-2.4G";
// const char* password = "vibrantech@1305-1";
const char* mqttServer = "192.168.71.251";
const int mqttPort = 1883;
const char* mqttTopic = "esp32/test/cmd";
const char* mqttStatus = "esp32/test/data";
const char* mqttSensor = "esp32/test/data";
// NTP 配置
const char* ntpServer = "ntp.aliyun.com";  
const long gmtOffset_sec = 28800;        // 时区：东八区 ,偏移量应为 8 * 3600 = 
bool enableBLEProvisioning = true;
String globalClientId;


void setup() {
  Serial.begin(115200);
  Serial0.begin(115200, SERIAL_8N1);
  wifi_init();
  ble_init();
  syncTime();
  globalClientId = getUniqueClientId();  // 获取唯一的 clientId
  MQTT_init(mqttServer, mqttPort, globalClientId.c_str(), mqttTopic, mqttCallback);
  ble_init();
  Sensors_init();

}

void loop() {
  ble_loop();
  mqttLoop();
  receiveRadarFrame();
  // publishSensorData();
  // printCurrentTime();
  // delay(1000);
}
