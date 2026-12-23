#include <BLEDevice.h>
#include <BLEScan.h>
#include <WiFi.h>

#define SCAN_TIME 5  // BLE 扫描时间 (秒)
BLEScan *pBLEScan;
const char *TARGET_DEVICE_NAME = "ESP32_WIFI";  // 监听的 BLE 设备名称

// **🔹 解析 WiFi SSID 和密码**
void connectToWiFi(String data) {
    int separatorIndex = data.indexOf('|');  // 找到 `|` 分隔符
    if (separatorIndex == -1) {
        Serial.println("❌ WiFi 数据格式错误，无法解析！");
        return;
    }

    String ssid = data.substring(0, separatorIndex);
    String password = data.substring(separatorIndex + 1);

    Serial.println("📡 解析 WiFi 信息...");
    Serial.print("🔹 SSID: ");
    Serial.println(ssid);
    Serial.print("🔹 Password: ");
    Serial.println(password);

    Serial.println("📶 正在连接到 WiFi...");
    WiFi.begin(ssid.c_str(), password.c_str());

    int retries = 20;  // 最多尝试 20 次
    while (WiFi.status() != WL_CONNECTED && retries-- > 0) {
        delay(1000);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✅ WiFi 连接成功！");
        Serial.print("📡 IP 地址: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\n❌ WiFi 连接失败！");
    }
}

// **🔹 BLE 扫描回调**
class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
    // void onResult(BLEAdvertisedDevice advertisedDevice) {
    // Serial.print("\n📡 发现设备: ");
    // if (advertisedDevice.haveName()) {
    //     Serial.println(advertisedDevice.getName().c_str());
    // } else {
    //     Serial.println("（无设备名称）");
    // }

    //     // **确保有厂商数据 (0xFF)**
    //     if (advertisedDevice.haveManufacturerData()) {
    //         String manufacturerData = advertisedDevice.getManufacturerData().c_str();  // ✅ 直接转换为 String

    //         Serial.println("\n📡 收到目标设备的 BLE 广播数据 (0xFF 类型)");
    //         Serial.print("🔹 设备名称: ");
    //         Serial.println(advertisedDevice.getName().c_str());
    //         Serial.print("🔹 原始数据: ");
    //         Serial.println(manufacturerData);

    //         // **解析 WiFi 并连接**
    //         connectToWiFi(manufacturerData);
    //     }
    // }
    void onResult(BLEAdvertisedDevice advertisedDevice) {
    Serial.println("\n📡 发现 BLE 设备");

    // **打印设备名称**
    if (advertisedDevice.haveName()) {
        Serial.print("🔹 设备名称: ");
        Serial.println(advertisedDevice.getName().c_str());
    } else {
        Serial.println("🔹 设备名称: (无名称)");
    }

    // **检查是否有 0xFF 广播数据**
    if (advertisedDevice.haveManufacturerData()) {
        String manufacturerData = advertisedDevice.getManufacturerData().c_str(); 
        Serial.print("🔹 原始 0xFF 数据 (HEX): ");
        for (size_t i = 0; i < manufacturerData.length(); i++) {
            Serial.printf("%02X ", (uint8_t)manufacturerData[i]);
        }
        Serial.println();

        // **转换为字符串**
        String receivedData = String(manufacturerData.c_str());
        Serial.print("🔹 解析为字符串: ");
        Serial.println(receivedData);

        // **解析 WiFi 并连接**
        connectToWiFi(receivedData);
    }
}

};


void setup() {
    Serial.begin(115200);
    Serial.println("🔍 开始扫描 BLE 广播数据...");

    BLEDevice::init("ESP32_BLE_Receiver");
    pBLEScan = BLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
    pBLEScan->setActiveScan(true);  // **主动扫描广播数据**
}

void loop() {
    Serial.println("\n🔄 重新扫描 BLE 广播数据...");
    pBLEScan->start(SCAN_TIME, false);  // 扫描 5 秒
    delay(5000);
}
// #include <BLEDevice.h>
// #include <BLEUtils.h>
// #include <BLEScan.h>
// #include <BLEAdvertisedDevice.h>

