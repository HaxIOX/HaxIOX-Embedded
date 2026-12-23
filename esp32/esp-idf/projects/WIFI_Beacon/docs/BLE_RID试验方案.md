# BLE RID 试验方案

## 1. 目的

在不修改现有 GB 46750 WiFi 发射路径的前提下，验证 ESP32-C3 能否通过通用 RID 接收器可识别的 BLE 广播发送同一组飞行数据。

本试验采用 OpenDroneID/ASTM BLE 4 Legacy 广播。它用于验证 BLE 接收兼容性，不作为 GB 46750 正式 BLE 承载方案。

## 2. 当前问题

当前 BLE 广播使用以下私有封装：

```text
51 FF FF FF [78-byte GB 46750 packet]
```

- `0xFF` 是 Manufacturer Specific Data。
- `0xFFFF` 是实验 Company ID。
- 82 字节数据只能通过 BLE Extended Advertising 发送。
- 通用 RID 接收器不会把该私有封装识别为 OpenDroneID。

## 3. 试验格式

BLE 广播改为 31 字节 OpenDroneID Legacy Advertising：

```text
1E 16 FA FF 0D CC [25-byte OpenDroneID message]
```

| 字段 | 长度 | 含义 |
|---|---:|---|
| `1E` | 1 | AD Structure 后续长度 30 字节 |
| `16` | 1 | Service Data - 16-bit UUID |
| `FA FF` | 2 | ASTM Remote ID UUID `0xFFFA`，小端序 |
| `0D` | 1 | OpenDroneID 应用码 |
| `CC` | 1 | 广播计数器，每次发送递增 |
| ODID message | 25 | OpenDroneID 标准消息 |

不再使用 Company ID `0xFFFF`，也不把 78 字节 GB 数据包直接放入 BLE 广播。

## 4. 数据映射

继续使用现有模拟飞行数据作为唯一数据源，由 BLE 适配器转换为 OpenDroneID 消息。

| 当前数据 | OpenDroneID 消息 |
|---|---|
| `unique_product_id` | Basic ID / UAS ID |
| 无人机经纬度、高度、航向、速度 | Location/Vector |
| 操控站经纬度 | System |
| 可确认的运营人标识 | Operator ID |
| 运行状态 | Location/Vector 状态字段 |

没有明确 OpenDroneID 定义的 GB 专有字段不做私有扩展，避免生成接收器无法解释的数据。

当前数据模型没有独立运营人标识。试验阶段临时将 `registration_mark` 映射为 Operator ID，
仅用于验证接收器解析；生产实现必须改为真实运营人标识。

## 实施状态

- 已引入 `opendroneid-core-c` 提交 `4b266c7c33e5299bfbe8427ed8518e869e3a7d7f`。
- 已实现四类消息编码、31 字节外层封装和 BLE Legacy PDU 轮播。
- 已完成 BLE 与 WiFi 固件构建。
- 待完成第二设备原始扫描和 Android 连续接收验证。

## 5. 实施步骤

1. 引入并固定一个经过核对的 `opendroneid-core-c` 版本，保留其许可证文件。
2. 新增 BLE RID 适配模块，只负责把现有飞行数据映射为 OpenDroneID 数据结构并编码为 25 字节消息。
3. 将 BLE 发射模块改为 Legacy Advertising，广播内容使用 UUID `0xFFFA` 的 Service Data。
4. 按固定周期轮播 Basic ID、Location/Vector、System 和 Operator ID；计数器每包递增。
5. 启动日志输出广播类型、消息类型、计数器和最终 31 字节长度，不在每个广播周期打印完整载荷。
6. 保持 WiFi 编码器、WiFi Beacon 和 GB 46750 数据包不变，重新验证 WiFi 构建。

## 6. 验证方法

### 6.1 原始广播验证

使用支持 BLE 扫描的第二块 ESP32-C3，不设置设备名、可连接状态或 Company ID 过滤。

必须观察到：

- 广播间隔稳定，无持续中断。
- AD Type 为 `0x16`。
- UUID 字节为 `FA FF`。
- 应用码为 `0x0D`。
- 每包总长度为 31 字节。
- 广播计数器持续变化。

### 6.2 RID 接收验证

使用 OpenDroneID Receiver Android 接收至少 5 分钟。

必须观察到：

- 接收器显示无人机标识。
- 经纬度、航向、速度和高度与模拟数据一致。
- 操控站位置能够解析。
- 没有持续出现消息长度或协议版本错误。

### 6.3 回归验证

- BLE 模式完整构建成功。
- WiFi 模式完整构建成功。
- WiFi 模式生成的 GB 46750 数据包仍为 78 字节。
- BLE 与 WiFi 使用同一组源数据，不复制飞行数据定义。

### 6.4 当前验证状态

- 已完成 COM25 烧录和 12 秒发射端运行日志检查。
- 31 字节载荷自检、BLE 4 Legacy Advertising 启动和四类消息轮播更新均通过。
- 第二块 ESP32-C3 原始扫描和 OpenDroneID Receiver Android 连续接收 5 分钟仍待执行，因此尚未完成空口验收。

## 7. 验收条件

以下条件全部满足才算试验成功：

1. ESP32-C3 原始扫描能够连续收到合法的 `0xFFFA` Service Data。
2. OpenDroneID Receiver Android 能稳定显示并更新目标。
3. BLE 广播中不再出现实验 Company ID `0xFFFF`。
4. WiFi GB 46750 发射行为未发生变化。
5. 文档和日志明确区分“GB 46750 WiFi”与“OpenDroneID BLE”。

## 8. 不在本次试验范围内

- 不声明 OpenDroneID BLE 符合 GB 46750 BLE 承载要求。
- 不实现 BLE 5 Extended Advertising Message Pack。
- 不加入私有分片协议。
- 不实现认证消息和生产密钥管理。
- 不修改当前 GB 46750 字段编码规则。

## 9. 失败判定与处理

- 原始扫描收不到：检查射频、广播启动参数和扫描器能力，不进入协议解析阶段。
- 原始扫描收到但 RID 应用不显示：检查 UUID、应用码、计数器和 25 字节消息编码。
- RID 应用显示但字段错误：只修正数据映射，不修改传输模块。
- WiFi 回归失败：停止 BLE 试验变更，恢复 WiFi 构建通过后再继续。

## 10. 参考实现

- OpenDroneID core C library: https://github.com/opendroneid/opendroneid-core-c
- OpenDroneID Android receiver: https://github.com/opendroneid/receiver-android
- OpenDroneID project: https://www.opendroneid.org/
- ASTM F3411: https://www.astm.org/f3411-22a.html
