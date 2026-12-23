#include <Arduino.h>
#include <NimBLEDevice.h>
#include <mbedtls/aes.h>
#include <WiFi.h>
#include "my_wifi.h"
#include "ble.h"
#define COMPANY_ID_IV     0xA001
#define COMPANY_ID_SSID   0xA002
#define COMPANY_ID_PASS1  0xA003
#define COMPANY_ID_PASS2  0xA004

static const uint8_t aes_key[16] = {
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00
};

static uint8_t aes_iv[16];
static uint8_t ssid_cipher[32];
static uint8_t pass_cipher[64];

static int ssid_len = 0;
static int pass_offset = 0;
static bool has_iv = false;
static bool got_ssid = false;
static bool got_pass1 = false;
static bool got_pass2 = false;

NimBLEScan* pBLEScan = nullptr;

void aes_cbc_decrypt(const uint8_t* input, size_t len, uint8_t* output, const uint8_t* key, const uint8_t* iv) {
    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    uint8_t iv_copy[16];
    memcpy(iv_copy, iv, 16);

    mbedtls_aes_setkey_dec(&aes, key, 128);
    mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_DECRYPT, len, iv_copy, input, output);

    mbedtls_aes_free(&aes);
}

class ScanCallbacks : public NimBLEAdvertisedDeviceCallbacks {
    void onResult(NimBLEAdvertisedDevice* device) override {
        if (!device->haveManufacturerData()) return;

        std::string data = device->getManufacturerData();
        if (data.length() < 2) return;

        uint16_t companyID = (uint8_t)data[0] | ((uint8_t)data[1] << 8);
        const uint8_t* payload = (const uint8_t*)data.data() + 2;
        size_t len = data.length() - 2;

        switch (companyID) {
            case COMPANY_ID_IV:
                memcpy(aes_iv, payload, len);
                has_iv = true;
                Serial.print("\n📥 收到 IV: "); for (int i = 0; i < len; i++) Serial.printf("%02X ", aes_iv[i]); Serial.println();
                break;
            case COMPANY_ID_SSID:
                memcpy(ssid_cipher, payload, len);
                ssid_len = len;
                got_ssid = true;
                Serial.println("📥 收到 SSID 密文");
                break;
            case COMPANY_ID_PASS1:
                memcpy(pass_cipher, payload, len);
                pass_offset = len;
                got_pass1 = true;
                Serial.println("📥 收到密码密文 前段");
                break;
            case COMPANY_ID_PASS2:
                memcpy(pass_cipher + pass_offset, payload, len);
                pass_offset += len;
                got_pass2 = true;
                Serial.println("📥 收到密码密文 后段");
                break;
        }

        if (has_iv && got_ssid && got_pass1) {
            uint8_t full_cipher[96] = {0};
            memcpy(full_cipher, ssid_cipher, ssid_len);
            memcpy(full_cipher + ssid_len, pass_cipher, pass_offset);

            uint8_t plain[96] = {0};
            aes_cbc_decrypt(full_cipher, ssid_len + pass_offset, plain, aes_key, aes_iv);

            Serial.printf("\n✅ 解密原文: %s\n", plain);
            char* ssid = strtok((char*)plain, ":");
            char* pass = strtok(NULL, ":");

            if (ssid && pass) {
                Serial.printf("✅ SSID: %s\n", ssid);
                Serial.printf("✅ 密码: %s\n", pass);
                Serial.println("正在尝试连接 WiFi...");
                connectWiFi(ssid, pass);  // 封装的连接方法
            } else {
                Serial.println("❌ 解密数据格式错误");
            }

            has_iv = got_ssid = got_pass1 = got_pass2 = false;
            pass_offset = 0;
        }
    }
};

void ble_init() {
    NimBLEDevice::init("BLE");
    pBLEScan = NimBLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(new ScanCallbacks());
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(100);
    pBLEScan->start(5, false);
}

void ble_loop() {
  if (enableBLEProvisioning){
    if (WiFi.status() != WL_CONNECTED && !pBLEScan->isScanning()) {
        Serial.println("🔄 重新启动 BLE 扫描...");
        pBLEScan->start(5, false);
    }
  }
}
