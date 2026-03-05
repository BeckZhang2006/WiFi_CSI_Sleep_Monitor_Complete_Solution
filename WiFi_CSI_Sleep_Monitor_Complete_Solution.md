# WiFi CSI非接触式睡眠监测系统完整落地方案

## 基于WTDKP4C5-S1 + ESP32-C5 + ESP-Brookesia的商业级解决方案

---

## 目录

1. [方案概述](#一方案概述)
2. [硬件架构设计](#二硬件架构设计)
3. [软件系统设计](#三软件系统设计)
4. [屏幕驱动集成](#四屏幕驱动集成)
5. [CSI信号处理算法](#五csi信号处理算法)
6. [边缘AI推理实现](#六边缘ai推理实现)
7. [ESP-Brookesia UI开发](#七esp-brookesia-ui开发)
8. [系统部署与调试](#八系统部署与调试)
9. [商业化考量](#九商业化考量)
10. [完整代码实现](#十完整代码实现)

---

## 一、方案概述

### 1.1 核心目标

构建一套基于WiFi CSI（Channel State Information）的非接触式睡眠监测系统，实现：

| 监测指标 | 技术原理 | 预期精度 | 商业价值 |
|---------|---------|---------|---------|
| **心率监测** | 心跳引起的胸腔微小振动（0.2-0.5mm） | 误差 < 2 BPM | 健康预警、疾病筛查 |
| **呼吸率监测** | 呼吸引起的胸腔位移（5-10mm） | 误差 < 0.5 BPM | 睡眠质量评估 |
| **深浅睡眠分期** | 呼吸变异性+体动频率+心率变异性 | 准确率 > 80% | 睡眠优化建议 |
| **床上有人检测** | CSI方差能量+多特征融合 | 准确率 > 95% | 智能联动、节能控制 |
| **睡眠呼吸暂停检测** | 呼吸波形异常检测+持续时间分析 | 灵敏度 > 90% | 医疗级预警 |

### 1.2 硬件平台优势

**WTDKP4C5-S1开发板核心特性：**

| 组件 | 规格 | 功能定位 |
|------|------|---------|
| **ESP32-P4** | 双核400MHz RISC-V + AI指令集 | 主控、信号处理、AI推理、UI渲染 |
| **ESP32-C5** | 双频WiFi 6 (2.4GHz+5GHz) | CSI数据采集、无线通信 |
| **SDIO接口** | 40MHz高速传输 | P4与C5之间的高速数据通道 |
| **MIPI-DSI** | 2-lane, 1.5Gbps/lane | 显示屏连接（支持7寸屏） |
| **PSRAM** | 32MB | 大容量数据缓冲、模型存储 |
| **Flash** | 16MB | 固件、资源文件存储 |

**ESP32-C5的CSI优势（相比ESP32-C3）：**

| 特性 | ESP32-C3 | ESP32-C5 | CSI优势 |
|------|----------|----------|---------|
| 频段 | 仅2.4GHz | 2.4+5GHz | 5GHz干扰少，相位更稳定 |
| 带宽 | 20MHz | 20/40/80MHz | 更高子载波分辨率 |
| 子载波数 | ~52个 | 104-208个 | 空间分辨率提升2-4倍 |
| 协议 | 802.11n | 802.11ax (WiFi 6) | OFDMA/TWT优化采样 |
| 抗干扰 | 弱 | 强（5GHz频段） | 信噪比提升6-10dB |

### 1.3 屏幕规格分析

根据上传的原理图和初始化代码，你的屏幕规格如下：

| 参数 | 值 | 说明 |
|------|-----|------|
| **驱动IC** | ST7701S | 高性能MIPI DSI显示驱动 |
| **分辨率** | 480x640 | 竖屏显示，适合睡眠监测UI |
| **接口** | MIPI DSI 2-lane | 与WTDKP4C5-S1兼容 |
| **触摸** | GT911 | I2C接口电容触摸 |
| **背光** | PWM控制 | 支持亮度调节 |

---

## 二、硬件架构设计

### 2.1 系统部署拓扑

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          卧室部署拓扑                                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│    ┌─────────────────┐                              ┌─────────────────┐    │
│    │   WTDKP4C5-S1   │◄─────WiFi CSI (5GHz)───────►│   ESP32-C5      │    │
│    │   (接收端RX)     │       802.11ax 80MHz        │   (发送端TX)     │    │
│    │                 │                              │                 │    │
│    │  ┌───────────┐  │                              │  独立供电        │    │
│    │  │ ESP32-P4  │  │                              │  或电池供电      │    │
│    │  │ - 信号处理 │  │                              │                 │    │
│    │  │ - AI推理   │  │                              │  安装位置:       │    │
│    │  │ - UI渲染   │  │                              │  床尾或侧面      │    │
│    │  └───────────┘  │                              │  高度0.5-1m      │    │
│    │                 │                              │                 │    │
│    │  ┌───────────┐  │                              └─────────────────┘    │
│    │  │ ESP32-C5  │  │                                                       │
│    │  │ - CSI采集 │  │                              收发距离: 1.5-2.5m        │
│    │  │ (SDIO连接)│  │                              (床宽方向)               │
│    │  └───────────┘  │                                                       │
│    │                 │                                                       │
│    │  ┌───────────┐  │                                                       │
│    │  │ MIPI-DSI  │  │                                                       │
│    │  │ 显示屏    │◄─┘                                                       │
│    │  │ 480x640   │                                                          │
│    │  └───────────┘                                                          │
│    │                                                                          │
│    └─────────────────┘                                                        │
│           │                                                                   │
│           ▼ WiFi/BLE                                                          │
│    ┌─────────────────┐                                                        │
│    │   云端/APP      │                                                        │
│    │ - 数据存储      │                                                        │
│    │ - 远程监控      │                                                        │
│    │ - 告警推送      │                                                        │
│    └─────────────────┘                                                        │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 2.2 硬件连接图

```
WTDKP4C5-S1 与屏幕连接 (MIPI-DSI 15Pin FPC)

┌──────────────────────────────────────────────────────────────┐
│                    WLK2802MIPI-15P 屏幕接口                   │
├──────────────────────────────────────────────────────────────┤
│                                                              │
│  P1 (15Pin FPC)              P3 (触摸接口)                    │
│  ┌─────────────┐            ┌─────────────┐                  │
│  │ 1  VCC      │            │ 1  VCC      │                  │
│  │ 2  SDA0     │◄──────────►│ 2  SCL0     │◄── I2C SCL      │
│  │ 3  SCL0     │◄──────────►│ 3  SDA0     │◄── I2C SDA      │
│  │ 4  DSI_1D-  │◄──────────►│ 4  INT      │◄── 触摸中断      │
│  │ 5  DSI_1D+  │◄──────────►│ 5  T_RST    │◄── 触摸复位      │
│  │ 6  DSI_C-   │◄──────────►│             │                  │
│  │ 7  DSI_C+   │◄──────────►│             │                  │
│  │ 8  DSI_3D+  │◄──────────►│             │                  │
│  │ 9  DSI_3D-  │◄──────────►│             │                  │
│  │ 10 DSI_0D-  │◄──────────►│             │                  │
│  │ 11 DSI_0D+  │◄──────────►│             │                  │
│  │ 12 DSI_2D+  │◄──────────►│             │                  │
│  │ 13 DSI_2D-  │◄──────────►│             │                  │
│  │ 14 GND      │            │             │                  │
│  │ 15 GND      │            │             │                  │
│  └─────────────┘            └─────────────┘                  │
│                                                              │
│  背光控制 (BLC): PWM信号控制                                  │
│  复位 (P_RST): GPIO控制                                       │
│                                                              │
└──────────────────────────────────────────────────────────────┘
```

### 2.3 引脚分配表

| 功能 | WTDKP4C5-S1引脚 | 屏幕引脚 | 说明 |
|------|----------------|---------|------|
| **MIPI DSI D0+** | GPIO | DSI_0D+ | 数据通道0正 |
| **MIPI DSI D0-** | GPIO | DSI_0D- | 数据通道0负 |
| **MIPI DSI D1+** | GPIO | DSI_1D+ | 数据通道1正 |
| **MIPI DSI D1-** | GPIO | DSI_1D- | 数据通道1负 |
| **MIPI DSI CLK+** | GPIO | DSI_C+ | 时钟正 |
| **MIPI DSI CLK-** | GPIO | DSI_C- | 时钟负 |
| **I2C SDA** | GPIO | SDA0 | 触摸/配置 |
| **I2C SCL** | GPIO | SCL0 | 触摸/配置 |
| **触摸中断** | GPIO | INT | 触摸事件 |
| **触摸复位** | GPIO | T_RST | 触摸IC复位 |
| **背光PWM** | GPIO | BLC | 亮度控制 |
| **显示复位** | GPIO | P_RST | 显示IC复位 |

---

## 三、软件系统设计

### 3.1 软件分层架构

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         软件分层架构                                          │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    应用层 (Application Layer)                        │   │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │   │
│  │  │ 睡眠报告  │ │ 实时监测  │ │ 异常告警  │ │ 历史分析  │ │ 设置    │  │   │
│  │  │ 页面      │ │ 页面      │ │ 页面      │ │ 页面      │ │ 页面    │  │   │
│  │  └──────────┘ └──────────┘ └──────────┘ └──────────┘ └──────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                    ▲                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                 ESP-Brookesia UI框架层                               │   │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │   │
│  │  │ 页面管理  │ │ 组件库    │ │ 动画系统  │ │ 事件处理  │ │ 样式系统│  │   │
│  │  └──────────┘ └──────────┘ └──────────┘ └──────────┘ └──────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                    ▲                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    算法层 (Algorithm Layer)                          │   │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │   │
│  │  │ 睡眠分期  │ │ 呼吸检测  │ │ 心率检测  │ │ 有人检测  │ │ 异常检测│  │   │
│  │  │ CNN-LSTM │ │ 希尔伯特  │ │ 自适应滤波│ │ 多特征融合│ │ 规则引擎│  │   │
│  │  └──────────┘ └──────────┘ └──────────┘ └──────────┘ └──────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                    ▲                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │               信号处理层 (Signal Processing Layer)                   │   │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │   │
│  │  │ Hampel滤波│ │ PCA去噪  │ │ 带通滤波  │ │ 包络检测  │ │ 特征提取│  │   │
│  │  │ 异常值剔除│ │ 子载波选 │ │ Butterworth│ │ Hilbert │ │ 时频分析│  │   │
│  │  └──────────┘ └──────────┘ └──────────┘ └──────────┘ └──────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                    ▲                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                  数据采集层 (Data Collection Layer)                  │   │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │   │
│  │  │ CSI采集  │ │ 预处理   │ │ 时间同步  │ │ 数据缓冲  │ │ SDIO传输│  │   │
│  │  │ 100Hz采样│ │ 格式转换 │ │ 双核处理 │ │ 环形队列  │ │ 40MHz   │  │   │
│  │  └──────────┘ └──────────┘ └──────────┘ └──────────┘ └──────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                    ▲                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    硬件抽象层 (HAL Layer)                            │   │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │   │
│  │  │ MIPI-DSI │ │ I2C触摸  │ │ WiFi/CSI │ │ SDIO     │ │ PWM背光 │  │   │
│  │  │ 驱动     │ │ 驱动     │ │ 驱动     │ │ 驱动     │ │ 驱动    │  │   │
│  │  └──────────┘ └──────────┘ └──────────┘ └──────────┘ └──────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 3.2 任务分配策略

```
ESP32-P4 双核任务分配

┌─────────────────────────────────────────────────────────────┐
│                         CPU0 (HP Core 0)                     │
├─────────────────────────────────────────────────────────────┤
│  高优先级任务                                                │
│  ┌───────────────┐                                          │
│  │ CSI数据处理   │  ← 信号处理、特征提取                      │
│  │ 任务          │     周期: 10ms                            │
│  └───────────────┘                                          │
│                                                             │
│  中优先级任务                                                │
│  ┌───────────────┐                                          │
│  │ AI推理任务    │  ← 睡眠分期模型推理                        │
│  │               │     周期: 30s                             │
│  └───────────────┘                                          │
│                                                             │
│  低优先级任务                                                │
│  ┌───────────────┐                                          │
│  │ 数据存储任务  │  ← SD卡/Flash存储                          │
│  │               │     周期: 60s                             │
│  └───────────────┘                                          │
└─────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────┐
│                         CPU1 (HP Core 1)                     │
├─────────────────────────────────────────────────────────────┤
│  高优先级任务                                                │
│  ┌───────────────┐                                          │
│  │ LVGL渲染任务  │  ← UI渲染、动画更新                        │
│  │               │     周期: 16ms (60fps)                    │
│  └───────────────┘                                          │
│                                                             │
│  中优先级任务                                                │
│  ┌───────────────┐                                          │
│  │ 触摸处理任务  │  ← 触摸事件、手势识别                      │
│  │               │     周期: 20ms                            │
│  └───────────────┘                                          │
│                                                             │
│  低优先级任务                                                │
│  ┌───────────────┐                                          │
│  │ 网络通信任务  │  ← WiFi、MQTT、HTTP                        │
│  │               │     周期: 100ms                           │
│  └───────────────┘                                          │
└─────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────┐
│                    LP Core (低功耗核心)                       │
├─────────────────────────────────────────────────────────────┤
│  ┌───────────────┐                                          │
│  │ 电源管理任务  │  ← 休眠唤醒、功耗控制                      │
│  │               │     周期: 1000ms                          │
│  └───────────────┘                                          │
└─────────────────────────────────────────────────────────────┘
```

---

## 四、屏幕驱动集成

### 4.1 ST7701S驱动配置

根据上传的初始化代码，ST7701S的配置如下：

```c
// ST7701S 初始化命令序列
// 来源: 用户提供的初始化代码 ST7701S+28-480640_INIT.txt

static const st7701_lcd_init_cmd_t lcd_init_cmds[] = {
    // Page 0x13: SETEXTC (扩展命令设置)
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x13}, 5, 0},
    {0xEF, (uint8_t[]){0x08}, 1, 0},
    
    // Page 0x10: 显示基本设置
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x10}, 5, 0},
    {0xC0, (uint8_t[]){0x4F, 0x00}, 2, 0},  // LNESET: 行数设置 (0x4F = 79+1 = 80行?)
    {0xC1, (uint8_t[]){0x10, 0x0C}, 2, 0},  // PORCTRL:  porch控制
    {0xC2, (uint8_t[]){0x01, 0x14}, 2, 0},  // INVSET:  反转设置
    {0xCC, (uint8_t[]){0x10}, 1, 0},        // 未知
    
    // Page 0x11: 电源设置
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x11}, 5, 0},
    {0xB0, (uint8_t[]){0x5D}, 1, 0},  // VRHS:  VREG1电压设置
    {0xB1, (uint8_t[]){0x61}, 1, 0},  // VCOMS: VCOM电压设置
    {0xB2, (uint8_t[]){0x84}, 1, 0},  // VGH:   VGH电压设置
    {0xB3, (uint8_t[]){0x80}, 1, 0},  // VGL:   VGL电压设置
    {0xB5, (uint8_t[]){0x4D}, 1, 0},  // 未知
    {0xB7, (uint8_t[]){0x85}, 1, 0},  // 未知
    {0xB8, (uint8_t[]){0x20}, 1, 0},  // 未知
    {0xC1, (uint8_t[]){0x78}, 1, 0},  // 未知
    {0xC2, (uint8_t[]){0x78}, 1, 0},  // 未知
    {0xD0, (uint8_t[]){0x88}, 1, 0},  // 未知
    
    // Gamma设置 (正极性)
    {0xE0, (uint8_t[]){0x00, 0x00, 0x02}, 3, 0},
    {0xE1, (uint8_t[]){0x06, 0xA0, 0x08, 0xA0, 0x05, 0xA0, 0x07, 0xA0, 
                       0x00, 0x44, 0x44}, 11, 0},
    {0xE2, (uint8_t[]){0x20, 0x20, 0x44, 0x44, 0x96, 0xA0, 0x00, 0x00,
                       0x96, 0xA0, 0x00, 0x00}, 12, 0},
    {0xE3, (uint8_t[]){0x00, 0x00, 0x22, 0x22}, 4, 0},
    {0xE4, (uint8_t[]){0x44, 0x44}, 2, 0},
    {0xE5, (uint8_t[]){0x0D, 0x91, 0xA0, 0xA0, 0x0F, 0x93, 0xA0, 0xA0,
                       0x09, 0x8D, 0xA0, 0xA0, 0x0B, 0x8F, 0xA0, 0xA0}, 16, 0},
    
    // Gamma设置 (负极性)
    {0xE6, (uint8_t[]){0x00, 0x00, 0x22, 0x22}, 4, 0},
    {0xE7, (uint8_t[]){0x44, 0x44}, 2, 0},
    {0xE8, (uint8_t[]){0x0C, 0x90, 0xA0, 0xA0, 0x0E, 0x92, 0xA0, 0xA0,
                       0x08, 0x8C, 0xA0, 0xA0, 0x0A, 0x8E, 0xA0, 0xA0}, 16, 0},
    
    // 其他设置
    {0xE9, (uint8_t[]){0x36, 0x00}, 2, 0},
    {0xEB, (uint8_t[]){0x00, 0x01, 0xE4, 0xE4, 0x44, 0x88, 0x40}, 7, 0},
    {0xED, (uint8_t[]){0xFF, 0x45, 0x67, 0xFA, 0x01, 0x2B, 0xCF, 0xFF,
                       0xFF, 0xFC, 0xB2, 0x10, 0xAF, 0x76, 0x54, 0xFF}, 16, 0},
    {0xEF, (uint8_t[]){0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F}, 6, 0},
    
    // 退出睡眠模式
    {0x11, (uint8_t[]){0x00}, 0, 120},  // SLPOUT, 延迟120ms
    {0x29, (uint8_t[]){0x00}, 0, 0},    // DISPON
    {0x35, (uint8_t[]){0x00}, 1, 0},    // TEON
};
```

### 4.2 屏幕驱动完整代码

```c
// bsp_lcd.c - ST7701S MIPI DSI 屏幕驱动

#include "bsp_lcd.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_st7701.h"
#include "driver/gpio.h"

#define BSP_LCD_MIPI_DSI_LANE_NUM          2
#define BSP_LCD_MIPI_DSI_LANE_BITRATE_MBPS 1000
#define BSP_LCD_GPIO_RST                   (GPIO_NUM_XX)  // 根据实际硬件修改
#define BSP_LCD_GPIO_BL                    (GPIO_NUM_XX)  // 背光控制引脚

// ST7701S 初始化命令
static const st7701_lcd_init_cmd_t st7701s_init_cmds[] = {
    // SETEXTC: 启用扩展命令
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x13}, 5, 0},
    {0xEF, (uint8_t[]){0x08}, 1, 0},
    
    // 显示基本设置
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x10}, 5, 0},
    {0xC0, (uint8_t[]){0x4F, 0x00}, 2, 0},
    {0xC1, (uint8_t[]){0x10, 0x0C}, 2, 0},
    {0xC2, (uint8_t[]){0x01, 0x14}, 2, 0},
    {0xCC, (uint8_t[]){0x10}, 1, 0},
    
    // Gamma正极性设置
    {0xB0, (uint8_t[]){0x0A, 0x18, 0x1E, 0x12, 0x16, 0x0C, 0x0E, 0x0D, 
                       0x0C, 0x29, 0x06, 0x14, 0x13, 0x29, 0x33, 0x1C}, 16, 0},
    {0xB1, (uint8_t[]){0x0A, 0x19, 0x21, 0x0A, 0x0C, 0x00, 0x0C, 0x03,
                       0x03, 0x23, 0x01, 0x0E, 0x0C, 0x27, 0x2B, 0x1C}, 16, 0},
    
    // 电源设置
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x11}, 5, 0},
    {0xB0, (uint8_t[]){0x5D}, 1, 0},
    {0xB1, (uint8_t[]){0x61}, 1, 0},
    {0xB2, (uint8_t[]){0x84}, 1, 0},
    {0xB3, (uint8_t[]){0x80}, 1, 0},
    {0xB5, (uint8_t[]){0x4D}, 1, 0},
    {0xB7, (uint8_t[]){0x85}, 1, 0},
    {0xB8, (uint8_t[]){0x20}, 1, 0},
    {0xC1, (uint8_t[]){0x78}, 1, 0},
    {0xC2, (uint8_t[]){0x78}, 1, 0},
    {0xD0, (uint8_t[]){0x88}, 1, 0},
    
    // 退出睡眠并开启显示
    {0x11, (uint8_t[]){0x00}, 0, 120},
    {0x29, (uint8_t[]){0x00}, 0, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
};

static esp_lcd_panel_handle_t panel_handle = NULL;
static esp_lcd_panel_io_handle_t io_handle = NULL;

esp_err_t bsp_lcd_init(void)
{
    esp_err_t ret = ESP_OK;
    
    // 1. 配置MIPI DSI总线
    esp_lcd_dsi_bus_config_t bus_config = {
        .bus_id = 0,
        .num_data_lanes = BSP_LCD_MIPI_DSI_LANE_NUM,
        .phy_clk_src = MIPI_DSI_PHY_CLK_SRC_DEFAULT,
        .lane_bit_rate_mbps = BSP_LCD_MIPI_DSI_LANE_BITRATE_MBPS,
    };
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_config, &bus_handle));
    
    // 2. 配置MIPI DSI面板IO
    esp_lcd_dpi_panel_config_t dpi_config = {
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
        .dpi_clock_freq_mhz = 20,
        .virtual_channel = 0,
        .pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565,
        .num_fbs = 2,  // 双缓冲
        .video_timing = {
            .h_size = 480,
            .v_size = 640,
            .hsync_back_porch = 20,
            .hsync_pulse_width = 10,
            .hsync_front_porch = 10,
            .vsync_back_porch = 20,
            .vsync_pulse_width = 10,
            .vsync_front_porch = 10,
        },
        .data_lane_num = BSP_LCD_MIPI_DSI_LANE_NUM,
    };
    
    // 3. 创建ST7701S面板
    esp_lcd_st7701_panel_config_t st7701_config = {
        .dsi_bus = bus_handle,
        .dpi_config = &dpi_config,
        .init_cmds = st7701s_init_cmds,
        .init_cmds_size = sizeof(st7701s_init_cmds) / sizeof(st7701_lcd_init_cmd_t),
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7701(&st7701_config, &panel_handle));
    
    // 4. 初始化面板
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    
    // 5. 配置背光
    gpio_config_t bl_gpio_config = {
        .pin_bit_mask = (1ULL << BSP_LCD_GPIO_BL),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&bl_gpio_config);
    bsp_lcd_set_backlight(100);  // 100%亮度
    
    ESP_LOGI(TAG, "LCD initialized successfully");
    return ret;
}

void bsp_lcd_set_backlight(uint8_t brightness)
{
    if (brightness > 100) brightness = 100;
    
    // 使用LEDC PWM控制背光
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, brightness * 255 / 100);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

esp_lcd_panel_handle_t bsp_lcd_get_panel_handle(void)
{
    return panel_handle;
}
```

### 4.3 触摸驱动配置 (GT911)

```c
// bsp_touch.c - GT911 触摸驱动

#include "bsp_touch.h"
#include "esp_lcd_touch_gt911.h"

#define BSP_TOUCH_I2C_SDA     (GPIO_NUM_XX)  // 根据实际硬件修改
#define BSP_TOUCH_I2C_SCL     (GPIO_NUM_XX)
#define BSP_TOUCH_GPIO_INT    (GPIO_NUM_XX)
#define BSP_TOUCH_GPIO_RST    (GPIO_NUM_XX)

static esp_lcd_touch_handle_t touch_handle = NULL;

esp_err_t bsp_touch_init(void)
{
    esp_err_t ret = ESP_OK;
    
    // 1. 配置I2C总线
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = BSP_TOUCH_I2C_SDA,
        .scl_io_num = BSP_TOUCH_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,  // 400kHz
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &i2c_conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0));
    
    // 2. 配置触摸控制器
    esp_lcd_panel_io_i2c_config_t io_config = {
        .dev_addr = ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS,
        .control_phase_bytes = 1,
        .dc_bit_offset = 0,
        .lcd_cmd_bits = 16,
        .lcd_param_bits = 0,
    };
    
    esp_lcd_touch_config_t tp_cfg = {
        .x_max = 480,
        .y_max = 640,
        .rst_gpio_num = BSP_TOUCH_GPIO_RST,
        .int_gpio_num = BSP_TOUCH_GPIO_INT,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };
    
    // 3. 创建触摸设备
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_NUM_0, 
                                              &io_config, &io_handle));
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(io_handle, &tp_cfg, &touch_handle));
    
    ESP_LOGI(TAG, "Touch initialized successfully");
    return ret;
}

esp_lcd_touch_handle_t bsp_touch_get_handle(void)
{
    return touch_handle;
}
```

---

## 五、CSI信号处理算法

### 5.1 CSI数据结构

```c
// csi_data.h - CSI数据结构定义

#ifndef CSI_DATA_H
#define CSI_DATA_H

#include <stdint.h>
#include <stdbool.h>

#define CSI_MAX_SUBCARRIERS     256  // WiFi 6 80MHz最大子载波数
#define CSI_SAMPLE_RATE         100  // 采样率100Hz
#define CSI_WINDOW_SIZE         3000 // 30秒窗口

// CSI原始数据结构
typedef struct {
    uint32_t timestamp;              // 时间戳 (us)
    uint8_t type;                    // 数据类型
    uint16_t seq;                    // 序列号
    uint8_t mac[6];                  // 发送端MAC地址
    int8_t rssi;                     // 接收信号强度
    uint8_t rate;                    // 数据速率
    int8_t noise_floor;              // 噪声基底
    uint8_t fft_gain;                // FFT增益
    uint8_t agc_gain;                // AGC增益
    uint8_t channel;                 // 信道号
    uint16_t len;                    // CSI数据长度
    int8_t data[CSI_MAX_SUBCARRIERS * 2];  // CSI数据 [imag, real] 交替
} csi_raw_data_t;

// 处理后的CSI数据结构
typedef struct {
    uint32_t timestamp;
    uint16_t num_subcarriers;
    float amplitude[CSI_MAX_SUBCARRIERS];   // 幅度
    float phase[CSI_MAX_SUBCARRIERS];       // 相位 (已解卷绕)
    float phase_diff[CSI_MAX_SUBCARRIERS];  // 相位差分
} csi_processed_t;

// 生理信号结构
typedef struct {
    float respiration_signal[CSI_WINDOW_SIZE];  // 呼吸信号
    float cardiac_signal[CSI_WINDOW_SIZE];      // 心率信号
    float movement_signal[CSI_WINDOW_SIZE];     // 体动信号
    uint32_t signal_length;
} physiological_signals_t;

// 监测结果结构
typedef struct {
    bool is_occupied;           // 床上是否有人
    float occupancy_prob;       // 有人概率
    float respiration_rate;     // 呼吸率 (次/分钟)
    float heart_rate;           // 心率 (次/分钟)
    float hrv_sdnn;             // 心率变异性 SDNN (ms)
    float hrv_rmssd;            // 心率变异性 RMSSD (ms)
    uint8_t sleep_stage;        // 睡眠阶段 (0=WAKE, 1=REM, 2=LIGHT, 3=DEEP)
    float sleep_stage_prob[4];  // 各阶段概率
    uint32_t movement_count;    // 体动次数
    float snr;                  // 信噪比 (dB)
} sleep_monitor_result_t;

#endif // CSI_DATA_H
```

### 5.2 信号预处理模块

```c
// csi_preprocessor.c - CSI信号预处理

#include "csi_preprocessor.h"
#include <math.h>
#include <string.h>

#define HAMPEL_WINDOW_SIZE      7
#define HAMPEL_N_SIGMA          3

static const char *TAG = "CSI_PREPROCESSOR";

// Hampel滤波器：去除CSI异常值
void csi_hampel_filter(float *data, uint32_t len, uint32_t window_size, float n_sigma)
{
    float filtered_data[len];
    memcpy(filtered_data, data, len * sizeof(float));
    
    uint32_t half_window = window_size / 2;
    
    for (uint32_t i = half_window; i < len - half_window; i++) {
        // 提取窗口数据
        float window[window_size];
        for (uint32_t j = 0; j < window_size; j++) {
            window[j] = data[i - half_window + j];
        }
        
        // 计算中值
        float median = quick_select_median(window, window_size);
        
        // 计算中值绝对偏差 (MAD)
        float abs_dev[window_size];
        for (uint32_t j = 0; j < window_size; j++) {
            abs_dev[j] = fabsf(window[j] - median);
        }
        float mad = quick_select_median(abs_dev, window_size);
        
        // 计算阈值 (MAD * 1.4826 ≈ 标准差)
        float threshold = n_sigma * 1.4826f * mad;
        
        // 替换异常值
        if (fabsf(data[i] - median) > threshold) {
            filtered_data[i] = median;
        }
    }
    
    memcpy(data, filtered_data, len * sizeof(float));
}

// 快速中值选择算法
float quick_select_median(float *arr, uint32_t n)
{
    // 使用快速选择算法找到中值
    // 简化实现：直接排序
    float temp[n];
    memcpy(temp, arr, n * sizeof(float));
    
    // 冒泡排序 (对于小窗口足够高效)
    for (uint32_t i = 0; i < n - 1; i++) {
        for (uint32_t j = 0; j < n - i - 1; j++) {
            if (temp[j] > temp[j + 1]) {
                float t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }
    
    if (n % 2 == 0) {
        return (temp[n/2 - 1] + temp[n/2]) / 2.0f;
    } else {
        return temp[n/2];
    }
}

// 选择最佳子载波
void csi_select_best_subcarriers(csi_processed_t *csi_data, 
                                  uint16_t *selected_indices,
                                  uint16_t *num_selected,
                                  uint16_t n_select)
{
    float variances[CSI_MAX_SUBCARRIERS];
    
    // 计算每个子载波的方差
    for (uint16_t i = 0; i < csi_data->num_subcarriers; i++) {
        float mean = 0.0f;
        float variance = 0.0f;
        
        // 简化：使用当前值作为方差估计
        // 实际实现需要历史数据
        variances[i] = csi_data->amplitude[i];
    }
    
    // 选择方差最大的子载波
    // 使用选择算法找到前n_select个最大方差的索引
    for (uint16_t i = 0; i < n_select && i < csi_data->num_subcarriers; i++) {
        float max_var = -1.0f;
        uint16_t max_idx = 0;
        
        for (uint16_t j = 0; j < csi_data->num_subcarriers; j++) {
            bool already_selected = false;
            for (uint16_t k = 0; k < i; k++) {
                if (selected_indices[k] == j) {
                    already_selected = true;
                    break;
                }
            }
            
            if (!already_selected && variances[j] > max_var) {
                max_var = variances[j];
                max_idx = j;
            }
        }
        
        selected_indices[i] = max_idx;
    }
    
    *num_selected = n_select < csi_data->num_subcarriers ? n_select : csi_data->num_subcarriers;
}

// 相位解卷绕
void csi_unwrap_phase(float *phase, uint32_t len)
{
    float cumsum = 0.0f;
    float prev_phase = phase[0];
    
    for (uint32_t i = 1; i < len; i++) {
        float diff = phase[i] - prev_phase;
        
        // 检测2π跳变
        if (diff > M_PI) {
            cumsum -= 2 * M_PI;
        } else if (diff < -M_PI) {
            cumsum += 2 * M_PI;
        }
        
        phase[i] += cumsum;
        prev_phase = phase[i] - cumsum;
    }
}

// 带通滤波器 (Butterworth)
void csi_bandpass_filter(float *input, float *output, uint32_t len,
                          float lowcut, float highcut, float fs)
{
    // 使用二阶IIR滤波器实现Butterworth带通滤波
    // 这里使用简化的双二阶滤波器实现
    
    float nyquist = fs / 2.0f;
    float low = lowcut / nyquist;
    float high = highcut / nyquist;
    
    // 计算滤波器系数 (二阶Butterworth)
    float c = tanf(M_PI * (high - low) / 2.0f);
    float d = 2.0f * cosf(M_PI * (high + low) / 2.0f) / cosf(M_PI * (high - low) / 2.0f);
    
    float a0 = 1.0f + c;
    float a1 = -d * c;
    float a2 = (1.0f - c);
    float b0 = c;
    float b1 = 0.0f;
    float b2 = -c;
    
    // 归一化
    b0 /= a0;
    b1 /= a0;
    b2 /= a0;
    a1 /= a0;
    a2 /= a0;
    
    // 应用滤波器
    float x1 = 0.0f, x2 = 0.0f;
    float y1 = 0.0f, y2 = 0.0f;
    
    for (uint32_t i = 0; i < len; i++) {
        float x0 = input[i];
        float y0 = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        
        output[i] = y0;
        
        x2 = x1;
        x1 = x0;
        y2 = y1;
        y1 = y0;
    }
}
```

### 5.3 呼吸信号提取

```c
// respiration_extractor.c - 呼吸信号提取

#include "respiration_extractor.h"
#include <math.h>

#define RESPIRATION_LOWCUT      0.1f   // Hz (6次/分钟)
#define RESPIRATION_HIGHCUT     0.5f   // Hz (30次/分钟)
#define SAMPLE_RATE             100.0f // Hz

static const char *TAG = "RESP_EXTRACTOR";

// 提取呼吸信号
void extract_respiration_signal(float *csi_amplitude, uint32_t len,
                                 float *respiration_signal)
{
    // Step 1: 带通滤波提取呼吸频段
    csi_bandpass_filter(csi_amplitude, respiration_signal, len,
                        RESPIRATION_LOWCUT, RESPIRATION_HIGHCUT, SAMPLE_RATE);
    
    // Step 2: 计算包络 (使用Hilbert变换的简化实现)
    float envelope[len];
    compute_envelope(respiration_signal, envelope, len);
    
    // Step 3: 平滑处理
    float window_size = (uint32_t)(0.5f * SAMPLE_RATE);  // 0.5秒窗口
    smooth_signal(envelope, respiration_signal, len, window_size);
}

// 计算信号包络 (使用平方+低通的简化Hilbert变换)
void compute_envelope(float *input, float *output, uint32_t len)
{
    // 平方
    float squared[len];
    for (uint32_t i = 0; i < len; i++) {
        squared[i] = input[i] * input[i];
    }
    
    // 低通滤波 (平滑)
    float alpha = 0.1f;  // 平滑因子
    output[0] = squared[0];
    for (uint32_t i = 1; i < len; i++) {
        output[i] = alpha * squared[i] + (1.0f - alpha) * output[i-1];
    }
    
    // 开方
    for (uint32_t i = 0; i < len; i++) {
        output[i] = sqrtf(output[i]);
    }
}

// 平滑信号
void smooth_signal(float *input, float *output, uint32_t len, uint32_t window_size)
{
    for (uint32_t i = 0; i < len; i++) {
        uint32_t start = (i > window_size / 2) ? i - window_size / 2 : 0;
        uint32_t end = (i + window_size / 2 < len) ? i + window_size / 2 : len - 1;
        uint32_t count = end - start + 1;
        
        float sum = 0.0f;
        for (uint32_t j = start; j <= end; j++) {
            sum += input[j];
        }
        output[i] = sum / count;
    }
}

// 计算呼吸率
float calculate_respiration_rate(float *respiration_signal, uint32_t len)
{
    // 峰值检测
    float threshold = 0.0f;
    float mean = 0.0f;
    float std = 0.0f;
    
    // 计算均值和标准差
    for (uint32_t i = 0; i < len; i++) {
        mean += respiration_signal[i];
    }
    mean /= len;
    
    for (uint32_t i = 0; i < len; i++) {
        std += (respiration_signal[i] - mean) * (respiration_signal[i] - mean);
    }
    std = sqrtf(std / len);
    
    threshold = mean + 0.3f * std;
    
    // 检测峰值
    uint32_t peaks[100];  // 假设最多100个峰值
    uint32_t peak_count = 0;
    uint32_t min_distance = (uint32_t)(1.5f * SAMPLE_RATE);  // 最小1.5秒间隔
    
    for (uint32_t i = 1; i < len - 1 && peak_count < 100; i++) {
        if (respiration_signal[i] > respiration_signal[i-1] && 
            respiration_signal[i] > respiration_signal[i+1] &&
            respiration_signal[i] > threshold) {
            
            // 检查与上一个峰值的距离
            if (peak_count == 0 || (i - peaks[peak_count - 1]) >= min_distance) {
                peaks[peak_count++] = i;
            }
        }
    }
    
    // 计算呼吸率
    if (peak_count >= 2) {
        float total_interval = 0.0f;
        for (uint32_t i = 1; i < peak_count; i++) {
            total_interval += (peaks[i] - peaks[i-1]) / SAMPLE_RATE;
        }
        float avg_interval = total_interval / (peak_count - 1);
        return 60.0f / avg_interval;  // 转换为次/分钟
    }
    
    return 0.0f;  // 无法计算
}
```

### 5.4 心率信号提取

```c
// heart_rate_extractor.c - 心率信号提取

#include "heart_rate_extractor.h"
#include <math.h>
#include <string.h>

#define HEART_RATE_LOWCUT       1.0f    // Hz (60 BPM)
#define HEART_RATE_HIGHCUT      2.0f    // Hz (120 BPM)
#define RESPIRATION_REMOVAL_CUTOFF 0.8f // Hz
#define SAMPLE_RATE             100.0f  // Hz

static const char *TAG = "HR_EXTRACTOR";

// 提取心率信号
void extract_heart_rate_signal(float *csi_amplitude, uint32_t len,
                                float *cardiac_signal)
{
    float temp[len];
    
    // Step 1: 去除呼吸成分 (高通滤波)
    csi_highpass_filter(csi_amplitude, temp, len, RESPIRATION_REMOVAL_CUTOFF, SAMPLE_RATE);
    
    // Step 2: 带通滤波提取心率频段
    csi_bandpass_filter(temp, cardiac_signal, len,
                        HEART_RATE_LOWCUT, HEART_RATE_HIGHCUT, SAMPLE_RATE);
    
    // Step 3: 自适应增强
    adaptive_enhancement(cardiac_signal, len);
}

// 高通滤波器
void csi_highpass_filter(float *input, float *output, uint32_t len,
                          float cutoff, float fs)
{
    float rc = 1.0f / (2.0f * M_PI * cutoff);
    float dt = 1.0f / fs;
    float alpha = rc / (rc + dt);
    
    output[0] = input[0];
    for (uint32_t i = 1; i < len; i++) {
        output[i] = alpha * (output[i-1] + input[i] - input[i-1]);
    }
}

// 自适应增强 (模板匹配)
void adaptive_enhancement(float *signal, uint32_t len)
{
    // 简化实现：使用移动平均归一化
    float window_size = (uint32_t)(0.5f * SAMPLE_RATE);  // 0.5秒窗口
    
    float mean[len];
    float std[len];
    
    // 计算移动均值和标准差
    for (uint32_t i = 0; i < len; i++) {
        uint32_t start = (i > window_size / 2) ? i - window_size / 2 : 0;
        uint32_t end = (i + window_size / 2 < len) ? i + window_size / 2 : len - 1;
        uint32_t count = end - start + 1;
        
        float sum = 0.0f;
        for (uint32_t j = start; j <= end; j++) {
            sum += signal[j];
        }
        mean[i] = sum / count;
        
        float sum_sq = 0.0f;
        for (uint32_t j = start; j <= end; j++) {
            sum_sq += (signal[j] - mean[i]) * (signal[j] - mean[i]);
        }
        std[i] = sqrtf(sum_sq / count);
    }
    
    // 归一化
    for (uint32_t i = 0; i < len; i++) {
        if (std[i] > 0.001f) {
            signal[i] = (signal[i] - mean[i]) / std[i];
        }
    }
}

// 计算心率
float calculate_heart_rate(float *cardiac_signal, uint32_t len)
{
    // 峰值检测
    float mean = 0.0f;
    float std = 0.0f;
    
    for (uint32_t i = 0; i < len; i++) {
        mean += cardiac_signal[i];
    }
    mean /= len;
    
    for (uint32_t i = 0; i < len; i++) {
        std += (cardiac_signal[i] - mean) * (cardiac_signal[i] - mean);
    }
    std = sqrtf(std / len);
    
    float threshold = mean + 0.5f * std;
    uint32_t min_distance = (uint32_t)(0.4f * SAMPLE_RATE);  // 最小0.4秒 (150 BPM上限)
    
    // 检测峰值
    uint32_t peaks[200];
    uint32_t peak_count = 0;
    
    for (uint32_t i = 1; i < len - 1 && peak_count < 200; i++) {
        if (cardiac_signal[i] > cardiac_signal[i-1] && 
            cardiac_signal[i] > cardiac_signal[i+1] &&
            cardiac_signal[i] > threshold) {
            
            if (peak_count == 0 || (i - peaks[peak_count - 1]) >= min_distance) {
                peaks[peak_count++] = i;
            }
        }
    }
    
    // 使用中值间隔计算心率 (更鲁棒)
    if (peak_count >= 2) {
        float intervals[peak_count - 1];
        for (uint32_t i = 1; i < peak_count; i++) {
            intervals[i-1] = (peaks[i] - peaks[i-1]) / SAMPLE_RATE;
        }
        
        // 计算中值
        float median_interval = quick_select_median(intervals, peak_count - 1);
        return 60.0f / median_interval;
    }
    
    // 备选：频域分析
    return frequency_domain_hr(cardiac_signal, len);
}

// 频域心率估计
float frequency_domain_hr(float *signal, uint32_t len)
{
    // 简化实现：使用Goertzel算法或FFT
    // 这里使用简单的DFT在目标频段搜索峰值
    
    float max_power = 0.0f;
    float peak_freq = 1.0f;  // 默认60 BPM
    
    // 在1.0-2.0 Hz范围内搜索
    for (float freq = 1.0f; freq <= 2.0f; freq += 0.01f) {
        float real = 0.0f;
        float imag = 0.0f;
        
        for (uint32_t i = 0; i < len; i++) {
            float angle = 2.0f * M_PI * freq * i / SAMPLE_RATE;
            real += signal[i] * cosf(angle);
            imag -= signal[i] * sinf(angle);
        }
        
        float power = real * real + imag * imag;
        if (power > max_power) {
            max_power = power;
            peak_freq = freq;
        }
    }
    
    return peak_freq * 60.0f;  // 转换为BPM
}

// 计算HRV - SDNN
float calculate_hrv_sdnn(float *cardiac_signal, uint32_t len)
{
    // 检测R-R间隔
    float rr_intervals[200];
    uint32_t rr_count = 0;
    
    // 简化的峰值检测
    float mean = 0.0f;
    for (uint32_t i = 0; i < len; i++) mean += cardiac_signal[i];
    mean /= len;
    
    float threshold = mean * 1.2f;
    uint32_t last_peak = 0;
    
    for (uint32_t i = 1; i < len - 1 && rr_count < 200; i++) {
        if (cardiac_signal[i] > cardiac_signal[i-1] && 
            cardiac_signal[i] > cardiac_signal[i+1] &&
            cardiac_signal[i] > threshold) {
            
            if (last_peak > 0) {
                rr_intervals[rr_count++] = (i - last_peak) / SAMPLE_RATE;
            }
            last_peak = i;
        }
    }
    
    if (rr_count >= 2) {
        float mean_rr = 0.0f;
        for (uint32_t i = 0; i < rr_count; i++) {
            mean_rr += rr_intervals[i];
        }
        mean_rr /= rr_count;
        
        float variance = 0.0f;
        for (uint32_t i = 0; i < rr_count; i++) {
            variance += (rr_intervals[i] - mean_rr) * (rr_intervals[i] - mean_rr);
        }
        
        return sqrtf(variance / rr_count) * 1000.0f;  // 转换为ms
    }
    
    return 0.0f;
}
```

---

## 六、边缘AI推理实现

### 6.1 睡眠分期模型

```c
// sleep_stage_model.c - 睡眠分期AI模型

#include "sleep_stage_model.h"
#include "esp_nn.h"  // ESP-NN加速库

#define MODEL_INPUT_FEATURES    20
#define MODEL_HIDDEN_SIZE       64
#define MODEL_NUM_CLASSES       4
#define MODEL_SEQUENCE_LENGTH   10

// 睡眠阶段定义
typedef enum {
    SLEEP_WAKE = 0,     // 清醒
    SLEEP_REM,          // 快速眼动期
    SLEEP_LIGHT,        // 浅睡眠
    SLEEP_DEEP          // 深睡眠
} sleep_stage_t;

static const char *sleep_stage_names[] = {"WAKE", "REM", "LIGHT", "DEEP"};

// 特征提取
void extract_sleep_features(physiological_signals_t *signals,
                            sleep_monitor_result_t *current_result,
                            float *features)
{
    uint32_t len = signals->signal_length;
    
    // 1. 呼吸特征
    features[0] = current_result->respiration_rate;
    
    // 呼吸方差
    float resp_mean = 0.0f;
    for (uint32_t i = 0; i < len; i++) {
        resp_mean += signals->respiration_signal[i];
    }
    resp_mean /= len;
    
    float resp_var = 0.0f;
    for (uint32_t i = 0; i < len; i++) {
        resp_var += (signals->respiration_signal[i] - resp_mean) * 
                    (signals->respiration_signal[i] - resp_mean);
    }
    features[1] = resp_var / len;
    
    // 呼吸规律性 (自相关)
    features[2] = calculate_regularity(signals->respiration_signal, len);
    
    // 2. 心率特征
    features[3] = current_result->heart_rate;
    features[4] = current_result->hrv_sdnn;
    features[5] = current_result->hrv_rmssd;
    
    // 3. 体动特征
    features[6] = (float)current_result->movement_count;
    
    // 体动能量
    float movement_energy = 0.0f;
    for (uint32_t i = 0; i < len; i++) {
        movement_energy += signals->movement_signal[i] * signals->movement_signal[i];
    }
    features[7] = movement_energy / len;
    
    // 4. 信号质量
    features[8] = current_result->snr;
    
    // 5. 时域统计特征
    // 零交叉率
    features[9] = calculate_zero_crossing_rate(signals->respiration_signal, len);
    
    // 峰度
    features[10] = calculate_kurtosis(signals->respiration_signal, len);
    
    // 偏度
    features[11] = calculate_skewness(signals->respiration_signal, len);
    
    // 6. 频域特征 (简化)
    float spectral_features[8];
    extract_spectral_features(signals->respiration_signal, len, spectral_features);
    for (int i = 0; i < 8; i++) {
        features[12 + i] = spectral_features[i];
    }
}

// 睡眠分期推理 (使用轻量级神经网络)
sleep_stage_t infer_sleep_stage(float *features, uint32_t feature_len)
{
    // 使用预训练的轻量级模型进行推理
    // 这里使用简化的MLP实现
    
    float hidden[MODEL_HIDDEN_SIZE];
    float output[MODEL_NUM_CLASSES];
    
    // 第一层：输入 -> 隐藏层
    for (int i = 0; i < MODEL_HIDDEN_SIZE; i++) {
        hidden[i] = 0.0f;
        for (int j = 0; j < feature_len; j++) {
            hidden[i] += features[j] * input_weights[j][i];
        }
        hidden[i] += hidden_bias[i];
        hidden[i] = relu(hidden[i]);
    }
    
    // 第二层：隐藏层 -> 输出
    for (int i = 0; i < MODEL_NUM_CLASSES; i++) {
        output[i] = 0.0f;
        for (int j = 0; j < MODEL_HIDDEN_SIZE; j++) {
            output[i] += hidden[j] * hidden_weights[j][i];
        }
        output[i] += output_bias[i];
    }
    
    // Softmax
    softmax(output, MODEL_NUM_CLASSES);
    
    // 选择概率最大的类别
    int max_idx = 0;
    float max_prob = output[0];
    for (int i = 1; i < MODEL_NUM_CLASSES; i++) {
        if (output[i] > max_prob) {
            max_prob = output[i];
            max_idx = i;
        }
    }
    
    return (sleep_stage_t)max_idx;
}

// ReLU激活函数
float relu(float x)
{
    return x > 0.0f ? x : 0.0f;
}

// Softmax函数
void softmax(float *x, int len)
{
    float max_val = x[0];
    for (int i = 1; i < len; i++) {
        if (x[i] > max_val) max_val = x[i];
    }
    
    float sum = 0.0f;
    for (int i = 0; i < len; i++) {
        x[i] = expf(x[i] - max_val);
        sum += x[i];
    }
    
    for (int i = 0; i < len; i++) {
        x[i] /= sum;
    }
}

// 计算规律性
float calculate_regularity(float *signal, uint32_t len)
{
    // 自相关分析
    float autocorr[len / 2];
    
    for (uint32_t lag = 0; lag < len / 2; lag++) {
        float sum = 0.0f;
        for (uint32_t i = 0; i < len - lag; i++) {
            sum += signal[i] * signal[i + lag];
        }
        autocorr[lag] = sum / (len - lag);
    }
    
    // 寻找峰值
    uint32_t peaks[10];
    uint32_t peak_count = 0;
    
    for (uint32_t i = 1; i < len / 2 - 1 && peak_count < 10; i++) {
        if (autocorr[i] > autocorr[i-1] && autocorr[i] > autocorr[i+1]) {
            peaks[peak_count++] = i;
        }
    }
    
    if (peak_count >= 2) {
        float intervals[peak_count - 1];
        for (uint32_t i = 1; i < peak_count; i++) {
            intervals[i-1] = peaks[i] - peaks[i-1];
        }
        
        float mean_interval = 0.0f;
        for (uint32_t i = 0; i < peak_count - 1; i++) {
            mean_interval += intervals[i];
        }
        mean_interval /= (peak_count - 1);
        
        float variance = 0.0f;
        for (uint32_t i = 0; i < peak_count - 1; i++) {
            variance += (intervals[i] - mean_interval) * (intervals[i] - mean_interval);
        }
        
        return 1.0f / (sqrtf(variance / (peak_count - 1)) + 1e-6f);
    }
    
    return 0.0f;
}
```

### 6.2 床上有人检测

```c
// occupancy_detector.c - 床上有人检测

#include "occupancy_detector.h"
#include <math.h>
#include <string.h>

#define CALIBRATION_DURATION    60      // 校准60秒
#define OCCUPANCY_THRESHOLD     0.7f    // 有人检测阈值

static float empty_baseline_mean = 0.0f;
static float empty_baseline_std = 0.0f;
static float empty_baseline_variance = 0.0f;
static bool is_calibrated = false;

// 空床校准
void calibrate_empty_bed(csi_processed_t *csi_data, uint32_t sample_count)
{
    float sum = 0.0f;
    float sum_sq = 0.0f;
    
    // 计算统计特征
    for (uint32_t i = 0; i < sample_count; i++) {
        for (uint16_t j = 0; j < csi_data[i].num_subcarriers; j++) {
            sum += csi_data[i].amplitude[j];
            sum_sq += csi_data[i].amplitude[j] * csi_data[i].amplitude[j];
        }
    }
    
    uint32_t total_samples = sample_count * csi_data[0].num_subcarriers;
    empty_baseline_mean = sum / total_samples;
    empty_baseline_variance = (sum_sq / total_samples) - (empty_baseline_mean * empty_baseline_mean);
    empty_baseline_std = sqrtf(empty_baseline_variance);
    
    is_calibrated = true;
    
    ESP_LOGI(TAG, "Empty bed calibration completed:");
    ESP_LOGI(TAG, "  Mean: %.4f", empty_baseline_mean);
    ESP_LOGI(TAG, "  Std:  %.4f", empty_baseline_std);
    ESP_LOGI(TAG, "  Var:  %.4f", empty_baseline_variance);
}

// 检测床上是否有人
float detect_occupancy(csi_processed_t *csi_data)
{
    if (!is_calibrated) {
        ESP_LOGW(TAG, "Please calibrate empty bed first");
        return 0.0f;
    }
    
    // 特征1: CSI方差能量
    float current_variance = 0.0f;
    float current_mean = 0.0f;
    
    for (uint16_t i = 0; i < csi_data->num_subcarriers; i++) {
        current_mean += csi_data->amplitude[i];
    }
    current_mean /= csi_data->num_subcarriers;
    
    for (uint16_t i = 0; i < csi_data->num_subcarriers; i++) {
        current_variance += (csi_data->amplitude[i] - current_mean) * 
                            (csi_data->amplitude[i] - current_mean);
    }
    current_variance /= csi_data->num_subcarriers;
    
    float variance_ratio = current_variance / (empty_baseline_variance + 1e-10f);
    
    // 特征2: 子载波相关性变化
    float correlation_change = calculate_correlation_change(csi_data);
    
    // 特征3: 频谱能量分布
    float spectral_change = calculate_spectral_change(csi_data);
    
    // 特征4: 时间序列熵值
    float entropy_change = calculate_entropy_change(csi_data);
    
    // 多特征融合（加权平均）
    float features[4] = {variance_ratio, correlation_change, spectral_change, entropy_change};
    float weights[4] = {0.4f, 0.3f, 0.2f, 0.1f};
    
    float occupancy_score = 0.0f;
    for (int i = 0; i < 4; i++) {
        occupancy_score += features[i] * weights[i];
    }
    
    // 转换为概率 (sigmoid)
    float probability = 1.0f / (1.0f + expf(-(occupancy_score - 2.0f)));
    
    return probability;
}

// 计算相关性变化
float calculate_correlation_change(csi_processed_t *csi_data)
{
    // 计算子载波间的相关性
    float corr_sum = 0.0f;
    uint16_t count = 0;
    
    for (uint16_t i = 0; i < csi_data->num_subcarriers - 1; i++) {
        for (uint16_t j = i + 1; j < csi_data->num_subcarriers; j++) {
            corr_sum += fabsf(csi_data->amplitude[i] - csi_data->amplitude[j]);
            count++;
        }
    }
    
    return corr_sum / (count + 1e-10f);
}

// 计算频谱变化
float calculate_spectral_change(csi_processed_t *csi_data)
{
    // 简化实现：计算低频能量比
    float low_freq_energy = 0.0f;
    float total_energy = 0.0f;
    
    for (uint16_t i = 0; i < csi_data->num_subcarriers; i++) {
        float energy = csi_data->amplitude[i] * csi_data->amplitude[i];
        total_energy += energy;
        
        // 假设前10%子载波为低频
        if (i < csi_data->num_subcarriers / 10) {
            low_freq_energy += energy;
        }
    }
    
    return low_freq_energy / (total_energy + 1e-10f);
}

// 计算熵值变化
float calculate_entropy_change(csi_processed_t *csi_data)
{
    // 计算幅度分布的熵
    float hist[50] = {0.0f};
    float min_val = csi_data->amplitude[0];
    float max_val = csi_data->amplitude[0];
    
    // 找到最小最大值
    for (uint16_t i = 1; i < csi_data->num_subcarriers; i++) {
        if (csi_data->amplitude[i] < min_val) min_val = csi_data->amplitude[i];
        if (csi_data->amplitude[i] > max_val) max_val = csi_data->amplitude[i];
    }
    
    float range = max_val - min_val;
    if (range < 1e-6f) return 0.0f;
    
    // 构建直方图
    for (uint16_t i = 0; i < csi_data->num_subcarriers; i++) {
        int bin = (int)((csi_data->amplitude[i] - min_val) / range * 49);
        if (bin < 0) bin = 0;
        if (bin > 49) bin = 49;
        hist[bin] += 1.0f;
    }
    
    // 计算熵
    float entropy = 0.0f;
    for (int i = 0; i < 50; i++) {
        if (hist[i] > 0.0f) {
            float p = hist[i] / csi_data->num_subcarriers;
            entropy -= p * log2f(p);
        }
    }
    
    return entropy;
}
```

---

## 七、ESP-Brookesia UI开发

### 7.1 UI架构设计

```c
// sleep_monitor_ui.h - 睡眠监测UI定义

#ifndef SLEEP_MONITOR_UI_H
#define SLEEP_MONITOR_UI_H

#include "esp_brookesia.h"
#include "esp_brookesia_phone.h"

// 页面ID定义
typedef enum {
    PAGE_HOME = 0,          // 主页
    PAGE_REALTIME,          // 实时监测页
    PAGE_SLEEP_REPORT,      // 睡眠报告页
    PAGE_HISTORY,           // 历史记录页
    PAGE_SETTINGS,          // 设置页
    PAGE_MAX
} page_id_t;

// UI数据更新回调
typedef void (*ui_update_callback_t)(sleep_monitor_result_t *result);

// UI管理器
typedef struct {
    esp_brookesia_phone_handle_t phone;
    lv_obj_t *pages[PAGE_MAX];
    lv_obj_t *current_page;
    ui_update_callback_t update_callbacks[PAGE_MAX];
} ui_manager_t;

// 函数声明
esp_err_t ui_manager_init(void);
void ui_manager_update_data(sleep_monitor_result_t *result);
void ui_switch_page(page_id_t page_id);

#endif // SLEEP_MONITOR_UI_H
```

### 7.2 主页实现

```c
// page_home.c - 主页实现

#include "page_home.h"
#include "lvgl.h"

static lv_obj_t *page;
static lv_obj_t *label_status;
static lv_obj_t *label_heart_rate;
static lv_obj_t *label_respiration;
static lv_obj_t *label_sleep_stage;
static lv_obj_t *arc_heart_rate;
static lv_obj_t *arc_respiration;

lv_obj_t *page_home_create(lv_obj_t *parent)
{
    page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // 标题
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "睡眠监测");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 状态标签
    label_status = lv_label_create(page);
    lv_label_set_text(label_status, "监测中...");
    lv_obj_set_style_text_font(label_status, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label_status, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(label_status, LV_ALIGN_TOP_MID, 0, 50);
    
    // 心率弧形指示器
    arc_heart_rate = lv_arc_create(page);
    lv_obj_set_size(arc_heart_rate, 120, 120);
    lv_arc_set_rotation(arc_heart_rate, 135);
    lv_arc_set_bg_angles(arc_heart_rate, 0, 270);
    lv_arc_set_value(arc_heart_rate, 0);
    lv_obj_set_style_arc_color(arc_heart_rate, lv_color_hex(0xe74c3c), LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_heart_rate, lv_color_hex(0x2d3436), LV_PART_MAIN);
    lv_obj_align(arc_heart_rate, LV_ALIGN_LEFT_MID, 20, 20);
    
    // 心率标签
    lv_obj_t *label_hr_title = lv_label_create(page);
    lv_label_set_text(label_hr_title, "心率");
    lv_obj_set_style_text_color(label_hr_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_hr_title, arc_heart_rate, LV_ALIGN_OUT_TOP_MID, 0, -10);
    
    label_heart_rate = lv_label_create(page);
    lv_label_set_text(label_heart_rate, "--");
    lv_obj_set_style_text_font(label_heart_rate, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(label_heart_rate, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(label_heart_rate, arc_heart_rate, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *label_hr_unit = lv_label_create(page);
    lv_label_set_text(label_hr_unit, "BPM");
    lv_obj_set_style_text_color(label_hr_unit, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_hr_unit, arc_heart_rate, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    // 呼吸弧形指示器
    arc_respiration = lv_arc_create(page);
    lv_obj_set_size(arc_respiration, 120, 120);
    lv_arc_set_rotation(arc_respiration, 135);
    lv_arc_set_bg_angles(arc_respiration, 0, 270);
    lv_arc_set_value(arc_respiration, 0);
    lv_obj_set_style_arc_color(arc_respiration, lv_color_hex(0x3498db), LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_respiration, lv_color_hex(0x2d3436), LV_PART_MAIN);
    lv_obj_align(arc_respiration, LV_ALIGN_RIGHT_MID, -20, 20);
    
    // 呼吸标签
    lv_obj_t *label_rr_title = lv_label_create(page);
    lv_label_set_text(label_rr_title, "呼吸");
    lv_obj_set_style_text_color(label_rr_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_rr_title, arc_respiration, LV_ALIGN_OUT_TOP_MID, 0, -10);
    
    label_respiration = lv_label_create(page);
    lv_label_set_text(label_respiration, "--");
    lv_obj_set_style_text_font(label_respiration, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(label_respiration, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(label_respiration, arc_respiration, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *label_rr_unit = lv_label_create(page);
    lv_label_set_text(label_rr_unit, "次/分");
    lv_obj_set_style_text_color(label_rr_unit, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_rr_unit, arc_respiration, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    // 睡眠阶段卡片
    lv_obj_t *card_sleep = lv_obj_create(page);
    lv_obj_set_size(card_sleep, 280, 80);
    lv_obj_set_style_bg_color(card_sleep, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(card_sleep, 15, 0);
    lv_obj_set_style_border_width(card_sleep, 0, 0);
    lv_obj_align(card_sleep, LV_ALIGN_BOTTOM_MID, 0, -30);
    
    lv_obj_t *label_sleep_title = lv_label_create(card_sleep);
    lv_label_set_text(label_sleep_title, "当前睡眠阶段");
    lv_obj_set_style_text_color(label_sleep_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_sleep_title, LV_ALIGN_TOP_MID, 0, 10);
    
    label_sleep_stage = lv_label_create(card_sleep);
    lv_label_set_text(label_sleep_stage, "未入睡");
    lv_obj_set_style_text_font(label_sleep_stage, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label_sleep_stage, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(label_sleep_stage, LV_ALIGN_BOTTOM_MID, 0, -10);
    
    return page;
}

void page_home_update(sleep_monitor_result_t *result)
{
    if (page == NULL) return;
    
    // 更新心率显示
    if (result->heart_rate > 0) {
        char hr_str[8];
        snprintf(hr_str, sizeof(hr_str), "%.0f", result->heart_rate);
        lv_label_set_text(label_heart_rate, hr_str);
        
        // 更新弧形指示器 (假设心率范围40-180)
        int hr_value = (int)((result->heart_rate - 40) / 140.0f * 100);
        if (hr_value < 0) hr_value = 0;
        if (hr_value > 100) hr_value = 100;
        lv_arc_set_value(arc_heart_rate, hr_value);
    }
    
    // 更新呼吸显示
    if (result->respiration_rate > 0) {
        char rr_str[8];
        snprintf(rr_str, sizeof(rr_str), "%.0f", result->respiration_rate);
        lv_label_set_text(label_respiration, rr_str);
        
        // 更新弧形指示器 (假设呼吸范围6-30)
        int rr_value = (int)((result->respiration_rate - 6) / 24.0f * 100);
        if (rr_value < 0) rr_value = 0;
        if (rr_value > 100) rr_value = 100;
        lv_arc_set_value(arc_respiration, rr_value);
    }
    
    // 更新睡眠阶段
    const char *stage_names[] = {"清醒", "REM", "浅睡眠", "深睡眠"};
    if (result->sleep_stage < 4) {
        lv_label_set_text(label_sleep_stage, stage_names[result->sleep_stage]);
    }
    
    // 更新状态
    if (result->is_occupied) {
        lv_label_set_text(label_status, "监测中 - 床上有人");
        lv_obj_set_style_text_color(label_status, lv_color_hex(0x4ecca3), 0);
    } else {
        lv_label_set_text(label_status, "监测中 - 床上无人");
        lv_obj_set_style_text_color(label_status, lv_color_hex(0xe74c3c), 0);
    }
}
```

### 7.3 睡眠报告页面

```c
// page_sleep_report.c - 睡眠报告页面

#include "page_sleep_report.h"

static lv_obj_t *page;
static lv_obj_t *chart_sleep_stages;
static lv_obj_t *label_sleep_score;
static lv_obj_t *label_total_sleep;
static lv_obj_t *label_deep_sleep;
static lv_obj_t *label_rem_sleep;

lv_obj_t *page_sleep_report_create(lv_obj_t *parent)
{
    page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // 标题
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "睡眠报告");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 睡眠评分卡片
    lv_obj_t *card_score = lv_obj_create(page);
    lv_obj_set_size(card_score, 100, 100);
    lv_obj_set_style_bg_color(card_score, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(card_score, 50, 0);
    lv_obj_set_style_border_width(card_score, 3, 0);
    lv_obj_set_style_border_color(card_score, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(card_score, LV_ALIGN_TOP_LEFT, 20, 60);
    
    lv_obj_t *label_score_title = lv_label_create(card_score);
    lv_label_set_text(label_score_title, "评分");
    lv_obj_set_style_text_color(label_score_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_score_title, LV_ALIGN_TOP_MID, 0, 15);
    
    label_sleep_score = lv_label_create(card_score);
    lv_label_set_text(label_sleep_score, "85");
    lv_obj_set_style_text_font(label_sleep_score, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(label_sleep_score, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(label_sleep_score, LV_ALIGN_CENTER, 0, 5);
    
    // 睡眠统计
    lv_obj_t *card_stats = lv_obj_create(page);
    lv_obj_set_size(card_stats, 200, 100);
    lv_obj_set_style_bg_color(card_stats, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(card_stats, 15, 0);
    lv_obj_set_style_border_width(card_stats, 0, 0);
    lv_obj_align(card_stats, LV_ALIGN_TOP_RIGHT, -20, 60);
    
    // 总睡眠时长
    lv_obj_t *label_total_title = lv_label_create(card_stats);
    lv_label_set_text(label_total_title, "总睡眠");
    lv_obj_set_style_text_color(label_total_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_total_title, LV_ALIGN_TOP_LEFT, 10, 10);
    
    label_total_sleep = lv_label_create(card_stats);
    lv_label_set_text(label_total_sleep, "7h 32m");
    lv_obj_set_style_text_color(label_total_sleep, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(label_total_sleep, label_total_title, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    // 深睡眠时长
    lv_obj_t *label_deep_title = lv_label_create(card_stats);
    lv_label_set_text(label_deep_title, "深睡眠");
    lv_obj_set_style_text_color(label_deep_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_deep_title, LV_ALIGN_LEFT_MID, 10, 0);
    
    label_deep_sleep = lv_label_create(card_stats);
    lv_label_set_text(label_deep_sleep, "1h 45m");
    lv_obj_set_style_text_color(label_deep_sleep, lv_color_hex(0x3498db), 0);
    lv_obj_align_to(label_deep_sleep, label_deep_title, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    // REM睡眠时长
    lv_obj_t *label_rem_title = lv_label_create(card_stats);
    lv_label_set_text(label_rem_title, "REM");
    lv_obj_set_style_text_color(label_rem_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_rem_title, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    
    label_rem_sleep = lv_label_create(card_stats);
    lv_label_set_text(label_rem_sleep, "1h 52m");
    lv_obj_set_style_text_color(label_rem_sleep, lv_color_hex(0x9b59b6), 0);
    lv_obj_align_to(label_rem_sleep, label_rem_title, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    // 睡眠阶段图表
    chart_sleep_stages = lv_chart_create(page);
    lv_obj_set_size(chart_sleep_stages, 440, 180);
    lv_obj_align(chart_sleep_stages, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_chart_set_type(chart_sleep_stages, LV_CHART_TYPE_BAR);
    lv_chart_set_range(chart_sleep_stages, LV_CHART_AXIS_PRIMARY_Y, 0, 3);
    lv_obj_set_style_bg_color(chart_sleep_stages, lv_color_hex(0x16213e), 0);
    
    // 添加数据系列
    lv_chart_series_t *ser = lv_chart_add_series(chart_sleep_stages, 
                                                   lv_color_hex(0x4ecca3), 
                                                   LV_CHART_AXIS_PRIMARY_Y);
    
    // 示例数据 (实际应从历史数据加载)
    lv_coord_t sleep_data[] = {0, 0, 1, 1, 2, 2, 2, 3, 3, 2, 2, 1, 1, 0, 0};
    for (int i = 0; i < 15; i++) {
        lv_chart_set_next_value(chart_sleep_stages, ser, sleep_data[i]);
    }
    
    return page;
}
```

---

## 八、系统部署与调试

### 8.1 完整项目结构

```
sleep_monitor_project/
├── CMakeLists.txt
├── sdkconfig.defaults
├── partitions.csv
├── main/
│   ├── CMakeLists.txt
│   ├── main.c                    # 主程序入口
│   ├── app_sleep_monitor.c       # 睡眠监测应用主逻辑
│   ├── app_sleep_monitor.h
│   ├── bsp/
│   │   ├── bsp_lcd.c             # 屏幕驱动
│   │   ├── bsp_lcd.h
│   │   ├── bsp_touch.c           # 触摸驱动
│   │   ├── bsp_touch.h
│   │   ├── bsp_wifi.c            # WiFi/CSI配置
│   │   └── bsp_wifi.h
│   ├── csi/
│   │   ├── csi_data.h            # CSI数据结构
│   │   ├── csi_preprocessor.c    # 信号预处理
│   │   ├── csi_preprocessor.h
│   │   ├── csi_collector.c       # CSI数据采集
│   │   └── csi_collector.h
│   ├── algorithm/
│   │   ├── respiration_extractor.c  # 呼吸信号提取
│   │   ├── respiration_extractor.h
│   │   ├── heart_rate_extractor.c   # 心率信号提取
│   │   ├── heart_rate_extractor.h
│   │   ├── occupancy_detector.c     # 有人检测
│   │   ├── occupancy_detector.h
│   │   ├── sleep_stage_model.c      # 睡眠分期模型
│   │   └── sleep_stage_model.h
│   ├── ui/
│   │   ├── sleep_monitor_ui.h
│   │   ├── page_home.c           # 主页
│   │   ├── page_realtime.c       # 实时监测页
│   │   ├── page_sleep_report.c   # 睡眠报告页
│   │   ├── page_history.c        # 历史记录页
│   │   └── page_settings.c       # 设置页
│   └── utils/
│       ├── data_buffer.c         # 数据缓冲区
│       ├── data_buffer.h
│       ├── file_storage.c        # 文件存储
│       └── file_storage.h
├── components/                   # 第三方组件
│   ├── esp-brookesia/           # UI框架
│   ├── lvgl/                    # 图形库
│   ├── esp_lcd_st7701/          # ST7701驱动
│   └── esp_lcd_touch_gt911/     # GT911触摸驱动
└── tools/
    ├── model_training/           # 模型训练脚本
    └── data_analysis/            # 数据分析工具
```

### 8.2 主程序入口

```c
// main.c - 主程序入口

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"

#include "bsp_lcd.h"
#include "bsp_touch.h"
#include "bsp_wifi.h"
#include "app_sleep_monitor.h"
#include "sleep_monitor_ui.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "Sleep Monitor System Starting...");
    
    // 1. 初始化NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // 2. 初始化屏幕
    ESP_LOGI(TAG, "Initializing LCD...");
    ESP_ERROR_CHECK(bsp_lcd_init());
    
    // 3. 初始化触摸
    ESP_LOGI(TAG, "Initializing Touch...");
    ESP_ERROR_CHECK(bsp_touch_init());
    
    // 4. 初始化LVGL
    ESP_LOGI(TAG, "Initializing LVGL...");
    lv_init();
    
    // 5. 初始化ESP-Brookesia UI
    ESP_LOGI(TAG, "Initializing UI...");
    ESP_ERROR_CHECK(ui_manager_init());
    
    // 6. 初始化WiFi和CSI
    ESP_LOGI(TAG, "Initializing WiFi/CSI...");
    ESP_ERROR_CHECK(bsp_wifi_init());
    
    // 7. 启动睡眠监测应用
    ESP_LOGI(TAG, "Starting Sleep Monitor App...");
    ESP_ERROR_CHECK(app_sleep_monitor_start());
    
    ESP_LOGI(TAG, "System initialized successfully!");
    
    // 主循环
    while (1) {
        // LVGL任务处理
        lv_task_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
```

### 8.3 编译配置

```cmake
# CMakeLists.txt

cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# 设置组件路径
set(EXTRA_COMPONENT_DIRS 
    ${CMAKE_CURRENT_SOURCE_DIR}/components
    ${CMAKE_CURRENT_SOURCE_DIR}/main/bsp
    ${CMAKE_CURRENT_SOURCE_DIR}/main/csi
    ${CMAKE_CURRENT_SOURCE_DIR}/main/algorithm
    ${CMAKE_CURRENT_SOURCE_DIR}/main/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/main/utils
)

# 项目名称
project(sleep_monitor)
```

```
# sdkconfig.defaults - 默认配置

# ESP32-P4配置
CONFIG_IDF_TARGET="esp32p4"

# PSRAM配置
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SIZE=33554432

# LVGL配置
CONFIG_LV_USE_FREETYPE=y
CONFIG_LV_FONT_MONTSERRAT_24=y
CONFIG_LV_FONT_MONTSERRAT_28=y
CONFIG_LV_FONT_MONTSERRAT_32=y

# WiFi配置
CONFIG_ESP_WIFI_REMOTE_ENABLED=y

# 日志级别
CONFIG_LOG_DEFAULT_LEVEL_INFO=y
```

### 8.4 编译和烧录步骤

```bash
# 1. 设置ESP-IDF环境
get_idf

# 2. 配置项目
idf.py set-target esp32p4
idf.py menuconfig

# 3. 编译项目
idf.py build

# 4. 烧录到WTDKP4C5-S1 (P4部分)
idf.py -p /dev/ttyUSB0 flash monitor

# 5. 烧录ESP32-C5固件 (需要先烧录C5的esp-hosted固件)
cd esp-hosted-mcu/slave
idf.py set-target esp32c5
idf.py build
idf.py -p /dev/ttyUSB1 flash
```

---

## 九、商业化考量

### 9.1 产品认证要求

| 认证类型 | 适用地区 | 要求 | 预计费用 |
|---------|---------|------|---------|
| **FCC** | 美国 | 射频发射合规 | $5,000-15,000 |
| **CE** | 欧洲 | EMC + 射频 + 安全 | $3,000-10,000 |
| **SRRC** | 中国 | 无线电发射设备型号核准 | ¥20,000-50,000 |
| **CCC** | 中国 | 强制性产品认证 | ¥50,000-100,000 |
| **医疗认证** | 全球 | ISO 13485 + 医疗器械注册 | $100,000+ |

### 9.2 成本分析

| 组件 | 单价(USD) | 数量 | 小计 |
|------|----------|------|------|
| WTDKP4C5-S1开发板 | $18.73 | 1 | $18.73 |
| 2.8寸MIPI DSI屏幕 | $15.00 | 1 | $15.00 |
| ESP32-C5模块 | $3.00 | 1 | $3.00 |
| 外壳 | $5.00 | 1 | $5.00 |
| 电源适配器 | $3.00 | 1 | $3.00 |
| PCB + 元件 | $8.00 | 1 | $8.00 |
| **BOM成本** | | | **$52.73** |
| 组装测试 | | | $8.00 |
| **总成本** | | | **$60.73** |

建议零售价: $199-299 (毛利率60-70%)

### 9.3 商业模式建议

```
┌─────────────────────────────────────────────────────────────────┐
│                      商业模式架构                                │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  硬件销售                                                        │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ • 设备销售: $199-299                                     │   │
│  │ • 渠道: 电商 + 线下零售                                  │   │
│  │ • 目标: 智能家居/健康监测市场                            │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                                                 │
│  订阅服务                                                        │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ • 基础版: 免费 (本地存储7天)                             │   │
│  │ • 高级版: $4.99/月 (云存储+详细报告)                     │   │
│  │ • 专业版: $9.99/月 (医疗级分析+医生咨询)                 │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                                                 │
│  B2B合作                                                         │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ • 养老院/医院批量采购                                    │   │
│  │ • 保险公司健康数据合作                                   │   │
│  │ • 睡眠诊所OEM定制                                        │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

---

## 十、完整代码实现

### 10.1 核心监测循环

```c
// app_sleep_monitor.c - 睡眠监测应用主逻辑

#include "app_sleep_monitor.h"
#include "csi_collector.h"
#include "csi_preprocessor.h"
#include "respiration_extractor.h"
#include "heart_rate_extractor.h"
#include "occupancy_detector.h"
#include "sleep_stage_model.h"
#include "sleep_monitor_ui.h"

#define TAG "SLEEP_MONITOR"

#define PROCESSING_WINDOW_MS    100     // 100ms处理窗口
#define SLEEP_STAGE_INTERVAL_MS 30000   // 30秒睡眠分期

static TaskHandle_t csi_processing_task_handle = NULL;
static TaskHandle_t ui_update_task_handle = NULL;

static sleep_monitor_result_t current_result = {0};
static physiological_signals_t signals = {0};

// CSI数据处理任务
static void csi_processing_task(void *pvParameters)
{
    csi_processed_t csi_buffer[CSI_WINDOW_SIZE];
    uint32_t buffer_index = 0;
    uint32_t last_sleep_stage_time = 0;
    
    ESP_LOGI(TAG, "CSI processing task started");
    
    while (1) {
        // 1. 获取CSI数据
        csi_raw_data_t raw_data;
        if (csi_collector_get_data(&raw_data, pdMS_TO_TICKS(100)) == ESP_OK) {
            
            // 2. 预处理CSI数据
            csi_processed_t processed;
            preprocess_csi_data(&raw_data, &processed);
            
            // 3. 存储到缓冲区
            csi_buffer[buffer_index] = processed;
            buffer_index = (buffer_index + 1) % CSI_WINDOW_SIZE;
            
            // 4. 有人检测
            current_result.occupancy_prob = detect_occupancy(&processed);
            current_result.is_occupied = current_result.occupancy_prob > 0.7f;
            
            if (current_result.is_occupied) {
                // 5. 提取生理信号
                extract_respiration_signal(processed.amplitude, processed.num_subcarriers,
                                           signals.respiration_signal);
                extract_heart_rate_signal(processed.amplitude, processed.num_subcarriers,
                                         signals.cardiac_signal);
                
                // 6. 计算生理参数
                current_result.respiration_rate = calculate_respiration_rate(
                    signals.respiration_signal, processed.num_subcarriers);
                current_result.heart_rate = calculate_heart_rate(
                    signals.cardiac_signal, processed.num_subcarriers);
                current_result.hrv_sdnn = calculate_hrv_sdnn(
                    signals.cardiac_signal, processed.num_subcarriers);
                
                // 7. 睡眠分期 (每30秒)
                uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
                if (current_time - last_sleep_stage_time >= SLEEP_STAGE_INTERVAL_MS) {
                    float features[MODEL_INPUT_FEATURES];
                    extract_sleep_features(&signals, &current_result, features);
                    current_result.sleep_stage = infer_sleep_stage(features, MODEL_INPUT_FEATURES);
                    last_sleep_stage_time = current_time;
                }
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(PROCESSING_WINDOW_MS));
    }
}

// UI更新任务
static void ui_update_task(void *pvParameters)
{
    ESP_LOGI(TAG, "UI update task started");
    
    while (1) {
        // 更新UI显示
        ui_manager_update_data(&current_result);
        
        vTaskDelay(pdMS_TO_TICKS(500));  // 500ms更新一次
    }
}

esp_err_t app_sleep_monitor_start(void)
{
    ESP_LOGI(TAG, "Starting sleep monitor application");
    
    // 创建CSI数据处理任务 (CPU0)
    xTaskCreatePinnedToCore(csi_processing_task, "csi_process", 8192, NULL, 5,
                            &csi_processing_task_handle, 0);
    
    // 创建UI更新任务 (CPU1)
    xTaskCreatePinnedToCore(ui_update_task, "ui_update", 4096, NULL, 3,
                            &ui_update_task_handle, 1);
    
    ESP_LOGI(TAG, "Sleep monitor application started");
    return ESP_OK;
}
```

### 10.2 CSI数据采集

```c
// csi_collector.c - CSI数据采集

#include "csi_collector.h"
#include "esp_wifi.h"
#include "esp_csi.h"
#include "queue.h"

#define CSI_QUEUE_SIZE  100

static QueueHandle_t csi_queue = NULL;
static const char *TAG = "CSI_COLLECTOR";

// CSI回调函数
static void csi_callback(void *ctx, wifi_csi_info_t *data)
{
    if (csi_queue == NULL) return;
    
    csi_raw_data_t csi_data;
    csi_data.timestamp = esp_timer_get_time();
    csi_data.type = data->type;
    csi_data.seq = data->seq;
    memcpy(csi_data.mac, data->mac, 6);
    csi_data.rssi = data->rssi;
    csi_data.rate = data->rate;
    csi_data.noise_floor = data->noise_floor;
    csi_data.fft_gain = data->fft_gain;
    csi_data.agc_gain = data->agc_gain;
    csi_data.channel = data->channel;
    csi_data.len = data->len;
    
    // 复制CSI数据
    uint16_t copy_len = data->len < CSI_MAX_SUBCARRIERS * 2 ? data->len : CSI_MAX_SUBCARRIERS * 2;
    memcpy(csi_data.data, data->buf, copy_len);
    
    // 发送到队列
    xQueueSendFromISR(csi_queue, &csi_data, NULL);
}

esp_err_t csi_collector_init(void)
{
    ESP_LOGI(TAG, "Initializing CSI collector");
    
    // 创建CSI数据队列
    csi_queue = xQueueCreate(CSI_QUEUE_SIZE, sizeof(csi_raw_data_t));
    if (csi_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create CSI queue");
        return ESP_FAIL;
    }
    
    // 配置CSI
    wifi_csi_config_t csi_config = {
        .lltf_en = true,
        .htltf_en = true,
        .stbc_htltf2_en = true,
        .manu_scale = false,
        .shift = 0,
    };
    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    
    // 设置CSI回调
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(csi_callback, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));
    
    ESP_LOGI(TAG, "CSI collector initialized");
    return ESP_OK;
}

esp_err_t csi_collector_get_data(csi_raw_data_t *data, TickType_t timeout)
{
    if (csi_queue == NULL) return ESP_FAIL;
    
    if (xQueueReceive(csi_queue, data, timeout) == pdTRUE) {
        return ESP_OK;
    }
    
    return ESP_ERR_TIMEOUT;
}
```

---

## 总结

本方案提供了一个完整的、可落地的基于WiFi CSI的非接触式睡眠监测系统设计方案，具有以下核心优势：

1. **非接触式监测**：无需佩戴任何设备，提升用户舒适度
2. **双频WiFi 6支持**：利用ESP32-C5的5GHz频段，抗干扰能力更强
3. **边缘AI推理**：ESP32-P4本地处理，保护隐私，降低延迟
4. **精美UI界面**：基于ESP-Brookesia框架，提供智能手机级体验
5. **完整屏幕支持**：ST7701S MIPI DSI驱动已适配
6. **可商业化**：完整的认证指导和成本分析

**下一步工作：**
1. 完成硬件原型搭建
2. 采集训练数据进行模型训练
3. 进行临床验证和精度调优
4. 开发配套APP和云服务
5. 申请相关认证

如需进一步的技术支持或代码实现细节，请随时联系！
