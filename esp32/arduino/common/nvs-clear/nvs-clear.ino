#include <Preferences.h>

Preferences preferences;

void setup() {
  Serial.begin(115200);

  // 打开命名空间（这里假设之前使用的叫 "my_namespace"）
  preferences.begin("wifi-config", false);

  // 清除该命名空间下的所有键值对
  preferences.clear();

  // 关闭 Preferences
  preferences.end();

  Serial.println("Preferences cleared for 'my_namespace'.");
}

void loop() {
 Serial.println("Preferences cleared for 'my_namespace'.");
}
