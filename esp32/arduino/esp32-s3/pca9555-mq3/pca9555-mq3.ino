/*
 * PCA9555PW (NXP) + GB-502 Alcohol Sensor demo (Arduino framework, ESP32-S3)
 * - I2C scan to find PCA9555 (0x20~0x27), init directions
 * - Control a power switch via PCA_IO0_6 (Port0 bit6)
 * - Read alcohol sensor analog voltage (simple filtered)
 */

#include <Wire.h>

// ======== I2C & PCA9555 Wiring (per your schematic) ========
// ESP32-S3 I2C pins (schematic nets IO15_I2C_SDA / IO16_I2C_SCL):contentReference[oaicite:5]{index=5}
static const int I2C_SDA_PIN = 15;
static const int I2C_SCL_PIN = 16;

// PCA9555 registers (datasheet standard)
enum {
  PCA_IN_PORT0    = 0x00,
  PCA_IN_PORT1    = 0x01,
  PCA_OUT_PORT0   = 0x02,
  PCA_OUT_PORT1   = 0x03,
  PCA_POL_PORT0   = 0x04,
  PCA_POL_PORT1   = 0x05,
  PCA_CFG_PORT0   = 0x06, // 1=input, 0=output
  PCA_CFG_PORT1   = 0x07
};

// We'll auto-detect address from 0x20~0x27
uint8_t g_pca_addr = 0;

// ======== Pin mapping on PCA9555 ========
// Your power switch control signal is PCA_IO0_6 (Port0, bit 6):contentReference[oaicite:6]{index=6}
static const uint8_t PCA_PIN_SWITCH = 6; // P0_6

// ======== Alcohol sensor ADC ========
// Connect sensor AO to an ADC-capable pin of ESP32-S3, e.g. GPIO4
static const int ALCOHOL_ADC_PIN = 2;
static const int WARMUP_MS       = 30 * 1000; // warmup time if needed
// Simple conversion placeholder (mV -> "relative ppm"), tune by calibration
float k_ppm_per_mV = 0.1f;
int baseline_mV = -1;

// ======== PCA9555 Low-level helpers ========
bool i2cWrite8(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission() == 0);
}

bool i2cRead8(uint8_t addr, uint8_t reg, uint8_t &val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, 1) != 1) return false;
  val = Wire.read();
  return true;
}

// pin: 0..15  (0..7 = Port0, 8..15 = Port1)
bool pcaPinMode(uint8_t pin, bool isInput) {
  uint8_t port = (pin < 8) ? 0 : 1;
  uint8_t bit  = (pin & 7);
  uint8_t cfgReg = (port == 0) ? PCA_CFG_PORT0 : PCA_CFG_PORT1;

  uint8_t cfg;
  if (!i2cRead8(g_pca_addr, cfgReg, cfg)) return false;
  if (isInput) cfg |=  (1 << bit);
  else         cfg &= ~(1 << bit);
  return i2cWrite8(g_pca_addr, cfgReg, cfg);
}

bool pcaWrite(uint8_t pin, bool level) {
  uint8_t port = (pin < 8) ? 0 : 1;
  uint8_t bit  = (pin & 7);
  uint8_t outReg = (port == 0) ? PCA_OUT_PORT0 : PCA_OUT_PORT1;

  uint8_t val;
  if (!i2cRead8(g_pca_addr, outReg, val)) return false;
  if (level) val |=  (1 << bit);
  else       val &= ~(1 << bit);
  return i2cWrite8(g_pca_addr, outReg, val);
}

bool pcaRead(uint8_t pin, bool &level) {
  uint8_t port = (pin < 8) ? 0 : 1;
  uint8_t bit  = (pin & 7);
  uint8_t inReg = (port == 0) ? PCA_IN_PORT0 : PCA_IN_PORT1;

  uint8_t val;
  if (!i2cRead8(g_pca_addr, inReg, val)) return false;
  level = (val >> bit) & 1;
  return true;
}

