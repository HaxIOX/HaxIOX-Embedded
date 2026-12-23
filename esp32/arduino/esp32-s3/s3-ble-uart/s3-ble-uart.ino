

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// --- 定义硬件串口 ---
#define UART_RX_PIN 18
#define UART_TX_PIN 17
HardwareSerial SerialUART(2);

// --- 定义BLE服务和特征的UUID ---
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" 
#define CHARACTERISTIC_UUID_TX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

// --- 全局BLE变量 ---
BLECharacteristic *pTxCharacteristic; // 发送特征
bool deviceConnected = false;         // 设备连接状态标志

// BLE特征回调类：处理来自手机App的数据写入事件
class MyCharacteristicCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        // 获取从App接收到的数据
     String rxValue = pCharacteristic->getValue();

        if (rxValue.length() > 0) {
            // 在调试串口打印接收到的数据
            Serial.print("从BLE接收到: ");
            Serial.println(rxValue.c_str());

            // 将数据发送到硬件串口
            SerialUART.print(rxValue.c_str());
            // 按照要求，在数据后面加上 \r\n
            SerialUART.print("\r\n");
            
            Serial.println("已转发到UART并添加 \\r\\n");
        }
    }
};

// BLE服务器回调类：处理连接和断开事件
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("设备已连接");
    }

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("设备已断开");
      // 设备断开后，重新开始广播，以便可以再次被发现
      pServer->getAdvertising()->start();
    }
};
void setup() {
    Serial.begin(115200);
    Serial.println("正在启动 ESP32-S3 BLE 转 UART 程序...");
    SerialUART.begin(9600, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
    BLEDevice::init("CARD");

    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks()); // 设置服务器回调

    BLEService *pService = pServer->createService(SERVICE_UUID);
)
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
    pAdvertising->addServiceUUID(SERVICE_UUID); // 在广播中包含服务UUID
    pAdvertising->start();
    
    Serial.println("BLE服务已启动，正在广播...");
    Serial.println("串口2已在 RX:18, TX:17 上以 9600 波特率运行。");
}

void loop() {

    if (SerialUART.available()) {
        if (deviceConnected) {
            char uartBuffer[64];
            int len = SerialUART.readBytes(uartBuffer, sizeof(uartBuffer));
            
            if (len > 0) {
                pTxCharacteristic->setValue((uint8_t*)uartBuffer, len);
                pTxCharacteristic->notify();
                
                Serial.print("从UART读取并发送到BLE: ");
                Serial.write(uartBuffer, len);
                Serial.println();
            }
        } else {

            while(SerialUART.available()) {
                SerialUART.read();
            }
        }
    }
    
    // 短暂延时，避免CPU占用过高
    delay(20);
}
