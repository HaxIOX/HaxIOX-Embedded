// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEAdvertising.h>

// BLEAdvertising *pAdvertising;

// const char* ssid = "VIBTEK-2.4G";
// const char* password = "vibrantech@1305-1";

// void broadcastData(uint16_t companyID, const char* payload) {
//     std::string mData;
//     mData += (char)(companyID & 0xFF);        // 低字节
//     mData += (char)((companyID >> 8) & 0xFF); // 高字节
//     mData += payload;

//     BLEAdvertisementData advertisementData;
//     advertisementData.setManufacturerData(mData.c_str());
//     pAdvertising->setAdvertisementData(advertisementData);
//     pAdvertising->start();
// }

// void setup() {
//     Serial.begin(115200);
//     BLEDevice::init("ESP32_Sender");
//     pAdvertising = BLEDevice::getAdvertising();
//     pAdvertising->setScanResponse(false);
//     pAdvertising->setMinPreferred(0x06);
//     pAdvertising->setMinPreferred(0x12);

//     // 广播 SSID
//     broadcastData(0x1234, ssid);
//     delay(5000);
//     // 广播密码
//     broadcastData(0x2345, password);
// }

// void loop() {
//     delay(5000); // 每5秒重复广播
// }



#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEAdvertising.h>

BLEAdvertising* pAdvertising;
int toggle = 0;

const char* ssid = "VIBTEK-2.4G";
const char* password = "vibrantech@1305-1";

void broadcastData(uint16_t companyID, const char* payload) {
    std::string mData;
    mData += (char)(companyID & 0xFF);         // 低位
    mData += (char)((companyID >> 8) & 0xFF);  // 高位
    mData += payload;

    BLEAdvertisementData adData;
    adData.setManufacturerData(mData.c_str());
    pAdvertising->setAdvertisementData(adData);
    pAdvertising->start();
}

void setup() {
    Serial.begin(115200);
    BLEDevice::init("ESP32_BLE_Sender");
    pAdvertising = BLEDevice::getAdvertising();
}

void loop() {
    if (toggle == 0) {
        Serial.println("📡 广播 SSID");
        broadcastData(0x1234, ssid);
    } else {
        Serial.println("📡 广播密码");
        broadcastData(0x2345, password);
    }

    toggle = 1 - toggle;  // 切换
    delay(2000);          // 每 2 秒轮流广播一次
}