bool pcaBegin() {
  // Scan 0x20..0x27 (A2..A0 combinations). Typically all tied to GND -> 0x20.
  for (uint8_t addr = 0x20; addr <= 0x27; ++addr) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      g_pca_addr = addr;
      return true;
    }
  }
  return false;
}

bool pcaInitAllOutputsLow() {
  // Set all pins as outputs (0) and default output low
  if (!i2cWrite8(g_pca_addr, PCA_CFG_PORT0, 0x00)) return false; // all outputs
  if (!i2cWrite8(g_pca_addr, PCA_CFG_PORT1, 0x00)) return false; // all outputs
  if (!i2cWrite8(g_pca_addr, PCA_OUT_PORT0, 0x00)) return false; // low
  if (!i2cWrite8(g_pca_addr, PCA_OUT_PORT1, 0x00)) return false; // low
  return true;
}

// ======== Alcohol sensor helpers ========
int readMilliVoltsMedian(int pin, int samples = 9) {
  if (samples < 3) samples = 3;
  if ((samples & 1) == 0) samples++; // odd
  int n = samples;
  int *buf = (int*)alloca(sizeof(int) * n);
  for (int i = 0; i < n; ++i) buf[i] = analogReadMilliVolts(pin);
  // selection-sort to get median quickly
  for (int i = 0; i < n; ++i) {
    int mi = i;
    for (int j = i + 1; j < n; ++j) if (buf[j] < buf[mi]) mi = j;
    int t = buf[i]; buf[i] = buf[mi]; buf[mi] = t;
  }
  return buf[n/2];
}

// ======== Demo logic ========
void switchPower(bool on) {
  pcaWrite(PCA_PIN_SWITCH, on);
  Serial.printf("[PCA] SWITCH (P0_6) = %s\n", on ? "ON" : "OFF");
}

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println("\nPCA9555 + GB-502 demo (ESP32-S3)");

  // I2C init
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, 400000); // Fast-mode 400k
  delay(5);

  if (!pcaBegin()) {
    Serial.println("ERROR: PCA9555 not found at 0x20~0x27. Check I2C wiring/power.");
    while (1) { delay(500); }
  }
  Serial.printf("PCA9555 detected at 0x%02X\n", g_pca_addr);

  // Initialize all PCA pins as outputs low, then set ONLY the switch pin as output (safe)
  if (!pcaInitAllOutputsLow()) {
    Serial.println("ERROR: PCA9555 init failed");
    while (1) { delay(500); }
  }
  // 确保我们用到的 P0_6 为输出
  pcaPinMode(PCA_PIN_SWITCH, false /*output*/);
  switchPower(false); // 先关

  // Alcohol sensor ADC config
#if defined(ARDUINO_ARCH_ESP32)
  // ESP32 系列建议直接用 analogReadMilliVolts
  // analogReadResolution(12); // 可选
#endif

  // 打开被控电源（若你的传感器需要此电源）
  switchPower(true);

  Serial.println("Warmup...");
  unsigned long t0 = millis();
  while (millis() - t0 < WARMUP_MS) {
    Serial.printf("  %lus\r", (WARMUP_MS - (millis() - t0))/1000);
    delay(250);
  }
  Serial.println("\nWarmup done.");

  // 零点校准（干净空气）
  baseline_mV = readMilliVoltsMedian(ALCOHOL_ADC_PIN, 11);
  Serial.printf("Baseline in clean air: %d mV\n", baseline_mV);
}

void loop() {
  // 周期性读取
  int mv = readMilliVoltsMedian(ALCOHOL_ADC_PIN, 11);
  int dMv = (baseline_mV < 0) ? 0 : (mv - baseline_mV);
  float est_ppm = (dMv > 0) ? dMv * k_ppm_per_mV : 0.0f;

  Serial.printf("Alcohol: %4d mV | Δ%+4d mV | est ppm %.1f\n", mv, dMv, est_ppm);

  // 示例：按周期切一次电（验证你那个开关能正常工作）
  static uint32_t lastToggle = 0;
  if (millis() - lastToggle > 10000) { // 每 10 秒翻转一次
    static bool on = true;
    on = !on;
    switchPower(on);
    lastToggle = millis();
  }

  delay(500);
}



