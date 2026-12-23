# 通知功能集成说明

## 集成时间
2025-10-30

## 背景
将独立的notify.c模块功能合并到现有项目架构中，实现统一的通知和电池显示管理。

## notify.c原有功能
1. LCD/LVGL初始化（与display.c重复，已舍弃）
2. 通知UI显示系统
3. 电池电量显示
4. 独立的app_main()函数（已舍弃）

## 集成方案

### 1. 提取的功能
从notify.c中提取以下核心UI功能：
- `show_notification(title, message)` - 显示通知
- `hide_notification()` - 隐藏通知
- `set_battery_level(percentage)` - 设置电池电量
- `create_notification_ui()` - 创建通知UI容器

### 2. 文件修改清单

#### types.h
添加新的事件类型：
```c
APP_EVENT_SHOW_NOTIFICATION  // 显示通知事件
APP_EVENT_HIDE_NOTIFICATION  // 隐藏通知事件
APP_EVENT_SET_BATTERY        // 设置电池电量事件
```

扩展事件数据结构，添加union存储不同类型的数据：
```c
union {
    struct {
        char title[32];
        char message[64];
    } notification;
    uint8_t battery_level;
} data;
```

#### ui.h / ui.c
添加通知功能：
- 声明ChironHeiHK_26字体
- 添加通知UI全局变量（g_notification_box, g_title_label, g_message_label, g_battery_bar）
- 实现4个新函数：
  - `create_notification_ui()` - 创建黑色背景、白色文字的通知界面
  - `show_notification()` - 显示指定标题和消息
  - `hide_notification()` - 隐藏通知
  - `set_battery_level()` - 更新电池电量，低于20%显示红色

#### spi_slave.c
添加JSON命令解析：
- `show_notify` - 解析title和message参数
- `hide_notify` - 无参数
- `set_battery` - 解析level参数（0-100）

使用strncpy安全复制字符串到事件结构体。

#### event_handler.c
添加事件处理：
- `APP_EVENT_SHOW_NOTIFICATION` - 调用show_notification()
- `APP_EVENT_HIDE_NOTIFICATION` - 调用hide_notification()
- `APP_EVENT_SET_BATTERY` - 调用set_battery_level()

所有事件处理都包含日志输出。

#### README.md
更新文档：
- 在ui.c模块说明中添加通知和电池功能描述
- 在命令格式章节添加通知命令示例

## 使用方法

### 命令示例

**显示通知**
```json
{"cmd": "show_notify", "title": "系统", "message": "请准备检测"}
```

**隐藏通知**
```json
{"cmd": "hide_notify"}
```

**设置电池电量**
```json
{"cmd": "set_battery", "level": 85}    // 正常显示白色
{"cmd": "set_battery", "level": 15}    // 低电量显示红色
```

## 功能特性

### 通知UI设计
- 黑色背景（#000000）
- 白色文字（#FFFFFF）
- 使用ChironHeiHK_26字体
- 标题位置：(5, 30)，宽度125px
- 消息位置：(5, 110)，宽度125px
- 自动换行

### 电池电量显示
- 位置：右上角(-5, 5)
- 尺寸：24x12像素
- 范围：0-100%
- 动画效果：LV_ANIM_ON
- 颜色规则：
  - 正常（>20%）：白色（#FFFFFF）
  - 低电量（≤20%）：红色（#F44336）

### 线程安全
所有UI操作都使用lvgl_api_lock保护，确保多线程安全。

## 与现有功能的集成

### 事件流程
```
SPI主机 → JSON命令 → spi_slave解析 → 事件队列 → event_handler → UI函数
```

### 与拍照功能的对比
| 功能 | 拍照 | 通知 |
|------|------|------|
| 触发方式 | SPI命令 | SPI命令 |
| 事件队列 | 同一队列 | 同一队列 |
| 处理优先级 | 9 | 9 |
| UI更新 | LVGL锁保护 | LVGL锁保护 |
| 参数传递 | 无参数 | 标题+消息或电量值 |

## 注意事项

1. **字体依赖**：需要确保ChironHeiHK_26字体已编译到项目中
2. **字符串长度限制**：
   - 标题最大31字符（+1结束符）
   - 消息最大63字符（+1结束符）
3. **电量范围**：建议限制在0-100之间，超出范围可能导致显示异常
4. **UI初始化**：首次调用show_notification时自动创建UI容器
5. **内存管理**：通知UI对象生命周期与屏幕生命周期一致

## 与notify.c的差异

| 项目 | notify.c | 集成后 |
|------|----------|--------|
| LCD初始化 | 独立实现 | 使用display.c |
| 事件触发 | 主循环定时 | SPI命令触发 |
| 字体位置 | 本地声明 | ui.c声明 |
| 全局变量 | 本地作用域 | ui.c管理 |
| app_main | 独立主函数 | 无（已移除） |

## 最终状态

**notify.c已完全集成并删除**
- 所有LVGL UI功能统一在ui.c中管理
- 显示初始化功能在display.c中
- 事件处理在event_handler.c中
- SPI命令解析在spi_slave.c中
- 项目结构更清晰，功能完全保持

## 测试建议

1. 测试通知显示和隐藏
2. 测试不同电量值的显示效果（特别是20%临界值）
3. 测试长标题和长消息的换行效果
4. 测试与摄像头预览的并发显示
5. 测试快速连续发送命令的稳定性

## 未来改进方向

1. 支持通知自动消失（添加timeout参数）
2. 支持多个通知队列
3. 支持自定义字体和颜色
4. 支持通知优先级
5. 添加通知音效（如果有蜂鸣器）
