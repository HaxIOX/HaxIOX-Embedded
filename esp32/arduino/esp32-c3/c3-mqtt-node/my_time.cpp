#include <Arduino.h>
#include <time.h>
#include "my_time.h"

void syncTime()
{
  configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.pool.ntp.org");
  Serial.print("[TIME] Waiting for time sync...");
  time_t now = time(nullptr);
  int retries = 0;
  while (now < 8 * 3600 * 2 && retries < 30)
  {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
    retries++;
  }
  Serial.println();

  if (now > 8 * 3600 * 2)
  {
    Serial.println("[TIME] Time synchronized successfully");
  }
  else
  {
    Serial.println("[TIME] Time synchronization failed");
  }
}

void printCurrentTime()
{
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < 1000)
    return;
  lastPrint = millis();

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);

  char buffer[32];
  strftime(buffer, sizeof(buffer), "%F %T", &timeinfo);
  Serial.print("[TIME] Current time: ");
  Serial.println(buffer);
}
