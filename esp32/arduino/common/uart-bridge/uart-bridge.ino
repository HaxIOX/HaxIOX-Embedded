// ================== 配置区 ==================
// UART1 引脚（根据你实际接线修改）
#define UART1_TX_PIN 32    // ESP32 TX -> 模块 RX
#define UART1_RX_PIN 33    // 模块 TX -> ESP32 RX

// 控制脚
#define PIN_IO13    13     // 上电默认拉低（一般接 PWRKEY 之类）
#define PIN_IO22    22     // 上电默认拉高（一般接 EN/电源控制） 

// 串口波特率（两边要一致）
#define UART0_BAUD  115200
#define UART1_BAUD  115200
// ============================================

// 打印一个字节（方向 + HEX + 可见字符）
void logByte(const char *dir, int b) {
  Serial.print(dir);
  Serial.print(" 0x");
  if (b < 0x10) Serial.print('0');
  Serial.print(b, HEX);
  Serial.print(" '");
  if (b >= 32 && b <= 126) {
    Serial.write(b);   // 可打印字符
  } else {
    Serial.print('.'); // 不可见字符用 . 显示
  }
  Serial.println("'");
}

void setup() {
  // 控制脚初始化
  pinMode(PIN_IO13, OUTPUT);
  pinMode(PIN_IO22, OUTPUT);

  digitalWrite(PIN_IO13, HIGH);  
  digitalWrite(PIN_IO22, HIGH);  // 默认拉高 IO22

  // 初始化 UART0（USB 串口）
  Serial.begin(UART0_BAUD);
  while (!Serial) {
    ; // 等待 USB 串口准备好（有些板子可以省略）
  }

  // 初始化 UART1
  // 参数：波特率, 格式, RX 引脚, TX 引脚
  Serial1.begin(UART1_BAUD, SERIAL_8N1, UART1_RX_PIN, UART1_TX_PIN);

  Serial.println();
  Serial.println("=== ESP32 UART0 <-> UART1 Bridge Started ===");
  Serial.print("UART0 baud: "); Serial.println(UART0_BAUD);
  Serial.print("UART1 baud: "); Serial.println(UART1_BAUD);
  Serial.println("IO13 -> LOW, IO22 -> HIGH");
  Serial.println("--------------------------------------------------");
}

void loop() {
  // 从 UART0(Serial) 转发到 UART1(Serial1)
  while (Serial.available() > 0) {
    int byteIn = Serial.read();
    if (byteIn >= 0) {
      Serial1.write((uint8_t)byteIn);           // 转发给模块
      logByte("[PC -> MOD]", byteIn);           // 在监视器上显示发送内容
    }
  }

  // 从 UART1(Serial1) 转发到 UART0(Serial)
  while (Serial1.available() > 0) {
    int byteIn = Serial1.read();
    if (byteIn >= 0) {
      Serial.write((uint8_t)byteIn);            // 回显给 PC
      logByte("[MOD -> PC]", byteIn);           // 在监视器上显示接收内容
    }
  }

  // 可选：减轻一点点 CPU 占用
  // delay(1);
}
