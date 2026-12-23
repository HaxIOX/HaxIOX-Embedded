#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEAdvertising.h>
#include <mbedtls/aes.h>
#include <Preferences.h>


// 设备配置
#define AP_SSID      "ESP32-Config"    // AP模式名称
#define AP_PASSWORD  "12345678"        // AP模式密码
#define BLE_NAME     "SmartHub-BLE"    // BLE设备名称

// 网络服务
WebServer server(80);                  // Web服务器端口
BLEAdvertising* pAdvertising;          // BLE广播对象

// 可配置参数（初始默认值）
char wifiSSID[32] = "VIBTEK-2.4G";
char wifiPass[64] = "vibrantech@1305-1";
char mqttServer[64] = "192.168.71.251";
int mqttPort = 1883;

// 加密配置
const uint8_t aesKey[16] = { 0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,
                             0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,0x00 };
uint8_t aesIV[16];                     // 动态生成的IV
uint8_t encryptedData[128];            // 加密缓冲区
size_t encryptedLen = 0;               // 实际加密长度
bool shouldUpdateBroadcast = false;    // 数据更新标志

// 广播状态控制
uint8_t broadcastState = 0;           // 当前广播段
uint8_t totalStates = 5;              // 总段数（动态计算）

// —— 新增：保存待加密明文，方便打印
char plaintextBuf[128];
Preferences prefs;

/*--------------------- AES加密函数 ---------------------*/
void aesEncrypt(const uint8_t* input, size_t inputLen, 
               uint8_t* output, size_t& outputLen) 
{
    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    uint8_t iv[16];
    memcpy(iv, aesIV, 16);

    // 计算填充长度
    size_t paddedLen = ((inputLen + 15) / 16) * 16;
    uint8_t padded[128] = {0};
    memcpy(padded, input, inputLen);

    // 执行加密
    mbedtls_aes_setkey_enc(&aes, aesKey, 128);
    mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_ENCRYPT, 
                         paddedLen, iv, padded, output);
    outputLen = paddedLen;

    mbedtls_aes_free(&aes);
}

/*--------------------- BLE广播段处理 ---------------------*/
void sendBroadcastSegment(uint16_t segID, const uint8_t* data, size_t len) {
    pAdvertising->stop();  // 停止当前广播

    // 构建广播数据包
    String payload;
    payload.reserve(2 + len);
    payload += (char)(segID & 0xFF);       // 小端序
    payload += (char)((segID >> 8) & 0xFF);
    payload.concat((const char*)data, len); // 二进制安全追加

    // 设置广播数据
    BLEAdvertisementData advData;
    // advData.setManufacturerData(std::string(payload.c_str(), payload.length()));
    advData.setManufacturerData(String(payload.c_str(), payload.length()));
    pAdvertising->setAdvertisementData(advData);
    pAdvertising->start();

    // 调试输出
    Serial.printf("[BLE] Segment 0x%04X (%d bytes): ", segID, len);
    for(size_t i=0; i<len; i++) Serial.printf("%02X ", data[i]);
    Serial.println();
}

/*--------------------- Web页面生成 ---------------------*/
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>智能设备配置</title>
    <style>
        body {
            font-family: 'Segoe UI', sans-serif;
            max-width: 600px;
            margin: 20px auto;
            padding: 20px;
            background-color: #f0f2f5;
        }
        .config-box {
            background: white;
            padding: 25px;
            border-radius: 12px;
            box-shadow: 0 2px 8px rgba(0,0,0,0.1);
        }
        h1 {
            color: #1a73e8;
            text-align: center;
            margin-bottom: 30px;
        }
        .form-group {
            margin-bottom: 20px;
        }
        label {
            display: block;
            margin-bottom: 8px;
            color: #5f6368;
            font-weight: 500;
        }
        input {
            width: 100%;
            padding: 10px;
            border: 1px solid #dadce0;
            border-radius: 6px;
            font-size: 14px;
            box-sizing: border-box;
        }
        input:focus {
            border-color: #1a73e8;
            outline: none;
            box-shadow: 0 0 0 2px #e8f0fe;
        }
        button {
            background: #1a73e8;
            color: white;
            border: none;
            padding: 12px 24px;
            border-radius: 6px;
            font-size: 16px;
            cursor: pointer;
            width: 100%;
            transition: background 0.2s;
        }
        button:hover {
            background: #1557b0;
        }
        .status {
            text-align: center;
            margin-top: 15px;
            color: #34a853;
            font-weight: 500;
        }
    </style>
