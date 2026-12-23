#include <WiFi.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <Preferences.h>
#include <mbedtls/aes.h>
#include <mbedtls/base64.h>  // 引入 Base64 解码
#include <ArduinoJson.h>

const unsigned char aesKey[16] = { '1','2','3','4','5','6','7','8','9','0','a','b','c','d','e','f' };
const unsigned char aesIV[16]  = { 'a','b','c','d','e','f','1','2','3','4','5','6','7','8','9','0' };

// **Base64 解码**
bool base64Decode(const std::string &input, std::vector<uint8_t> &output) {
    size_t decodedLen = 0;
    output.resize(input.length());  // 预分配空间
    int ret = mbedtls_base64_decode(output.data(), output.size(), &decodedLen, 
                                    (const unsigned char*)input.c_str(), input.length());
    if (ret == 0) {
        output.resize(decodedLen);  // 调整大小到实际解码长度
        return true;
    }
    Serial.println("Base64 解码失败");
    return false;
}

// **AES 解密（支持 PKCS7 填充）**
String aesDecrypt(const uint8_t* input, size_t length) {
    if (length % 16 != 0) {
        Serial.println("错误: AES 密文长度不是 16 的倍数");
        return "";
    }

    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    mbedtls_aes_setkey_dec(&aes, aesKey, 128);

    uint8_t decrypted[length];
    unsigned char iv[16];
    memcpy(iv, aesIV, 16);  // 复制 IV，避免影响全局

    mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_DECRYPT, length, iv, input, decrypted);
    mbedtls_aes_free(&aes);

    // **移除 PKCS7 填充**
    int pad = decrypted[length - 1];
    if (pad > 0 && pad <= 16) {
        for (int i = 0; i < pad; i++) {
            if (decrypted[length - 1 - i] != pad) {
                Serial.println("填充格式错误");
                return "";
            }
        }
        length -= pad;  // 移除填充
    }

    decrypted[length] = '\0';  // 添加字符串终止符
    return String((char*)decrypted);
}

// **BLE 事件回调**
class MyCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pCharacteristic) {
        std::string encryptedDataBase64 = pCharacteristic->getValue().c_str();
        if (encryptedDataBase64.empty()) {
            Serial.println("收到空数据");
            return;
        }

        Serial.println("收到 Base64 加密 WiFi 数据");
        Serial.println(encryptedDataBase64.c_str());

        // **Base64 解码**
        std::vector<uint8_t> encryptedData;
        if (!base64Decode(encryptedDataBase64, encryptedData)) {
            return;
        }

        Serial.println("Base64 解码成功，数据长度: " + String(encryptedData.size()));

        // **AES 解密**
        String decryptedJson = aesDecrypt(encryptedData.data(), encryptedData.size());
        Serial.println("AES 解密后数据: " + decryptedJson);

        // **解析 JSON**
        DynamicJsonDocument doc(256);
        DeserializationError error = deserializeJson(doc, decryptedJson);
        if (!error) {
            String wifiSSID = doc["ssid"].as<String>();
            String wifiPassword = doc["password"].as<String>();

            Serial.println("解析到 WiFi 账号和密码:");
            Serial.print("SSID: "); Serial.println(wifiSSID);
            Serial.print("密码: "); Serial.println(wifiPassword);

            // **存储 WiFi 信息**
            Preferences preferences;
            preferences.begin("wifi-config", false);
            preferences.putString("ssid", wifiSSID);
            preferences.putString("password", wifiPassword);
            preferences.end();

            ESP.restart();
        } else {
            Serial.println("JSON 解析失败");
        }
    }
};
// void clearWiFiConfig() {
//     Preferences preferences;
//     preferences.begin("wifi-config", false);
//     preferences.remove("ssid");
//     preferences.remove("password");
//     preferences.end();

//     Serial.println("WiFi 配置已清除，设备即将重启...");
//     delay(1000);
//     ESP.restart();  // 让设备重启，进入 BLE 配网模式
// }
// **BLE 初始化**
void setupBLE() {
    BLEDevice::init("ESP32_BLE_SETUP");
    BLEServer *pServer = BLEDevice::createServer();
    BLEService *pService = pServer->createService("12345678-1234-5678-1234-56789abcdef0");

    BLECharacteristic *pCharacteristic = pService->createCharacteristic(
        "87654321-4321-6789-4321-abcdef012345",
        BLECharacteristic::PROPERTY_WRITE
    );
    pCharacteristic->setCallbacks(new MyCallbacks());

    pService->start();
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID("12345678-1234-5678-1234-56789abcdef0");
    BLEDevice::startAdvertising();

    Serial.println("BLE 配网模式启动，等待连接...");
}

// **WiFi 连接**
bool connectWiFi() {
  
    Serial.println("🔍 正在检查 WiFi 配置...");
    Preferences preferences;
    preferences.begin("wifi-config", false);
    String wifiSSID = preferences.getString("ssid", "");
    String wifiPassword = preferences.getString("password", "");
    preferences.end();

    if (wifiSSID == "" || wifiPassword == "") {
        Serial.println("未找到 WiFi 配置");
        return false;
    }

    Serial.println("尝试连接 WiFi...");
    WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        // Serial.println("\n");
        // Serial.println(wifiSSID );
        //  Serial.println(" wifi已连接");
        // Serial.printf("当前 WiFi SSID: %s wifi已连接\n", wifiSSID.c_str());
        Serial.println("IP 地址: " + WiFi.localIP().toString());
        return true;
    } else {
        Serial.println("WiFi 连接失败");
        return false;
    }
}

// **主函数**
void setup() {
    Serial.begin(115200);
    if (!connectWiFi()) {
            Serial.println("WiFi 连接失败，启动 BLE 配网...");
      setupBLE();
      }
    else {
      Serial.println("WiFi 已连接");   
      connectWiFi();
    }

}

void loop() {
  Serial.println("🔄 ESP32 运行中...");
  delay(100);
}
