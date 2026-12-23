#include <WiFi.h>
#include "my_wifi.h"
#include <Preferences.h>

Preferences preferences;
// const char* ssid = "VIBTEK-2.4G";
// const char* password = "vibrantech@1305-1";

void wifi_init(){
  preferences.begin("wifi-config", true);
  String storedSSID = preferences.getString("ssid", "");
  String storedPassword = preferences.getString("password", "");
  preferences.end();
  if (storedSSID.length() > 0 && storedPassword.length() > 0) {
    Serial.println("检测到存储 WiFi 信息，尝试连接...");
    connectWiFi(storedSSID.c_str(), storedPassword.c_str());
} else {
    Serial.println("未找到存储的 WiFi，等待 BLE 配网...");
}

}

void connectWiFi(const char* ssid,const char* password) {
  delay(10);
  Serial.println("\n📶 Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  preferences.begin("wifi-config", false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", password);
  preferences.end();
  Serial.println("✅ WiFi 信息已存储！");
  Serial.println("\n✅ WiFi Connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}