// // 扫描参数设置
// int scanTime = 5; // 扫描时间（秒），0表示持续扫描
// BLEScan* pBLEScan;

// // 广播数据回调处理类
// class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
//     void onResult(BLEAdvertisedDevice advertisedDevice) {
//       // 打印设备基本信息
//       Serial.printf("发现设备: %s\n", advertisedDevice.toString().c_str());
      
//       // 获取广播数据原始字节
//       std::string strServiceData = advertisedDevice.getServiceData();
//       uint8_t* serviceData = (uint8_t*)strServiceData.data();
//       size_t serviceDataLength = strServiceData.length();

//       // 打印原始广播数据（十六进制格式）
//       if (serviceDataLength > 0) {
//         Serial.print("广播数据: ");
//         for (int i=0; i<serviceDataLength; i++) {
//           Serial.printf("%02X ", serviceData[i]);
//         }
//         Serial.println();
//       }

//       // 打印厂商特定数据（如果有）
//       if (advertisedDevice.haveManufacturerData()) {
//         std::string mfgData = advertisedDevice.getManufacturerData();
//         Serial.printf("厂商数据: ");
//         for (int i=0; i<mfgData.length(); i++) {
//           Serial.printf("%02X ", (uint8_t)mfgData[i]);
//         }
//         Serial.println();
//       }
      
//       Serial.println("-------------------------");
//     }
// };

// void setup() {
//   Serial.begin(115200);
//   Serial.println("ESP32-S3 BLE广播数据扫描程序");

//   // 初始化BLE
//   BLEDevice::init("");
//   pBLEScan = BLEDevice::getScan(); // 创建扫描对象
//   pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
//   pBLEScan->setActiveScan(true);     // 主动扫描模式（获取更多数据）
//   pBLEScan->setInterval(100);       // 扫描间隔
//   pBLEScan->setWindow(99);          // 扫描窗口
// }

// void loop() {
//   // 启动扫描
//   BLEScanResults foundDevices = pBLEScan->start(scanTime, false);
//   Serial.print("找到设备数量: ");
//   Serial.println(foundDevices.getCount());
//   pBLEScan->clearResults(); // 清空结果缓存
  
//   delay(2000);
// }

// #include <BLEDevice.h>
// #include <BLEScan.h>

// #define SCAN_TIME 5  // BLE 扫描时间 (秒)
// BLEScan *pBLEScan;

// // **🔹 1. 先定义 MyAdvertisedDeviceCallbacks**
// class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
//     void onResult(BLEAdvertisedDevice advertisedDevice) {
//         Serial.println("\n📡 发现 BLE 设备");
        
//      if (advertisedDevice.haveManufacturerData()) {
//     Serial.println("\n📡 收到 BLE 广播数据");

//     // **直接打印 `std::string` 数据（可能丢失非 ASCII 字符）**
//     Serial.print("🔹 直接打印: ");
//     Serial.println(advertisedDevice.getManufacturerData().c_str());

//     // **打印 `HEX` 以确保数据完整**
//            String manufacturerData = advertisedDevice.getManufacturerData().c_str(); 
//     Serial.print("🔹 `0xFF` 数据 (HEX): ");
//     for (size_t i = 0; i < manufacturerData.length(); i++) {
//         Serial.printf("%02X ", (uint8_t)manufacturerData[i]);
//     }
//     Serial.println();

//     // **转换为字符串并打印**
//     String receivedData = "";
//     for (size_t i = 0; i < manufacturerData.length(); i++) {
//         receivedData += (char)manufacturerData[i];
//     }

//     Serial.print("🔹 解析为字符串: ");
//     Serial.println(receivedData);
// }

//     }
// };

// // **🔹 2. setup() 在类定义之后**
// void setup() {
//     Serial.begin(115200);
//     Serial.println("🔍 开始扫描 BLE 广播数据...");

//     BLEDevice::init("ESP32_BLE_Receiver");
//     pBLEScan = BLEDevice::getScan();
//     pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());  // ✅ 确保 setup() 之前定义了 MyAdvertisedDeviceCallbacks
//     pBLEScan->setActiveScan(true);  // **主动扫描广播数据**
// }

