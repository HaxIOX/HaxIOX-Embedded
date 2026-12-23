# ESP-IDF 项目合集索引

本目录按“正式项目 / 外设实验 / 官方例程 / 历史归档”四层组织。

## 目录结构

### `projects/`（正式与现役工程，均已纳入 Git 管理）

| 项目 | 说明 | 备注 |
|---|---|---|
| `WIFI_Beacon` | GB 46750-2025 + GB 42590 Wi-Fi/BLE 广播式运行识别动态模拟发射器 | 含 500m 圆周与高度仿真 |
| `drone-detection-v3` | 无人机检测工程 v3 | 含 `managed_components` 依赖描述 |
| `rid-epaulette` | Remote ID 肩章终端工程 | — |
| `ble-wifi-sniff` | BLE / Wi-Fi 嗅探方案合集（`modular` / `single-file` / `ota` 三变体） | — |
| `card-b-v2` | 手牌终端（摄像头预览/拍照存 SD + SPI 从机 + 通知 UI + 电量显示 + 中文字体） | 含 `archive/card-b-v1` 标签与 `archive/notify-ui` 分支 |
| `breath-tracker-4g` | 多传感器与饮酒/吹气监测（EG800K 4G + Wi-Fi 切换 + GM502B + IMU + 扫描） | 原 `template` |
| `imu-run-detect` | IMU 跑步状态识别工程 | 原 `template-app` |

### `demos/`（独立外设与功能实验）

- `audio/`：`i2s-standard`、`pam8302`
- `bus/`：`esp32-s3-otg-uart`、`spi-device`、`spi-master`、`uart`、`uart-bridge`
- `display/`：`lcd-basic`、`lcd-color`、`lcd-image`、`lvgl`、`st7789`
- `sensors-io/`：`adc`、`blink`、`gm502b-ble-test`、`gm502b-test`、`icm42688`、`key-battery`、`led-strip`、`rgb`、`sensor`
- `storage/`：`sd-card`、`sdmmc`、`spiffs`
- `vision/`：`camera`、`camera-example`、`human-detect`（通过 `EXTRA_COMPONENT_DIRS` 复用 `实战派/13-human_face_detection/components`）
- `wireless/`：`ble`、`ble-scanner`、`mqtt`、`wifi-beacon-rx`、`wifi-scanner`

### `实战派/`（立创实战派 ESP32-S3 官方参考例程）

- 完整官方例程合集（已清理 `build` 编译缓存与原始压缩包），供硬件参数对照与组件复用。

### `archive/`（历史旧版留底）

- `card-v0`：早期手牌原型源码（已清理 `managed_components`）
- `wifi-beacon-legacy`：旧版 `wifi-beacon` 与 `esp32-nano` 源码
- `legacy-template`：空白 ESP-IDF 模板留底
