#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define ADC_PIN 36
#define POWER_PIN 19

#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLECharacteristic *pTxCharacteristic;
bool deviceConnected = false;

class MyCharacteristicCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        String rxValue = pCharacteristic->getValue();
        if (rxValue.length() > 0) {
            Serial.print("从BLE接收到: ");
            Serial.println(rxValue.c_str());
        }
    }
};

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("设备已连接");
    }

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("设备已断开");
        pServer->getAdvertising()->start();
    }
};

void sendAdcViaBLE(int adcValue) {
    if (!deviceConnected) {
        return;
    }
    
    char bleMessage[64];
    snprintf(bleMessage, sizeof(bleMessage), "ADC=%d\n", adcValue);
    
    pTxCharacteristic->setValue(bleMessage);
    pTxCharacteristic->notify();
    
    Serial.print("BLE发送: ");
    Serial.print(bleMessage);
}




void setup() {
    pinMode(POWER_PIN, OUTPUT);
    digitalWrite(POWER_PIN, LOW);
    pinMode(13, OUTPUT);
    digitalWrite(13, HIGH);
    Serial.begin(115200);
    Serial.println("正在启动 ESP32 ADC BLE 程序...");

    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    BLEDevice::init("CARD");

    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    pTxCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID_TX,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
    pTxCharacteristic->addDescriptor(new BLE2902());

    BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
                                           CHARACTERISTIC_UUID_RX,
                                           BLECharacteristic::PROPERTY_WRITE
                                         );
    pRxCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

    pService->start();

    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->start();
    
    Serial.println("BLE服务已启动，正在广播...");
    Serial.println("等待读取ADC数据...");
}

void loop() {
    int adcValue = analogRead(ADC_PIN);
    float voltage = adcValue * (3.3 / 4095.0);
    
    sendAdcViaBLE(adcValue);
    
    delay(500);
}