// void loop() {
//     Serial.println("\n🔄 重新扫描 BLE 广播数据...");
//     pBLEScan->start(SCAN_TIME, false);  // 扫描 5 秒
//     delay(5000);
// }
//============================================================短接收===============================
// #include <BLEDevice.h>
// #include <BLEScan.h>

// #define SCAN_TIME 5  // 扫描时间（秒）
// #define TARGET_COMPANY_ID1 0x1234  // 目标 Company ID
// #define TARGET_COMPANY_ID2 0x2345  // 目标 Company ID
// BLEScan *pBLEScan;

// class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
//     void onResult(BLEAdvertisedDevice advertisedDevice) {
       

//         // **检查是否有 `0xFF` 厂商数据**
//         if (advertisedDevice.haveManufacturerData()) {
//            String manufacturerData = advertisedDevice.getManufacturerData().c_str(); 

//             // **获取前 2 字节作为 `Company ID`**
//             if (manufacturerData.length() < 2) {
//                 // Serial.println("❌ `0xFF` 数据太短，忽略...");
//                 return;
//             }
//             uint16_t companyID = (manufacturerData[1] << 8) | manufacturerData[0];
//             // **只接收目标 `Company ID` 的广播**
//             // if (companyID != TARGET_COMPANY_ID) {
//             //     Serial.printf("❌ 非目标 Company ID (0x%04X)，忽略...\n", companyID);
//             //     return;
//             //     Serial.printf("🔹 Company ID: 0x%04X\n", companyID);
//             //     // **打印完整 `0xFF` 数据**
//             //     Serial.print("🔹 `0xFF` 数据 (HEX): ");
//             //     for (size_t i = 2; i < manufacturerData.length(); i++) {  // 从第 3 字节开始是数据
//             //         Serial.printf("%02X ", (uint8_t)manufacturerData[i]);
//             //     }
//             //     Serial.println();
//             //     // **解析字符串数据**
//             //     String receivedData = "";
//             //     for (size_t i = 2; i < manufacturerData.length(); i++) {  // 跳过 `Company ID`
//             //         receivedData += (char)manufacturerData[i];
//             //     }
//             //     Serial.print("🔹 解析为字符串: ");
//             //     Serial.println(receivedData);
//              if (companyID == TARGET_COMPANY_ID1) {
//                 // Serial.printf("❌ 非目标 Company ID (0x%04X)，忽略...\n", companyID);
//                 // return;
//                 Serial.printf("🔹 Company ID: 0x%04X\n", companyID);
//                 // // **打印完整 `0xFF` 数据**
//                 // Serial.print("🔹 `0xFF` 数据 (HEX): ");
//                  Serial.println("\n📡 发现 BLE 设备");
//                 // **检查设备名称**
//                 if (advertisedDevice.haveName()) {
//                     Serial.print("🔹 设备名称: ");
//                     Serial.println(advertisedDevice.getName().c_str());
//                 } else {
//                     Serial.println("🔹 设备名称: (无名称)");
//                 }
//                 for (size_t i = 2; i < manufacturerData.length(); i++) {  // 从第 3 字节开始是数据
//                     Serial.printf("%02X ", (uint8_t)manufacturerData[i]);
//                 }
//                 Serial.println();
//                 // **解析字符串数据**
//                 String receivedData = "";
//                 for (size_t i = 2; i < manufacturerData.length(); i++) {  // 跳过 `Company ID`
//                     receivedData += (char)manufacturerData[i];
//                 }
//                 Serial.print("🔹 解析为字符串: ");
//                 Serial.println(receivedData);
//             }                     
//           } else {
//                     // Serial.println("❌ 没有 `0xFF` 数据，忽略...");
//             }
//     }
// };

// void setup() {
//     Serial.begin(115200);
//     Serial.println("🔍 开始扫描 BLE 广播数据...");

//     BLEDevice::init("ESP32_BLE_Receiver");
//     pBLEScan = BLEDevice::getScan();
//     pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
//     pBLEScan->setActiveScan(true);  // **必须开启，确保接收 Scan Response**
// }

