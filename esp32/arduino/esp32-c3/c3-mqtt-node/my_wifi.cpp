#include <WiFi.h>
#include "my_wifi.h"
#include <Preferences.h>
#include "led.h"
Preferences preferences;
// const char* ssid = "VIBTEK-2.4G";
// const char* password = "vibrantech@1305-1";

void wifi_init()
{
  preferences.begin("wifi-config", true);
  String storedSSID = preferences.getString("ssid", "");
  String storedPassword = preferences.getString("password", "");
  preferences.end();
  if (storedSSID.length() > 0 && storedPassword.length() > 0)
  {
    Serial.println("[WIFI] Found stored WiFi credentials, attempting connection...");
    connectWiFi(storedSSID.c_str(), storedPassword.c_str());
  }
  else
  {
    Serial.println("[WIFI] No stored WiFi credentials found, waiting for BLE provisioning...");
  }
}

void connectWiFi(const char *ssid, const char *password)
{
  int retries = 5; // Set maximum retry attempts
  Serial.println("\n[WIFI] Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED && retries > 0)
  {
    delay(500);
    Serial.print(".");
    retries--;
    fastBlink();
  }
  alwaysOn();
  Serial.print("[WIFI] Connected! ");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void wifi_save(const char *ssid, const char *password)
{
  preferences.begin("wifi-config", false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", password);
  preferences.end();
  Serial.println("[WIFI] Credentials saved successfully");
}