</head>
<body>
    <div class="config-box">
        <h1>设备网络配置</h1>
        <form action="/config" method="POST" onsubmit="showStatus()">
            <div class="form-group">
                <label>WiFi名称 (SSID)</label>
                <input type="text" name="ssid" value="%SSID%" maxlength="27" required>
            </div>
            <div class="form-group">
                <label>WiFi密码</label>
                <input type="password" name="pass" value="%PASS%" maxlength="27" required>
            </div>
            <div class="form-group">
                <label>MQTT服务器</label>
                <input type="text" name="mqtt" value="%MQTT%" maxlength="27" required>
            </div>
            <div class="form-group">
                <label>MQTT端口</label>
                <input type="number" name="port" value="%PORT%" min="1" max="65535" required>
            </div>
            <button type="submit">保存并广播配置</button>
        </form>
        <div id="status" class="status"></div>
    </div>

    <script>
        function showStatus() {
            document.getElementById('status').textContent = "配置更新中...";
        }
    </script>
</body>
</html>
)rawliteral";

/*--------------------- Web请求处理 ---------------------*/
void handleRoot() {
    // 替换占位符为当前值
    String page = htmlPage;
    page.replace("%SSID%", wifiSSID);
    page.replace("%PASS%", wifiPass);
    page.replace("%MQTT%", mqttServer);
    page.replace("%PORT%", String(mqttPort));
    server.send(200, "text/html", page);
}

void handleConfig() {
    // 获取表单参数
    String newSSID = server.arg("ssid");
    String newPass = server.arg("pass");
    String newMQTT = server.arg("mqtt");
    int newPort = server.arg("port").toInt();

    // 参数校验
    if(newSSID.length() == 0 || newPass.length() < 8 || 
       newMQTT.length() == 0 || newPort <= 0) {
        server.send(400, "text/plain", "参数不合法");
        return;
    }

    // 更新配置
    newSSID.toCharArray(wifiSSID, sizeof(wifiSSID));
    newPass.toCharArray(wifiPass, sizeof(wifiPass));
    newMQTT.toCharArray(mqttServer, sizeof(mqttServer));
    mqttPort = newPort;
    saveConfigToNVS();//存储配置信息

    //打印新配置明文
    snprintf(plaintextBuf, sizeof(plaintextBuf),
            "新配置 -> SSID:%s, 密码:%s, MQTT:%s, 端口:%d",
            wifiSSID, wifiPass, mqttServer, mqttPort);
    Serial.println("============ 接收到新的配置 ============");
    Serial.println(plaintextBuf);
    Serial.println("=======================================");

    // —— 打印待加密广播字符串
    snprintf(plaintextBuf, sizeof(plaintextBuf),
            "%s:%s:%s:%d",
            wifiSSID, wifiPass, mqttServer, mqttPort);
    Serial.println("待加密广播明文:");
    Serial.println(plaintextBuf);

    // 生成加密数据
    char plaintext[128];
    snprintf(plaintext, sizeof(plaintext), "%s:%s:%s:%d", 
            wifiSSID, wifiPass, mqttServer, mqttPort);
    esp_fill_random(aesIV, sizeof(aesIV));
    aesEncrypt((uint8_t*)plaintext, strlen(plaintext), 
              encryptedData, encryptedLen);

    // 更新广播参数
    totalStates = (encryptedLen > 64) ? 6 : 5;
    shouldUpdateBroadcast = true;
    broadcastState = 0;

    server.sendHeader("Content-Type", "text/html; charset=UTF-8");
    server.send(200, "", 
      "<!DOCTYPE html>"
      "<html><head><meta charset=\"UTF-8\"></head>"
      "<body>"
        "<script>"
          "alert('配置已更新！');"
          "window.location='/';"
        "</script>"
      "</body>"
      "</html>"
    );
    // server.send(200, "text/html", 
    //     "<script>alert('配置已更新！');window.location='/';</script>");
}
/**
 * 从 NVS 读取配置到全局变量，
 * 如果 NVS 中不存在，则保留默认值。
 */