// void loop() {
//     Serial.println("\n🔄 重新扫描 BLE 广播数据...");
//     pBLEScan->start(SCAN_TIME, false);  // 扫描 `SCAN_TIME` 秒
//     delay(5000);
// }




// #include <BLEDevice.h>
// #include <BLEScan.h>
// #include <map>
// #include <string>

// #define SCAN_TIME 5  // 扫描时间（秒）
// #define SSID_COMPANY_ID 0x1234  // 发送 SSID 的 Company ID
// #define PASS_COMPANY_ID 0x2345  // 发送密码的 Company ID
// BLEScan *pBLEScan;

// std::string receivedSSID = "";
// std::string receivedPassword = "";

// class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
//     void onResult(BLEAdvertisedDevice advertisedDevice) {
//         if (advertisedDevice.haveManufacturerData()) {
//             String manufacturerData = advertisedDevice.getManufacturerData().c_str();

//             if (manufacturerData.length() < 2) return; // 确保有 Company ID
//             uint16_t companyID = (manufacturerData[1] << 8) | manufacturerData[0];

//             std::string receivedData = "";
//             for (size_t i = 2; i < manufacturerData.length(); i++) {
//                 receivedData += manufacturerData[i];
//             }

//             if (companyID == SSID_COMPANY_ID) {
//                 receivedSSID = receivedData;
//                 Serial.printf("\n📡 发现 SSID 广播: %s\n", receivedSSID.c_str());
//             } 
//             else if (companyID == PASS_COMPANY_ID) {
//                 receivedPassword = receivedData;
//                 Serial.printf("\n📡 发现密码广播: %s\n", receivedPassword.c_str());
//             }

//             // **如果 SSID 和 密码 都收到，则打印完整信息**
//             if (!receivedSSID.empty() && !receivedPassword.empty()) {
//                 Serial.printf("\n✅ 完整 WiFi 连接信息:\n🔹 SSID: %s\n🔹 密码: %s\n", receivedSSID.c_str(), receivedPassword.c_str());
//                 receivedSSID = "";  // 清空，等待新数据
//                 receivedPassword = "";
//             }
//         }
//     }
// };

// void setup() {
//     Serial.begin(115200);
//     Serial.println("🔍 开始扫描 BLE 广播数据...");

//     BLEDevice::init("ESP32_BLE_Receiver");
//     pBLEScan = BLEDevice::getScan();
//     pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
//     pBLEScan->setActiveScan(true);
// }

// void loop() {
//     Serial.println("\n🔄 重新扫描 BLE 广播数据...");
//     pBLEScan->start(SCAN_TIME, false);
//     delay(5000);
// }


// //适配手机-----------------------------------------------------------------------------
// #include <BLEDevice.h>
// #include <BLEScan.h>
// #include <WiFi.h>
// #include <Preferences.h>

// #define BUTTON_PIN 6  // 连接按键的 GPIO 引脚

// #define SCAN_TIME 5  
// #define SSID_COMPANY_ID 0x1234  
// #define PASS_COMPANY_ID 0x2345  

// const int ledPin = 13;    // the number of the LED pin

// BLEScan *pBLEScan;
// Preferences preferences;

// String receivedSSID = "";
// String receivedPassword = "";
// bool wifiConnected = false; // 记录 WiFi 连接状态


// // 清除 WiFi 配置
// void clearWiFiConfig() {
//     Serial.println("❌ 按键触发！正在删除 WiFi 配置信息...");
//     preferences.begin("wifi-config", false);
//     preferences.clear(); // **删除整个 WiFi 存储**
//     preferences.putString("ssid", ""); // 确保 WiFi 信息被覆盖
//     preferences.putString("password", "");
//     preferences.end();

//     WiFi.disconnect(true, true); // **彻底断开 WiFi 并清除缓存**
//     Serial.println("✅ WiFi 配置已删除，ESP32 将重新启动！");
//     delay(2000);
//     ESP.restart();  // **重启 ESP32**
// }

