// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEAdvertising.h>

// BLEAdvertising *pAdvertising;

// void setup() {
//     Serial.begin(115200);
//     Serial.println("Hello World！");
//     // **初始化 BLE**
//     BLEDevice::init("ESP32_Broadcaster");
//     pAdvertising = BLEDevice::getAdvertising();

//     // **创建 BLE 广播数据**
//     BLEAdvertisementData advertisementData;
//     advertisementData.setName("ESP32_TEST");  // 设置 BLE 设备名称

//     // **设置固定的 HEX 数据**
//     uint8_t rawData[] = { 0xAB, 0xCD, 0xEF, 0xEF, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC };
    
//     // **正确转换 HEX 数据为 Arduino String**
//     String manufacturerData;
//     for (size_t i = 0; i < sizeof(rawData); i++) {
//         manufacturerData += (char)rawData[i];
//     }
//     advertisementData.setManufacturerData(manufacturerData);  // ✅ 这里使用 String 类型

//     // **设置广播数据**
//     pAdvertising->setAdvertisementData(advertisementData);
//     pAdvertising->start();

// }

// void loop() {
//     Serial.println("📡 BLE 固定 HEX 数据广播已启动...");
//     delay(5000);  // 让 BLE 广播持续运行
// }


//--------------------------------------------------------------------------3.20
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEAdvertising.h>

BLEAdvertising *pAdvertising;


// WiFi配置
const char* ssid = "VIBTEK-2.4G";
const char* password = "vibrantech@1305-1";
// const char* password = "";
// **合并 WiFi SSID 和密码**
String wifiData = String(ssid) + "|" + String(password);  // 格式: "MyWiFi|MyPass"

// **🔹 初始化 BLE 并广播数据**
void initBLEBroadcast() {
    Serial.println("✅ 开始 BLE 初始化...");

    BLEDevice::init("ESP32");
    pAdvertising = BLEDevice::getAdvertising();

    BLEAdvertisementData advertisementData;
    // advertisementData.setName("ESP32_WIFI");  // 设备名称

    // **设置 BLE 广播的厂商数据**
    advertisementData.setManufacturerData(wifiData);  // 直接广播字符串

    // **设置广播数据**
    pAdvertising->setAdvertisementData(advertisementData);
    pAdvertising->start();
}

void setup() {
    Serial.begin(115200);
    initBLEBroadcast();  // **调用封装的 BLE 初始化函数**
}

void loop() {
    Serial.println(wifiData.length());
    Serial.println("📡 BLE 固定 HEX 数据广播已启动...");
    delay(5000);  // 让 BLE 广播持续运行
}

// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEAdvertising.h>

// BLEAdvertising *pAdvertising;

// void initBLEBroadcast() {
//     Serial.println("✅ 开始 BLE 初始化...");

//     BLEDevice::init("ESP32_Broadcaster");
//     pAdvertising = BLEDevice::getAdvertising();

//     BLEAdvertisementData advertisementData;
//     advertisementData.setName("ESP32_WIFI");  // 设备名称

//     // **WiFi 配置信息**
//     const char* ssid = "VIBTEK-2.4G";
//     const char* password = "vibrantech@1305-1";

//     // **合并 SSID 和密码，并确保转换为 HEX 格式**
//     uint8_t rawData[] = {
//         0x56, 0x49, 0x42, 0x54, 0x45, 0x4B, 0x2D, 0x32, 0x2E, 0x34, 0x47, // "VIBTEK-2.4G"
//         0x7C, // '|'
//         0x76, 0x69, 0x62, 0x72, 0x61, 
//         // 0x6E, 0x74, 0x65, 0x63, 0x68, 0x40,
//         //  0x31, 0x33, 0x30, 0x35, 0x2D, 0x31
//     };
// //     // **正确转换 HEX 数据为 Arduino String**
//     String manufacturerData;
//     for (size_t i = 0; i < sizeof(rawData); i++) {
//         manufacturerData += (char)rawData[i];
//     }
//     // **打印广播数据**
//     // Serial.print("📡 发送的 WiFi HEX 数据: ");
//     // for (size_t i = 0; i < sizeof(rawData); i++) {
//     //     Serial.printf("%02X ", rawData[i]);
//     // }
//     Serial.println();

//     // **设置 BLE 广播的厂商数据**
//     advertisementData.setManufacturerData(manufacturerData);  
//     // **应用广播数据**
//     pAdvertising->setAdvertisementData(advertisementData);
//     pAdvertising->start();

//     Serial.println("📡 BLE 广播已启动...");
// }

// void setup() {
//     Serial.begin(115200);
//     initBLEBroadcast();
// }

// void loop() {
//     Serial.println("📡 BLE 持续广播 WiFi HEX 数据...");
//     delay(5000);
// }


