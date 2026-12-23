# ESP32-S3 人脸检测移植项目

这是一个基于乐鑫 ESP32-S3 芯片、适配 1.14 寸 135x240 LCD 屏幕的人脸检测项目。该项目使用了乐鑫官方的 ESP-DL 深度学习库，实现了在本地设备上实时检测人脸的功能，并且优化了多任务处理流程，确保程序稳定高效地运行。

## 概述

本项目旨在演示如何在 ESP32-S3 平台上，利用其强大的双核处理器和 PSRAM，高效地运行人脸检测模型。整个程序通过 FreeRTOS 任务队列实现多任务协作，将摄像头图像采集、AI 模型推理和 LCD 显示分离，形成一个流畅的数据处理流水线。

## 硬件配置

- **开发板**: ESP32-S3 开发板
- **LCD**: 1.14 寸 ST7789 驱动，分辨率 135x240
- **摄像头**: OV5640 (或其他支持 QVGA/RGB565 输出的摄像头)

**主要引脚配置:**

- **LCD**:
  - `SCLK`: GPIO39
  - `MOSI`: GPIO40
  - `RST`: GPIO41
  - `DC`: GPIO42
  - `CS`: GPIO45
  - `BL`: GPIO47
- **摄像头**:
  - `SIOD`: GPIO2
  - `SIOC`: GPIO1
  - `D0-D7`: GPIO15, 16, 13, 14, 12, 11, 10, 9
  - `VSYNC`: GPIO6
  - `HREF`: GPIO7
  - `PCLK`: GPIO8
  - `RESET`: GPIO4
  - `PWDN`: -1 (未使用)

## 软件环境

本项目依赖于以下软件和库。请确保你的开发环境已正确配置。

- **ESP-IDF**: `v5.4.2`
- **ESP-DL**: `v2.0.0` (或与你的 ESP-IDF 版本兼容的最新版本)
- **操作系统**: Windows

## 使用说明

### 1. 环境准备

1. 克隆或下载本项目到你的本地。

2. 确保你的 ESP-IDF 版本为 `v5.4.2`。

3. 从 [ESP-DL GitHub 仓库](https://github.com/espressif/esp-dl) 下载与 `ESP-IDF v5.4.2` 兼容的 ESP-DL 版本。

4. 将下载的 `esp-dl` 文件夹，复制到项目的 `components` 目录下。你的目录结构应类似如下:

   ```
   human_detect/
   ├── components/
   │   └── esp-dl/
   ├── main/
   ├── CMakeLists.txt
   └── ...
   ```

### 2. 配置项目

在项目根目录下，运行以下命令来配置项目。

```
idf.py set-target esp32s3
idf.py menuconfig
```

在 `menuconfig` 界面中，你可以根据需要调整以下配置：

- **Component config > ESP-DL**:
  - **Vision-based applications > Human Face Detection**
    - 这里可以调整人脸检测模型的参数，例如置信度阈值。

### 3. 编译与烧录

保存配置并退出 `menuconfig`。然后，运行以下命令编译和烧录程序。

Bash

```
idf.py build
idf.py -p (你的串口号) flash monitor
```

## 功能特点

- **多任务处理**: 利用 FreeRTOS 框架，将摄像头数据采集、AI 推理和 LCD 显示分到独立的任务中，互不阻塞。
- **图像流水线**: 摄像头捕获 320x240 分辨率的图像，由 AI 任务进行人脸检测，随后将处理后的图像缩放到 135x240 分辨率，由 LCD 任务显示。

## 故障排查

如果你在运行中遇到问题，可以参考以下常见的排查步骤：

- **无检测结果**: 确保在摄像头前展示人脸。如果仍然没有结果，尝试在 `menuconfig` 中降低人脸检测的置信度阈值，或检查摄像头方向（图像是否被翻转）。
- **编译失败**: 如果出现 `undefined reference` 或头文件缺失，请检查 `CMakeLists.txt` 文件是否正确包含了所有源文件，并确保 `esp-dl` 库已正确放置在 `components` 目录下。