#include <Arduino.h>
#include "my_wifi.h"
#include "my_time.h"
#include "mqtt.h"
#include "radar.h"
#include "ota.h"
#include <HardwareSerial.h>
#include "ble.h"
#include "sensor.h"
#include "mqtt.h"
#include "led.h"
#include "alarm.h"
// ================= WiFi and MQTT Configuration =================
// const char* ssid = "VIBTEK-2.4G";
// const char* password = "vibrantech@1305-1";
// const char* mqttServer = "192.168.71.251";
// const int mqttPort = 1883;

const char *mqttTopic = "esp32/test/cmd";
const char *mqttStatus = "esp32/test/data";
const char *mqttSensor = "esp32/test/data";

char *mqttServer = nullptr;
int mqttPort = 1883;

// NTP Configuration
const char *ntpServer = "ntp.aliyun.com";
const long gmtOffset_sec = 28800;  // Timezone: UTC+8, offset should be 8 * 3600 = 28800
bool enableBLEProvisioning = true;
bool enableMQTT = false;  // 初始化为 false，等待配置
String globalClientId;
String mqttServerStr;
int mqttPortVal;

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial0.begin(115200, SERIAL_8N1);
  
  // Initialize all modules
  led_init();
  beep_init();
  key_init();
  ble_init();
  wifi_init();
  
  // Get unique clientId
  globalClientId = getUniqueClientId();
  
  // 尝试获取 MQTT 配置
  MQTT_getServerInfo(&mqttServerStr, &mqttPortVal);
  
  // 只有在获取到有效的 MQTT 配置时才初始化
  if (mqttServerStr.length() > 0 && mqttPortVal > 0) {
    Serial.println("[MQTT] Found stored configuration, initializing...");
    MQTT_init(mqttServerStr.c_str(), mqttPortVal, globalClientId.c_str(), mqttTopic, mqttCallback);
    enableMQTT = true;
  } else {
    Serial.println("[MQTT] No stored configuration found, waiting for BLE provisioning...");
    enableBLEProvisioning = true;
  }
  
  Sensors_init();
  
  // Initialize alarm functionality
  alarm_init();
  syncTime();
  Serial.println("[SYSTEM] Initialization completed");
}

void loop() {
  ble_loop();
  if (enableMQTT) {
    mqttLoop();
  }
  receiveRadarFrame();
  key_handle();  // Use new key handling function
  alarm_ring();
  delay(10);
}
