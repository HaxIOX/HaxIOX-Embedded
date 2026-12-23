# Embedded — 嵌入式工程合集

本仓库按平台与框架分层组织（ESP32 ESP-IDF / Arduino / PlatformIO + STM32），仅纳入项目源码与必要轻量组件；构建产物、第三方大组件库与官方例程包通过 `.gitignore` 排除。

## 目录结构

```text
Embedded/
├── esp32/
│   ├── esp-idf/             # ESP-IDF 工程（详见 esp32/esp-idf/README.md）
│   │   ├── projects/        # 7 个正式/现役工程
│   │   ├── demos/           # 27 个按外设分类的独立实验
│   │   ├── 实战派/          # 立创实战派 ESP32-S3 官方参考例程（本地存放，未入库）
│   │   └── archive/         # 历史旧版纯源码留底
│   ├── arduino/             # Arduino 实验草图（按芯片分组）
│   │   ├── esp32-s3/        # 27 个 ESP32-S3 实验（音频/传感器/Wi-Fi/BLE/屏幕）
│   │   ├── esp32-c3/        # c3-mqtt-node, c3-wifi-recv
│   │   ├── esp32-c6/        # c6-mq3-light
│   │   └── common/          # ble-scan, nano-web-server, nvs-clear, uart-bridge, wifi-mqtt-config
│   └── platformio/          # esp32-c3-platformio
└── stm32/
    └── Template/            # STM32F4 HAL 模板工程（Drivers/ HAL 库由 CubeMX 按 Template.ioc 生成，未入库）
```

## 正式项目速查（`esp32/esp-idf/projects/`）

- `WIFI_Beacon`：GB 46750-2025 + GB 42590 Wi-Fi/BLE 广播式运行识别动态模拟发射器
- `card-b-v2`：手牌终端（摄像头拍照存 SD + SPI 从机 + 通知 UI + 电量显示 + 自定义中文字体）
- `breath-tracker-4g`：多传感器与饮酒/吹气监测（EG800K 4G + Wi-Fi 切换 + GM502B + IMU + 扫描）
- `drone-detection-v3`：无人机检测工程 v3
- `rid-epaulette`：Remote ID 肩章终端工程
- `ble-wifi-sniff`：BLE / Wi-Fi 嗅探方案合集（`modular` / `single-file` / `ota`）
- `imu-run-detect`：IMU 跑步状态识别工程
