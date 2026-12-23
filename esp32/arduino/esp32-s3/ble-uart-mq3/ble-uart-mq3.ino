#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define UART_RX_PIN 18
#define UART_TX_PIN 17
HardwareSerial SerialUART(2);

// --- 定义BLE服务和特征的UUID ---
// 这些是 Nordic Semiconductor 定义的 UART Service UUID
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" // App -> ESP32
#define CHARACTERISTIC_UUID_TX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E" // ESP32 -> App

// --- 协议定义 ---
#define PACKET_START_BYTE    0xFF
#define PACKET_ETHANOL_BYTE  0x17
#define PACKET_LENGTH        9
BLECharacteristic *pTxCharacteristic; // 发送特征
bool deviceConnected = false;         // 设备连接状态标志

uint8_t uartRxBuffer[PACKET_LENGTH];
int bufferIndex = 0;

// BLE特征回调类：处理来自手机App的数据写入事件
class MyCharacteristicCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        String rxValue = pCharacteristic->getValue();

        if (rxValue.length() > 0) {
            Serial.print("从BLE接收到: ");
            Serial.println(rxValue.c_str());
            SerialUART.print(rxValue.c_str());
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
        // 设备断开后，重新开始广播
        pServer->getAdvertising()->start();
    }
};

// 解析酒精浓度数据包
bool parseAlcoholData(uint8_t* packet, float& concentration) {
    if (packet[0] != PACKET_START_BYTE || packet[1] != PACKET_ETHANOL_BYTE) {
        Serial.println("数据包头校验失败");
        return false;
    }
    
    // 验证校验码
    // uint8_t checksum = calculateChecksum(packet, PACKET_LENGTH);
    // if (checksum != packet[8]) {
    //     Serial.print("校验码错误，计算值: 0x");
    //     Serial.print(checksum, HEX);
    //     Serial.print(", 接收值: 0x");
    //     Serial.println(packet[8], HEX);
    //     return false;
    // }
    // 提取数据
    uint8_t unit = packet[2];           // 单位 0x04=ppm
    uint8_t decimals = packet[3];       // 小数位数
    uint8_t concHigh = packet[4];       // 浓度高位
    uint8_t concLow = packet[5];        // 浓度低位
    // 计算浓度值
    uint16_t rawValue = (concHigh << 8) | concLow;
    concentration = rawValue;
    
    // 根据小数位数调整
    for (int i = 0; i < decimals; i++) {
        concentration /= 10.0;
    }
    
    // 打印调试信息
    Serial.println("===== 数据解析成功 =====");
    Serial.print("单位: 0x");
    Serial.print(unit, HEX);
    Serial.println(" (ppm)");
    Serial.print("小数位数: ");
    Serial.println(decimals);
    Serial.print("原始值: ");
    Serial.println(rawValue);
    Serial.print("酒精浓度: ");
    Serial.print(concentration, decimals);
    Serial.println(" ppm");
    Serial.println("========================");
    
    return true;
}

// 通过BLE发送酒精浓度
void sendAlcoholViaBLE(float concentration) {
    if (!deviceConnected) {
        return;
    }
    
    // 格式化字符串：酒精浓度=XXX.XX ppm
    char bleMessage[64];
    snprintf(bleMessage, sizeof(bleMessage), "酒精浓度=%.2f ppm\r\n", concentration);
    
    // 发送到BLE
    pTxCharacteristic->setValue(bleMessage);
    pTxCharacteristic->notify();
    
    Serial.print("已通过BLE发送: ");
    Serial.print(bleMessage);
}

void setup() {
    // 启动主串口用于调试输出
    Serial.begin(115200);
    Serial.println("正在启动 ESP32-S3 BLE 转 UART 程序...");
    Serial.println("增强功能：酒精浓度数据解析");

    // 启动硬件串口2，设置波特率、配置、RX引脚、TX引脚
    SerialUART.begin(9600, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

    // --- 初始化BLE ---
    // 1. 创建并命名BLE设备
    BLEDevice::init("CARD");

    // 2. 创建BLE服务器
    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks()); // 设置服务器回调

    // 3. 创建BLE服务
    BLEService *pService = pServer->createService(SERVICE_UUID);

    // 4. 创建发送(TX)特征
    //    - 属性: NOTIFY (通知)
    pTxCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID_TX,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
    // 添加一个描述符，这是让App知道可以订阅通知所必需的
    pTxCharacteristic->addDescriptor(new BLE2902());

    // 5. 创建接收(RX)特征
    //    - 属性: WRITE (写入)
    BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
                                           CHARACTERISTIC_UUID_RX,
                                           BLECharacteristic::PROPERTY_WRITE
                                         );
    // 为接收特征设置回调，当App写入数据时会触发
    pRxCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

    // 6. 启动服务
    pService->start();

    // 7. 开始广播
    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID); // 在广播中包含服务UUID
    pAdvertising->start();
    
    Serial.println("BLE服务已启动，正在广播...");
    Serial.println("串口2已在 RX:18, TX:17 上以 9600 波特率运行。");
    Serial.println("等待接收酒精传感器数据...");
}

void loop() {
    // 检查是否有数据从硬件串口(RX:18)传来
    while (SerialUART.available()) {
        uint8_t incomingByte = SerialUART.read();
        
        // 状态机：寻找起始位
        if (bufferIndex == 0) {
            if (incomingByte == PACKET_START_BYTE) {
                uartRxBuffer[bufferIndex++] = incomingByte;
            }
        } 
        // 继续接收数据
        else {
            uartRxBuffer[bufferIndex++] = incomingByte;
            
            // 如果接收到完整的数据包
            if (bufferIndex >= PACKET_LENGTH) {
                // 打印原始数据
                Serial.print("接收到完整数据包: ");
                for (int i = 0; i < PACKET_LENGTH; i++) {
                    Serial.print("0x");
                    if (uartRxBuffer[i] < 0x10) Serial.print("0");
                    Serial.print(uartRxBuffer[i], HEX);
                    Serial.print(" ");
                }
                Serial.println();
                
                // 解析数据
                float concentration = 0.0;
                if (parseAlcoholData(uartRxBuffer, concentration)) {
                    // 发送到BLE
                    sendAlcoholViaBLE(concentration);
                }
                
                // 重置缓冲区
                bufferIndex = 0;
                memset(uartRxBuffer, 0, PACKET_LENGTH);
            }
        }
    }
    delay(10);
}