void loadConfigFromNVS() {
    prefs.begin("config", false);
    {
        String s = prefs.getString("ssid", wifiSSID);
        s.toCharArray(wifiSSID, sizeof(wifiSSID));
    }
    {
        String p = prefs.getString("pass", wifiPass);
        p.toCharArray(wifiPass, sizeof(wifiPass));
    }
    {
        String m = prefs.getString("mqtt", mqttServer);
        m.toCharArray(mqttServer, sizeof(mqttServer));
    }
    mqttPort = prefs.getInt("port", mqttPort);
    // 不调用 prefs.end()，保持开启状态方便随时写入
}

/**
 * 把当前全局变量写入 NVS，
 * 建议在每次配置变更后调用。
 */
void saveConfigToNVS() {
    prefs.putString("ssid", wifiSSID);
    prefs.putString("pass", wifiPass);
    prefs.putString("mqtt", mqttServer);
    prefs.putInt   ("port", mqttPort);
    // 写入后可选：prefs.end();
}

/*--------------------- 主程序逻辑 ---------------------*/
void setup() {
    Serial.begin(115200);
    // —— 新增：打印初始配置明文
    loadConfigFromNVS();
    snprintf(plaintextBuf, sizeof(plaintextBuf),
            "%s:%s:%s:%d",
            wifiSSID, wifiPass, mqttServer, mqttPort);
    Serial.println("首次待加密广播明文:");
    Serial.println(plaintextBuf);

    // 初始化BLE
    BLEDevice::init(BLE_NAME);
    pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->setScanResponse(false);
    pAdvertising->setMinInterval(0x20);  // 32*0.625ms=20ms
    pAdvertising->setMaxInterval(0x40);  // 64*0.625ms=40ms

    // 启动AP模式
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());

    // 设置Web路由
    server.on("/", handleRoot);
    server.on("/config", HTTP_POST, handleConfig);
    server.begin();

    // 初始加密
    char initialData[128];
    snprintf(initialData, sizeof(initialData), "%s:%s:%s:%d", 
            wifiSSID, wifiPass, mqttServer, mqttPort);
    esp_fill_random(aesIV, sizeof(aesIV));
    aesEncrypt((uint8_t*)initialData, strlen(initialData), 
              encryptedData, encryptedLen);
    totalStates = (encryptedLen > 64) ? 6 : 5;
}

void loop() {
    server.handleClient();  // 处理Web请求
    
    // 分段广播逻辑
    switch(broadcastState) {
        case 0: sendBroadcastSegment(0xA001, aesIV, 16); break;
        case 1: sendBroadcastSegment(0xA002, encryptedData, 16); break;
        case 2: sendBroadcastSegment(0xA003, encryptedData+16, 16); break;
        case 3: sendBroadcastSegment(0xA004, encryptedData+32, 16); break;
        case 4: sendBroadcastSegment(0xA005, encryptedData+48, 16); break;
        case 5: 
            if(encryptedLen > 64)
                sendBroadcastSegment(0xA006, encryptedData+64, encryptedLen-64);
            break;
    }

    // 状态切换（带更新检测）
    if(shouldUpdateBroadcast) {
        broadcastState = 0;
        shouldUpdateBroadcast = false;
    } else {
        broadcastState = (broadcastState + 1) % totalStates;
    }
    
    delay(1000);  // 1秒间隔
}