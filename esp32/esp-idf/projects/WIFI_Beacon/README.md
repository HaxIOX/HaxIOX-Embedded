# WIFI_Beacon

ESP32-C3 广播式运行识别模拟发射器。

## 支持模式

- WiFi 2.4 GHz Beacon：在 Vendor Specific IE 中发送完整 GB 46750 数据包。
- Bluetooth 4 Legacy Advertising：发送 OpenDroneID/ASTM Remote ID 消息。

两种模式使用同一份 `gb46750_data_t` 模拟飞行数据，但分别采用符合所属协议的编码器。

## 模式切换

在 `main/gb46750_config.h` 中设置 `GB46750_TX_TRANSPORT`：

```c
#define GB46750_TX_TRANSPORT GB46750_TRANSPORT_WIFI
// 或
#define GB46750_TX_TRANSPORT GB46750_TRANSPORT_BLE
```

随后执行 `idf.py build`。模拟飞行初始数据位于 `main/gb46750_encoder.c` 的 `default_data`，
动态圆周轨迹由 `main/open_drone_id_simulator.c` 根据飞行速度生成。

## 测试封装说明

GB 46750—2025 定义了运行识别数据包，但未在标准正文指定 WiFi OUI。
WiFi 模式使用实验 OUI，不能作为正式生产协议标识：

- WiFi Vendor IE OUI：`00:00:00`

BLE 模式不封装 GB 46750 字节流，而是使用 OpenDroneID UUID `0xFFFA`、应用码 `0x0D`
和 25 字节标准消息。实现依赖固定版本的 `opendroneid-core-c`，来源记录见
`components/opendroneid/UPSTREAM.md`。

BLE 试验不代表 GB 46750 的正式 BLE 承载方案。

## 烧录

```powershell
idf.py -p PORT flash monitor
```
