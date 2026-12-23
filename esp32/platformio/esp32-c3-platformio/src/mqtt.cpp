#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "mqtt.h"
#include "radar.h"
#include "ota.h"
#include <esp_system.h>
#include <Preferences.h>

WiFiClient espClient;
PubSubClient client(espClient);

const char* subscribeTopic = nullptr;
const char* client_id = nullptr;


void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) message += (char)payload[i];
  Serial.printf("📩 MQTT 收到指令: %s\n", message.c_str());

  StaticJsonDocument<512> doc;
  DeserializationError err = deserializeJson(doc, message);
  if (err) {
    Serial.println("JSON 解析失败");
    return;
  }


  String command = doc["command"];
  String action = doc["action"];
  String url = doc["url"];
  bool enable = (action == "enable");

  if (command == "sleep") sendCommand(CTRL_SLEEP, enable);
  else if (command == "heart") sendCommand(CTRL_HEART, enable);
  else if (command == "breath") sendCommand(CTRL_BREATH, enable);
  else if (command == "presence") sendCommand(CTRL_PRESENCE, enable);
  else if (command == "ota") performOTA(doc["url"]);
  else if (command == "ble") {
    enableBLEProvisioning = enable;
    if (enableBLEProvisioning) {
      Serial.println("启用 BLE 配网");
    } else {
      Serial.println("关闭 BLE 配网");
      if (pBLEScan && pBLEScan->isScanning()) {
        pBLEScan->stop();
        Serial.println("BLE 扫描已停止");
      }
    }
  }
  else Serial.println("未知指令");
}


void MQTT_init(const char* server, uint16_t port, const char* clientId, const char* subTopic, void (*callback)(char*, byte*, unsigned int)) {
  subscribeTopic = subTopic;
  client_id = clientId;
  client.setServer(server, port);
  client.setCallback(callback);
  setupMQTT();
}

void setupMQTT() {
  // String clientId = getUniqueClientId();
  Serial.printf("尝试连接 MQTT，ClientID: %s\n", client_id);

  if (!client.connected()) {
    if (client.connect(client_id)) {
      Serial.println("✅ MQTT 连接成功");
      if (subscribeTopic) {
        client.subscribe(subscribeTopic);
        Serial.printf("订阅主题: %s\n", subscribeTopic);
      }
    } else {
      Serial.print("❌ MQTT 连接失败，状态码: ");
      Serial.println(client.state());
      // delay(2000);
    }
  }
}




String getUniqueClientId() {
  uint64_t chipId = ESP.getEfuseMac();  // 获取 64 位芯片 MAC 地址
  char idStr[32];
  snprintf(idStr, sizeof(idStr), "ESP32Client-%08X", (uint32_t)(chipId & 0xFFFFFFFF));
  return String(idStr);
}

void mqttLoop() {
  if (!client.connected()) setupMQTT();
  client.loop();
}

void mqttPublish(const char* topic, const char* payload) {
  if (client.connected()) {
    client.publish(topic, payload);
  } else {
    Serial.println("MQTT 未连接，发布失败");
  }
}
