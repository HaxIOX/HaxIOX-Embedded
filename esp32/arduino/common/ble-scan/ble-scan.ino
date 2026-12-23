#include <NimBLEDevice.h>

// 回调类：处理扫描到的设备
class MyAdvertisedDeviceCallbacks : public NimBLEScanCallbacks {
    void onResult(const NimBLEAdvertisedDevice* device) override {
        // 如果没有厂商数据，跳过
        if (!device->haveManufacturerData()) return;

        std::string mfg = device->getManufacturerData();
        size_t len = mfg.size();
        // 前两字节为 Company ID
        uint16_t companyID = uint8_t(mfg[0]) | (uint8_t(mfg[1]) << 8);

        Serial.printf("接收厂商数据：Company ID=0x%04X, 长度=%u\n", companyID, (unsigned)len - 2);
        Serial.print("内容 HEX:");
        const uint8_t* payload = (const uint8_t*)mfg.data() + 2;
        for (size_t i = 2; i < len; i++) {
            Serial.printf(" %02X", payload[i-2]);
        }
        Serial.println();
    }
}scanCallbacks;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("启动 BLE 扫描测试...");

    // 初始化 NimBLE
    NimBLEDevice::init("BLEScanner");

    // 配置扫描
    NimBLEScan* pScan = NimBLEDevice::getScan();
    pScan->setScanCallbacks(&scanCallbacks);
    pScan->setActiveScan(false);       // 被动扫描，仅监听广告
    pScan->setInterval(100);           // 扫描间隔，单位 0.625ms，即 62.5ms
    pScan->setWindow(100);             // 扫描窗口，同间隔保持 100% 时间监听
    pScan->setDuplicateFilter(false);  // 不去重，接收所有广播

    // 开始异步扫描，duration=0 表示无限期
    pScan->start(0, true);
}

void loop() {
    // 主循环可留空，所有处理在回调中进行
    delay(1000);
}
