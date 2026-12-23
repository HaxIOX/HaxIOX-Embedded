#include <Arduino.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <Preferences.h>

#define LEDPIN 3
#define SSID_COMPANY_ID 0x1234
#define PASS_COMPANY_ID 0x2345

Preferences preferences;
bool wifiConnected = false;

std::string receivedSSID = "";
std::string receivedPassword = "";
int scanTime = 5000;  // 扫描时间（毫秒）
NimBLEScan* pBLEScan;

// ---------- WiFi 连接函数 ----------
void connectToWiFi(const char* ssid, const char* password) {
    Serial.printf("\n📡 连接 WiFi...\n🔹 SSID: %s\n🔹 密码: %s\n", ssid, password);
    WiFi.begin(ssid, password);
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

        wifiConnected = true;
    } else {
        Serial.println("\n❌ WiFi 连接失败！");
    }
}
// ---------- BLE 扫描回调类 ----------
class ScanCallbacks : public NimBLEScanCallbacks {
    void onResult(const NimBLEAdvertisedDevice* advertisedDevice) override {
        if (!advertisedDevice->haveManufacturerData()) return;

        std::string mdata = advertisedDevice->getManufacturerData();
        if (mdata.length() < 3) return;

        uint16_t companyID = (uint8_t)mdata[0] | ((uint8_t)mdata[1] << 8);
        std::string payload = mdata.substr(2);

        if (companyID == SSID_COMPANY_ID) {
            receivedSSID = payload;
            Serial.printf("\n🔹 接收到 SSID: %s\n", receivedSSID.c_str());
        } else if (companyID == PASS_COMPANY_ID) {
            receivedPassword = payload;
            Serial.printf("\n🔹 接收到密码: %s\n", receivedPassword.c_str());
        }
        if (!receivedSSID.empty() && !receivedPassword.empty()) {
            connectToWiFi(receivedSSID.c_str(), receivedPassword.c_str());
            receivedSSID.clear();
            receivedPassword.clear();
        }
    }
} scanCallbacks;

void LED_Blink(){
        digitalWrite(LEDPIN, LOW);
        delay(200);
        digitalWrite(LEDPIN, HIGH);
        delay(200);

}
// ---------- 初始化 ----------
void setup() {
    Serial.begin(115200);
    pinMode(LEDPIN, OUTPUT);

    NimBLEDevice::init("ESP32C3-Receiver");
    pBLEScan = NimBLEDevice::getScan();
    pBLEScan->setScanCallbacks(&scanCallbacks);
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(100);

    preferences.begin("wifi-config", true);
    String storedSSID = preferences.getString("ssid", "");
    String storedPassword = preferences.getString("password", "");
    preferences.end();

    if (storedSSID.length() > 0 && storedPassword.length() > 0) {
        Serial.println("🔁 检测到存储 WiFi 信息，尝试连接...");
        connectToWiFi(storedSSID.c_str(), storedPassword.c_str());
    } else {
        Serial.println("🕵️ 未找到存储的 WiFi，等待 BLE 配网...");
    }
}

// ---------- 主循环 ----------
void loop() {
    if (!wifiConnected) {
        Serial.println("\n🔄 扫描 BLE 广播...");
        pBLEScan->start(scanTime / 1000, false);
        LED_Blink();
    } else {
        Serial.println("✅ 已连接 WiFi，停止扫描");
        digitalWrite(LEDPIN, LOW);
        delay(2000);
    }
}
