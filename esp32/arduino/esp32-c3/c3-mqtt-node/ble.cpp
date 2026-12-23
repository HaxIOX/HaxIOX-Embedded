// #include <Arduino.h>
#include <NimBLEDevice.h>
#include <mbedtls/aes.h>
#include <WiFi.h>
#include "my_wifi.h"
#include "mqtt.h"
#include "ble.h"

#define COMPANY_ID_IV 0xA001
#define COMPANY_ID_SSID 0xA002
#define COMPANY_ID_PASS1 0xA003
#define COMPANY_ID_PASS2 0xA004
#define COMPANY_ID_PASS3 0xA005

// AES key (must match sender)
static const uint8_t aes_key[16] = {
  0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
  0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00
};

// Buffers for received segments
static uint8_t aes_iv[16];
static uint8_t ssid_cipher[32], pass_cipher[64], mqtt_cipher[32], pass3_cipher[16];
static size_t ssid_len = 0, pass1_len = 0, pass2_len = 0, mqtt_len = 0, pass3_len = 0;
static bool got_iv = false, got_ssid = false, got_pass1 = false, got_pass2 = false, got_pass3 = false;

// Timing for segment collection
static uint32_t firstTs = 0;
static const uint32_t SEG_TIMEOUT = 2000;  // 2s timeout

extern bool enableBLEProvisioning;
extern bool enableMQTT;
NimBLEScan* pBLEScan = nullptr;

// Helper function to print hex data
void printHexData(const char* prefix, const uint8_t* data, size_t len) {
  Serial.print(prefix);
  for (size_t i = 0; i < len; i++) {
    Serial.printf("%02X ", data[i]);
  }
  Serial.println();
}

// AES-CBC decrypt helper
void aes_cbc_decrypt(const uint8_t* input, size_t len, uint8_t* output,
                     const uint8_t* key, const uint8_t* iv) {
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  uint8_t iv_copy[16];
  memcpy(iv_copy, iv, 16);
  mbedtls_aes_setkey_dec(&aes, key, 128);
  mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_DECRYPT, len, iv_copy, input, output);
  mbedtls_aes_free(&aes);
}

// Callback for advertised devices
class ScanCallbacks : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* device) override {
    if (!enableBLEProvisioning || !device->haveManufacturerData()) return;

    auto data = device->getManufacturerData();
    if (data.size() < 2) return;
    uint16_t companyID = uint8_t(data[0]) | (uint8_t(data[1]) << 8);
    // Only process segments A001-A004, ignore others
    if (companyID < COMPANY_ID_IV || companyID > COMPANY_ID_PASS3) {
      return;
    }
    const uint8_t* payload = (const uint8_t*)data.data() + 2;
    size_t len = data.size() - 2;

    // Print segment info
    Serial.printf("[BLE] [%lu] Received segment [0x%04X], length: %u\n", 
                 millis(), companyID, (unsigned)len);
    printHexData("[BLE] [DATA] ", payload, len);

    // Store segments
    switch (companyID) {
      case COMPANY_ID_IV:
        memcpy(aes_iv, payload, len);
        got_iv = true;
        Serial.println("[BLE] [STATUS] IV segment received");
        break;
      case COMPANY_ID_SSID:
        memcpy(ssid_cipher, payload, len);
        ssid_len = len;
        got_ssid = true;
        Serial.println("[BLE] [STATUS] SSID segment received");
        break;
      case COMPANY_ID_PASS1:
        memcpy(pass_cipher, payload, len);
        pass1_len = len;
        got_pass1 = true;
        Serial.println("[BLE] [STATUS] Password segment 1 received");
        break;
      case COMPANY_ID_PASS2:
        memcpy(pass_cipher + pass1_len, payload, len);
        pass2_len = len;
        got_pass2 = true;
        Serial.println("[BLE] [STATUS] Password segment 2 received");
        break;
      case COMPANY_ID_PASS3:
        memcpy(pass3_cipher, payload, len);
        pass3_len = len;
        got_pass3 = true;
        Serial.println("[BLE] [STATUS] Password segment 3 received");
        break;
      default:
        return;
    }

