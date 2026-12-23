#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClient.h>
#include "ota.h"

void performOTA(const String& url) {
  Serial.printf("开始 OTA 升级：%s\n", url.c_str());
  WiFiClient client;
  t_httpUpdate_return ret = httpUpdate.update(client, url);

  switch (ret) {
    case HTTP_UPDATE_FAILED:
      Serial.printf("❌ OTA 失败: %s\n", httpUpdate.getLastErrorString().c_str());
      break;
    case HTTP_UPDATE_NO_UPDATES:
      Serial.println("无可用更新");
      break;
    case HTTP_UPDATE_OK:
      Serial.println("✅ OTA 成功，设备即将重启");
      break;
  }
}
