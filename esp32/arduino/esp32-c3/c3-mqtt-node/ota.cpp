#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClient.h>
#include "ota.h"

void performOTA(const String &url)
{
  Serial.printf("[OTA] Starting update: %s\n", url.c_str());
  WiFiClient client;
  t_httpUpdate_return ret = httpUpdate.update(client, url);

  switch (ret)
  {
  case HTTP_UPDATE_FAILED:
    Serial.printf("[OTA] Update failed: %s\n", httpUpdate.getLastErrorString().c_str());
    break;
  case HTTP_UPDATE_NO_UPDATES:
    Serial.println("[OTA] No updates available");
    break;
  case HTTP_UPDATE_OK:
    Serial.println("[OTA] Update successful, device will restart");
    break;
  }
}
