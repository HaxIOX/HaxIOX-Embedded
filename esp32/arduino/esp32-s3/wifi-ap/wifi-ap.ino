#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

Preferences preferences;  // 用于保存 WiFi 配置
WebServer server(80);     // Web 服务器监听 80 端口

const char* ap_ssid = "ESP32_Setup";  // ESP32 热点名称
const char* ap_password = "12345678"; // 热点密码

String st_ssid;
String st_password;

// 页面：配网 HTML 表单
const char* html_page = R"rawliteral(
  <!DOCTYPE HTML><html lang="zh-CN">
  <head>
    <meta charset="UTF-8">
    <title>ESP32 配网</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
  </head>
  <body>
    <h2>ESP32 WiFi 配置</h2>
    <form action="/save" method="POST">
      WiFi 名称: <input type="text" name="ssid"><br>
      WiFi 密码: <input type="password" name="password"><br><br>
      <input type="submit" value="提交">
    </form>
  </body>
  </html>
)rawliteral";

void setup() {
  Serial.begin(115200);

  preferences.begin("wifi-config", false);

  // 尝试读取已保存的 WiFi 配置信息
  st_ssid = preferences.getString("ssid", "");
  st_password = preferences.getString("password", "");

  if (st_ssid != "" && st_password != "") {
    Serial.println("正在尝试连接已保存的 WiFi...");
    WiFi.begin(st_ssid.c_str(), st_password.c_str());

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
      delay(500);
      Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nWiFi 连接成功");
      Serial.println(WiFi.localIP());
      return;
    }
  }

  // 如果 WiFi 连接失败，启动 AP 模式
  Serial.println("WiFi 连接失败，启动热点进行配网...");
  WiFi.softAP(ap_ssid, ap_password);
  Serial.print("热点IP地址: ");
  Serial.println(WiFi.softAPIP());

  // 设置 Web 服务器路由
  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", html_page);
  });

  server.on("/save", HTTP_POST, []() {
    st_ssid = server.arg("ssid");
    st_password = server.arg("password");

    // 保存 WiFi 配置信息
    preferences.putString("ssid", st_ssid);
    preferences.putString("password", st_password);

    server.send(200, "text/html", "<h2>配置已保存，请重启设备</h2>");
    delay(1000);
    ESP.restart();
  });

  server.begin();
}

void loop() {
  server.handleClient();
}