// void connectToWiFi(String ssid, String password) {
//     Serial.printf("\n📡 连接 WiFi...\n🔹 SSID: %s\n🔹 密码: %s\n", ssid.c_str(), password.c_str());
//     WiFi.begin(ssid.c_str(), password.c_str());
//     int timeout = 10;
//     while (WiFi.status() != WL_CONNECTED && timeout-- > 0) {
//         delay(1000);
//         Serial.print(".");
//     }

//     if (WiFi.status() == WL_CONNECTED) {
//         Serial.println("\n✅ WiFi 连接成功！");
//         Serial.print("🔹 IP 地址: ");
//         Serial.println(WiFi.localIP());
        
//         preferences.begin("wifi-config", false);
//         preferences.putString("ssid", ssid);
//         preferences.putString("password", password);
//         preferences.end();
//         Serial.println("✅ WiFi 信息已存储！");

//         wifiConnected = true; // 标记 WiFi 连接成功
//     } else {
//         Serial.println("\n❌ WiFi 连接失败！");
//     }
// }

// class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
//     void onResult(BLEAdvertisedDevice advertisedDevice) {
//         if (wifiConnected) return; // WiFi 连接成功后，停止解析 BLE 数据

//         if (advertisedDevice.haveManufacturerData()) {
//             String manufacturerData = advertisedDevice.getManufacturerData();

//             if (manufacturerData.length() < 2) return;

//             uint16_t companyID = (manufacturerData[1] << 8) | manufacturerData[0]; //合成16位
//             String receivedData = manufacturerData.substring(2);//从索引2开始

//             if (companyID == SSID_COMPANY_ID) {
//                 receivedSSID = receivedData;
//                 Serial.printf("\n 发现 SSID 广播: %s\n", receivedSSID.c_str());
//             } 
//             else if (companyID == PASS_COMPANY_ID) {
//                 receivedPassword = receivedData;
//                 Serial.printf("\n 发现密码广播: %s\n", receivedPassword.c_str());
//             }

//             if (receivedSSID.length() > 0 && receivedPassword.length() > 0) {
//                 connectToWiFi(receivedSSID, receivedPassword);
//                 receivedSSID = "";
//                 receivedPassword = "";
//             }
//         }
//     }
// };

// void setup() {
//     Serial.begin(115200);
//     Serial.println(" 开始扫描 BLE 广播数据...");

//     // pinMode(BUTTON_PIN, INPUT_PULLUP); // 设置按键为上拉模式
//     pinMode(ledPin, OUTPUT);
//     preferences.begin("wifi-config", true);
//     String storedSSID = preferences.getString("ssid", "");
//     String storedPassword = preferences.getString("password", "");
//     preferences.end();

//     if (storedSSID.length() > 0 && storedPassword.length() > 0) {
//         Serial.println(" 发现存储的 WiFi 配置，尝试连接...");
//         connectToWiFi(storedSSID, storedPassword);
//     } else {
//         Serial.println(" 未找到 WiFi 配置，等待 BLE 配置...");
//     }

//     if (!wifiConnected) {
//         BLEDevice::init("ESP32_BLE_Receiver");
//         pBLEScan = BLEDevice::getScan();
//         pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
//         pBLEScan->setActiveScan(true);
//     }
// }

// void loop() {
//     if (!wifiConnected) {
//         Serial.println("\n 重新扫描 BLE 广播数据...");
//         pBLEScan->start(SCAN_TIME, false);
//         digitalWrite(ledPin, HIGH);
//         delay(2000);
//         digitalWrite(ledPin, LOW);
//         delay(1000);
//         digitalWrite(ledPin, HIGH);
//         delay(2000);
//     } else {
//         Serial.println("\n WiFi 已连接，停止 BLE 扫描");
//         digitalWrite(ledPin, HIGH);
//         delay(10000); // 避免过快打印
//     }
//     //     // 检测是否按下按键（低电平触发）
//     // if (digitalRead(BUTTON_PIN) == LOW) { 
//     //     Serial.println("🛑 检测到按键按下，清除 WiFi 配置...");
//     //     clearWiFiConfig();
//     // }
// }

