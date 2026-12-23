#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>

class MyScanCallback: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) override {
    std::string mfr = advertisedDevice.getManufacturerData();
    if (mfr.length() > 0) {
      Serial.printf("BLE from %s, RSSI %d dBm\n",
                    advertisedDevice.getAddress().toString().c_str(),
                    advertisedDevice.getRSSI());
      Serial.print("  Manufacturer Data: ");
      for (uint8_t b : mfr) {
        Serial.printf("%02X ", b);
      }
      Serial.println();
      // TODO: 按标准格式解析 b[0..]，提取 Remote ID + GPS 等
    }
  }
};

void setup() {
  Serial.begin(115200);
  BLEDevice::init("esp32_s3_sniffer");
  BLEScan *pScan = BLEDevice::getScan();
  pScan->setAdvertisedDeviceCallbacks(new MyScanCallback());
  pScan->setActiveScan(true);     // 获取 Scan Response
  pScan->setInterval(100);
  pScan->setWindow(99);
  pScan->start(0, nullptr);      // 0 = 无限扫描
}

void loop() {
  // nothing, 全部在回调里处理
  delay(2000);
}