    bool all = got_iv && got_ssid && got_pass1 && got_pass2 && got_pass3;

    if (all) {
      Serial.println("\n[BLE] [PROCESS] All segments received, processing data...");
      
      // Combine all cipher parts
      size_t total = ssid_len + (pass1_len + pass2_len) + mqtt_len + pass3_len;
      uint8_t full[192] = { 0 };
      size_t idx = 0;
      memcpy(full + idx, ssid_cipher, ssid_len);
      idx += ssid_len;
      memcpy(full + idx, pass_cipher, pass1_len + pass2_len);
      idx += pass1_len + pass2_len;
      memcpy(full + idx, mqtt_cipher, mqtt_len);
      idx += mqtt_len;
      memcpy(full + idx, pass3_cipher, pass3_len);

      // Print combined data
      Serial.printf("[BLE] [DATA] Combined data length: %u\n", (unsigned)total);
      printHexData("[BLE] [DATA] Combined HEX: ", full, total);

      // Decrypt
      uint8_t plain[192] = { 0 };
      aes_cbc_decrypt(full, total, plain, aes_key, aes_iv);
      Serial.print("[BLE] [DATA] Decrypted ASCII: ");
      Serial.write(plain, total);
      Serial.println("\n");

      // Parse tokens SSID:PASS:MQTTSRV:MQTTPORT
      char* ssid = strtok((char*)plain, ":");
      char* pass = strtok(nullptr, ":");
      char* srv = strtok(nullptr, ":");
      char* prt = strtok(nullptr, ":");

      if (ssid && pass) {
        Serial.println("[BLE] [CONFIG] WiFi configuration:");
        Serial.printf("[BLE] [CONFIG] - SSID: %s\n", ssid);
        Serial.printf("[BLE] [CONFIG] - Password: %s\n", pass);
        connectWiFi(ssid, pass);
        wifi_save(ssid, pass);
      }
      
      if (srv && prt) {
        Serial.println("[BLE] [CONFIG] MQTT configuration:");
        Serial.printf("[BLE] [CONFIG] - Server: %s\n", srv);
        Serial.printf("[BLE] [CONFIG] - Port: %s\n", prt);
        MQTT_init(srv, atoi(prt), globalClientId.c_str(), mqttTopic, mqttCallback);
        MQTT_save(srv, atoi(prt));
        enableMQTT = true;
        Serial.println("[BLE] [STATUS] MQTT configuration initialized");
      }

      // Reset for next round
      got_iv = got_ssid = got_pass1 = got_pass2 = got_pass3 = false;
      ssid_len = pass1_len = pass2_len = mqtt_len = pass3_len = 0;
      firstTs = 0;
      delay(100);
      pBLEScan->start(0, true);

      if (WiFi.status() == WL_CONNECTED && client.connected()) {
        Serial.println("[BLE] [STATUS] WiFi & MQTT connected successfully");
        Serial.println("[BLE] [STATUS] Stopping BLE scan");
        enableBLEProvisioning = false;
        pBLEScan->stop();
      }
    }
  }
} scanCallbacks;

// Initialize BLE provisioning scan
void ble_init() {
  Serial.println("\n[BLE] [INIT] Initializing BLE provisioning...");
  NimBLEDevice::init("BLE");
  pBLEScan = NimBLEDevice::getScan();
  Serial.printf("[BLE] [INIT] Scan pointer: %p\n", pBLEScan);

  pBLEScan->setScanCallbacks(&scanCallbacks);
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(100);
  pBLEScan->setDuplicateFilter(false);
  pBLEScan->start(0, true);

  Serial.println("[BLE] [INIT] Initialization completed, scanning started");
}

void ble_loop() {
  // nothing here, scan auto-restarts in callback
}
