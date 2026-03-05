# WiFi CSI Sleep Monitor Project

基于WTDKP4C5-S1开发板的WiFi CSI非接触式睡眠监测系统

## 项目概述

本项目实现了一套基于WiFi CSI（Channel State Information）的非接触式睡眠监测系统，利用ESP32-P4的强大处理能力和ESP32-C5的双频WiFi 6功能，实现：

- **心率监测**：检测心跳引起的胸腔微小振动
- **呼吸率监测**：检测呼吸引起的胸腔位移
- **睡眠分期**：基于多特征融合的CNN-LSTM模型
- **床上有人检测**：多特征融合的鲁棒检测
- **精美UI**：基于ESP-Brookesia的智能手机级界面

## 硬件要求

| 组件 | 型号 | 数量 |
|------|------|------|
| 主控板 | WTDKP4C5-S1 | 1 |
| CSI发送端 | ESP32-C5开发板 | 1 |
| 显示屏 | 2.8寸 MIPI DSI (ST7701S, 480x640) | 1 |
| 电源 | USB Type-C / 12V DC | 1-2 |

## 软件环境

- ESP-IDF v5.5
- LVGL v8.4.0
- ESP-Brookesia v0.4.2

## 快速开始

### 1. 环境搭建

```bash
# 安装ESP-IDF v5.5
mkdir -p ~/esp
cd ~/esp
git clone -b v5.5 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32p4,esp32c5
. ./export.sh
```

### 2. 克隆项目

```bash
cd ~/projects
git clone <your-repo-url> sleep_monitor
cd sleep_monitor
```

### 3. 配置项目

```bash
# 设置目标芯片
idf.py set-target esp32p4

# 配置项目（可选）
idf.py menuconfig
```

### 4. 编译和烧录

```bash
# 编译
idf.py build

# 烧录
idf.py -p /dev/ttyUSB0 flash

# 查看日志
idf.py -p /dev/ttyUSB0 monitor
```

## 项目结构

```
sleep_monitor/
├── CMakeLists.txt          # 项目CMake配置
├── sdkconfig.defaults      # 默认SDK配置
├── partitions.csv          # 分区表
├── main/                   # 主程序目录
│   ├── CMakeLists.txt
│   ├── main.c              # 程序入口
│   ├── app_sleep_monitor.c # 睡眠监测应用
│   ├── app_sleep_monitor.h
│   ├── bsp/                # 板级支持包
│   │   ├── bsp_lcd.c       # LCD驱动
│   │   ├── bsp_lcd.h
│   │   ├── bsp_touch.c     # 触摸驱动
│   │   ├── bsp_touch.h
│   │   ├── bsp_wifi.c      # WiFi/CSI驱动
│   │   └── bsp_wifi.h
│   ├── csi/                # CSI信号处理
│   │   ├── csi_collector.c
│   │   ├── csi_collector.h
│   │   ├── csi_preprocessor.c
│   │   └── csi_preprocessor.h
│   ├── algorithm/          # 核心算法
│   │   ├── respiration_extractor.c
│   │   ├── respiration_extractor.h
│   │   ├── heart_rate_extractor.c
│   │   ├── heart_rate_extractor.h
│   │   ├── occupancy_detector.c
│   │   ├── occupancy_detector.h
│   │   ├── sleep_stage_model.c
│   │   └── sleep_stage_model.h
│   ├── ui/                 # UI界面
│   │   ├── page_home.c
│   │   ├── page_sleep_report.c
│   │   ├── page_realtime.c
│   │   ├── page_settings.c
│   │   └── ui_manager.h
│   └── utils/              # 工具函数
│       ├── data_buffer.c
│       ├── data_buffer.h
│       ├── file_storage.c
│       └── file_storage.h
├── components/             # 第三方组件
└── tools/                  # 工具脚本
    └── model_training/     # 模型训练
```

## 硬件连接

### 屏幕连接 (MIPI-DSI 15Pin FPC)

| 引脚 | 信号 | 说明 |
|------|------|------|
| 1-2 | VCC | 3.3V供电 |
| 3-4 | SDA0/SCL0 | I2C触摸 |
| 5-6 | DSI_1D+/- | 数据通道1 |
| 7-8 | DSI_C+/- | 时钟通道 |
| 9-10 | DSI_3D+/- | 数据通道3 |
| 11-12 | DSI_0D+/- | 数据通道0 |
| 13-14 | DSI_2D+/- | 数据通道2 |
| 15 | GND | 地线 |

### CSI部署

```
卧室部署示意图

    [WTDKP4C5-S1] ◄────WiFi CSI (5GHz)────► [ESP32-C5]
    (RX接收端)                               (TX发送端)
         │
         │ MIPI DSI
         ▼
    [显示屏 480x640]
```

部署参数：
- 收发距离：1.5-2.5m
- 安装高度：0.5-1.0m
- 频段：5GHz优先（信道36-64）
- 带宽：80MHz

## 配置说明

### sdkconfig.defaults 关键配置

```
# PSRAM配置（必须启用）
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SIZE=33554432

# LVGL配置
CONFIG_LV_USE_FREETYPE=y

# WiFi远程配置
CONFIG_ESP_WIFI_REMOTE_ENABLED=y
```

## 调试

### 日志级别设置

```c
// 在代码中设置
esp_log_level_set("BSP_LCD", ESP_LOG_DEBUG);
esp_log_level_set("CSI", ESP_LOG_VERBOSE);
```

### 内存监控

```c
ESP_LOGI(TAG, "Free heap: %d bytes", esp_get_free_heap_size());
ESP_LOGI(TAG, "Free PSRAM: %d bytes", esp_get_free_psram_size());
```

## 性能指标

| 指标 | 目标值 | 状态 |
|------|--------|------|
| 呼吸率误差 | < 0.5 BPM | 开发中 |
| 心率误差 | < 2 BPM | 开发中 |
| 睡眠分期准确率 | > 80% | 开发中 |
| 有人检测准确率 | > 95% | 开发中 |
| 系统延迟 | < 5s | 已实现 |

## 开发计划

- [x] 项目框架搭建
- [x] LCD驱动实现
- [x] 触摸驱动实现
- [x] WiFi/CSI基础配置
- [ ] CSI信号处理算法
- [ ] 生理信号提取
- [ ] 睡眠分期模型
- [ ] UI界面开发
- [ ] 数据存储功能
- [ ] 云端同步功能
- [ ] 手机APP开发

## 许可证

MIT License

## 联系方式

如有问题或建议，欢迎提交Issue或Pull Request。

## 致谢

- [ESP-IDF](https://github.com/espressif/esp-idf)
- [LVGL](https://github.com/lvgl/lvgl)
- [ESP-Brookesia](https://github.com/espressif/esp-brookesia)
- [esp-csi](https://github.com/espressif/esp-csi)
- [WTDKP4C5-S1](https://github.com/wireless-tag-com/WTDKP4C5-S1)
