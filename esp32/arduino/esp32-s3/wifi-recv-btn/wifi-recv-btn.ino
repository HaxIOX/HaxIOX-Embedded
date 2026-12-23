#include <BLEDevice.h>
#include <BLEScan.h>
#include <WiFi.h>
#include <Preferences.h>

#define BUTTON_PIN 6  // 连接按键的 GPIO 引脚

#define SCAN_TIME 5  
#define SSID_COMPANY_ID 0x1234  
#define PASS_COMPANY_ID 0x2345  

const int ledPin = 13;    // the number of the LED pin

BLEScan *pBLEScan;
Preferences preferences;

String receivedSSID = "";
String receivedPassword = "";
bool wifiConnected = false; // 记录 WiFi 连接状态


// 清除 WiFi 配置
void clearWiFiConfig() {
    Serial.println("❌ 按键触发！正在删除 WiFi 配置信息...");
    preferences.begin("wifi-config", false);
    preferences.clear(); // **删除整个 WiFi 存储**
    preferences.putString("ssid", ""); // 确保 WiFi 信息被覆盖
    preferences.putString("password", "");
    preferences.end();

    WiFi.disconnect(true, true); // **彻底断开 WiFi 并清除缓存**
    Serial.println("✅ WiFi 配置已删除，ESP32 将重新启动！");
    delay(2000);
    ESP.restart();  // **重启 ESP32**
}

void connectToWiFi(String ssid, String password) {
    Serial.printf("\n📡 连接 WiFi...\n🔹 SSID: %s\n🔹 密码: %s\n", ssid.c_str(), password.c_str());
    WiFi.begin(ssid.c_str(), password.c_str());
    int timeout = 10;
    while (WiFi.status() != WL_CONNECTED && timeout-- > 0) {
        delay(1000);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✅ WiFi 连接成功！");
        Serial.print("🔹 IP 地址: ");
        Serial.println(WiFi.localIP());
        
        preferences.begin("wifi-config", false);
        preferences.putString("ssid", ssid);
        preferences.putString("password", password);
        preferences.end();
        Serial.println("✅ WiFi 信息已存储！");

        wifiConnected = true; // 标记 WiFi 连接成功
    } else {
        Serial.println("\n❌ WiFi 连接失败！");
    }
}

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) {
        if (wifiConnected) return; // WiFi 连接成功后，停止解析 BLE 数据

        if (advertisedDevice.haveManufacturerData()) {
            String manufacturerData = advertisedDevice.getManufacturerData();

            if (manufacturerData.length() < 2) return;

            uint16_t companyID = (manufacturerData[1] << 8) | manufacturerData[0]; //合成16位
            String receivedData = manufacturerData.substring(2);//从索引2开始

            if (companyID == SSID_COMPANY_ID) {
                receivedSSID = receivedData;
                Serial.printf("\n 发现 SSID 广播: %s\n", receivedSSID.c_str());
            } 
            else if (companyID == PASS_COMPANY_ID) {
                receivedPassword = receivedData;
                Serial.printf("\n 发现密码广播: %s\n", receivedPassword.c_str());
            }

            if (receivedSSID.length() > 0 && receivedPassword.length() > 0) {
                connectToWiFi(receivedSSID, receivedPassword);
                receivedSSID = "";
                receivedPassword = "";
            }
        }
    }
};

void setup() {
    Serial.begin(115200);
    Serial.println(" 开始扫描 BLE 广播数据...");

    // pinMode(BUTTON_PIN, INPUT_PULLUP); // 设置按键为上拉模式
    pinMode(ledPin, OUTPUT);
    preferences.begin("wifi-config", true);
    String storedSSID = preferences.getString("ssid", "");
    String storedPassword = preferences.getString("password", "");
    preferences.end();

    if (storedSSID.length() > 0 && storedPassword.length() > 0) {
        Serial.println(" 发现存储的 WiFi 配置，尝试连接...");
        connectToWiFi(storedSSID, storedPassword);
    } else {
        Serial.println(" 未找到 WiFi 配置，等待 BLE 配置...");
    }

    if (!wifiConnected) {
        BLEDevice::init("ESP32_BLE_Receiver");
        pBLEScan = BLEDevice::getScan();
        pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
        pBLEScan->setActiveScan(true);
    }
}

void loop() {
    if (!wifiConnected) {
        Serial.println("\n 重新扫描 BLE 广播数据...");
        pBLEScan->start(SCAN_TIME, false);
        digitalWrite(ledPin, HIGH);
        delay(2000);
        digitalWrite(ledPin, LOW);
        delay(1000);
        digitalWrite(ledPin, HIGH);
        delay(2000);
    } else {
        Serial.println("\n WiFi 已连接，停止 BLE 扫描");
        digitalWrite(ledPin, HIGH);
        delay(10000); // 避免过快打印
    }
    //     // 检测是否按下按键（低电平触发）
    // if (digitalRead(BUTTON_PIN) == LOW) { 
    //     Serial.println("🛑 检测到按键按下，清除 WiFi 配置...");
    //     clearWiFiConfig();
    // }
}