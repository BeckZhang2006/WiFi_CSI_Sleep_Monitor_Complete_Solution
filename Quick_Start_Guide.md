# WiFi CSI睡眠监测系统快速入门指南

## 一、环境准备

### 1.1 硬件清单

| 序号 | 设备 | 数量 | 备注 |
|------|------|------|------|
| 1 | WTDKP4C5-S1开发板 | 1 | 主控板 |
| 2 | ESP32-C5开发板 | 1 | CSI发送端 |
| 3 | 2.8寸MIPI DSI屏幕 (ST7701S) | 1 | 显示+触摸 |
| 4 | USB Type-C线 | 2 | 供电+调试 |
| 5 | 杜邦线 | 若干 | 连接用 |
| 6 | 12V电源适配器 | 1 | 开发板供电 |

### 1.2 软件环境

```bash
# 1. 安装ESP-IDF v5.5
mkdir -p ~/esp
cd ~/esp
git clone -b v5.5 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32p4,esp32c5
. ./export.sh

# 2. 验证安装
idf.py --version
# 应显示: ESP-IDF v5.5
```

### 1.3 获取项目代码

```bash
# 创建项目目录
mkdir -p ~/projects/sleep_monitor
cd ~/projects/sleep_monitor

# 克隆参考项目
git clone https://github.com/wireless-tag-com/WTDKP4C5-S1.git reference

# 克隆esp-csi库
git clone https://github.com/espressif/esp-csi.git

# 克隆esp-hosted-mcu (用于C5)
git clone https://github.com/espressif/esp-hosted-mcu.git
```

---

## 二、硬件连接

### 2.1 屏幕连接

```
WTDKP4C5-S1 MIPI-DSI接口 (15Pin FPC)
┌─────────────────────────────────────┐
│  引脚  │  信号      │  说明         │
├─────────────────────────────────────┤
│  1-2   │  VCC       │  3.3V供电     │
│  3-4   │  SDA0/SCL0 │  I2C触摸      │
│  5-6   │  DSI_1D+/- │  数据通道1    │
│  7-8   │  DSI_C+/-  │  时钟通道     │
│  9-10  │  DSI_3D+/- │  数据通道3    │
│  11-12 │  DSI_0D+/- │  数据通道0    │
│  13-14 │  DSI_2D+/- │  数据通道2    │
│  15    │  GND       │  地线         │
└─────────────────────────────────────┘
```

### 2.2 CSI收发部署

```
卧室部署示意图
┌─────────────────────────────────────────────┐
│                                             │
│     ┌─────────────┐                         │
│     │  WTDKP4C5   │◄────WiFi CSI────►      │
│     │  (RX接收端)  │    5GHz 80MHz         │
│     │  床头柜A    │                        │
│     └─────────────┘                        │
│            │                                │
│            │ MIPI DSI                       │
│            ▼                                │
│     ┌─────────────┐                        │
│     │   显示屏    │                        │
│     └─────────────┘                        │
│                                             │
│  ═══════════════════════════════════════   │
│              床                             │
│  ═══════════════════════════════════════   │
│                                             │
│     ┌─────────────┐                        │
│     │  ESP32-C5   │                        │
│     │  (TX发送端)  │                        │
│     │  床头柜B    │                        │
│     └─────────────┘                        │
│                                             │
│  部署参数:                                   │
│  - 收发距离: 1.5-2.5m                       │
│  - 安装高度: 0.5-1.0m                       │
│  - 频段: 5GHz优先 (信道36-64)               │
└─────────────────────────────────────────────┘
```

---

## 三、项目配置

### 3.1 创建项目结构

```bash
cd ~/projects/sleep_monitor
mkdir -p sleep_monitor_project/{main,components,tools}
cd sleep_monitor_project

# 创建基本文件
touch CMakeLists.txt sdkconfig.defaults partitions.csv
mkdir -p main/{bsp,csi,algorithm,ui,utils}
```

### 3.2 配置CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

set(EXTRA_COMPONENT_DIRS 
    ${CMAKE_CURRENT_SOURCE_DIR}/components
)

project(sleep_monitor)
```

### 3.3 配置sdkconfig.defaults

```
# 目标芯片
CONFIG_IDF_TARGET="esp32p4"

# PSRAM配置
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SIZE=33554432

# LVGL配置
CONFIG_LV_USE_FREETYPE=y
CONFIG_LV_FONT_MONTSERRAT_14=y
CONFIG_LV_FONT_MONTSERRAT_16=y
CONFIG_LV_FONT_MONTSERRAT_18=y
CONFIG_LV_FONT_MONTSERRAT_20=y
CONFIG_LV_FONT_MONTSERRAT_22=y
CONFIG_LV_FONT_MONTSERRAT_24=y
CONFIG_LV_FONT_MONTSERRAT_28=y
CONFIG_LV_FONT_MONTSERRAT_32=y

# WiFi配置
CONFIG_ESP_WIFI_REMOTE_ENABLED=y

# 日志级别
CONFIG_LOG_DEFAULT_LEVEL_INFO=y

# 堆栈大小
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

### 3.4 配置partitions.csv

```
# Name,   Type, SubType, Offset,  Size, Flags
nvs,      data, nvs,     0x9000,  0x6000,
phy_init, data, phy,     0xf000,  0x1000,
factory,  app,  factory, 0x10000, 0x400000,
storage,  data, spiffs,  0x410000,0xBF0000,
```

---

## 四、核心代码实现

### 4.1 屏幕驱动配置 (main/bsp/bsp_lcd.c)

```c
#include "bsp_lcd.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_st7701.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

static const char *TAG = "BSP_LCD";

// MIPI DSI配置
#define BSP_LCD_MIPI_DSI_LANE_NUM          2
#define BSP_LCD_MIPI_DSI_LANE_BITRATE_MBPS 1000
#define BSP_LCD_GPIO_RST                   GPIO_NUM_51
#define BSP_LCD_GPIO_BL                    GPIO_NUM_26

// ST7701S初始化命令序列 (480x640)
static const st7701_lcd_init_cmd_t st7701s_init_cmds[] = {
    // SETEXTC
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x13}, 5, 0},
    {0xEF, (uint8_t[]){0x08}, 1, 0},
    
    // 显示设置
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x10}, 5, 0},
    {0xC0, (uint8_t[]){0x4F, 0x00}, 2, 0},
    {0xC1, (uint8_t[]){0x10, 0x0C}, 2, 0},
    {0xC2, (uint8_t[]){0x01, 0x14}, 2, 0},
    {0xCC, (uint8_t[]){0x10}, 1, 0},
    
    // Gamma设置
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
    
    // 退出睡眠
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x00}, 5, 0},
    {0x11, (uint8_t[]){0x00}, 0, 120},
    {0x29, (uint8_t[]){0x00}, 0, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
};

static esp_lcd_panel_handle_t panel_handle = NULL;
static esp_lcd_dsi_bus_handle_t bus_handle = NULL;

esp_err_t bsp_lcd_init(void)
{
    esp_err_t ret = ESP_OK;
    
    ESP_LOGI(TAG, "Initializing LCD...");
    
    // 1. 配置MIPI DSI总线
    esp_lcd_dsi_bus_config_t bus_config = {
        .bus_id = 0,
        .num_data_lanes = BSP_LCD_MIPI_DSI_LANE_NUM,
        .phy_clk_src = MIPI_DSI_PHY_CLK_SRC_DEFAULT,
        .lane_bit_rate_mbps = BSP_LCD_MIPI_DSI_LANE_BITRATE_MBPS,
    };
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_config, &bus_handle));
    
    // 2. 配置DPI面板
    esp_lcd_dpi_panel_config_t dpi_config = {
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
        .dpi_clock_freq_mhz = 20,
        .virtual_channel = 0,
        .pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565,
        .num_fbs = 2,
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
    
    // 5. 配置背光PWM
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));
    
    ledc_channel_config_t ledc_channel = {
        .gpio_num = BSP_LCD_GPIO_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
    
    // 设置初始亮度
    bsp_lcd_set_brightness(100);
    
    ESP_LOGI(TAG, "LCD initialized successfully");
    return ret;
}

void bsp_lcd_set_brightness(uint8_t brightness)
{
    if (brightness > 100) brightness = 100;
    uint32_t duty = brightness * 255 / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

esp_lcd_panel_handle_t bsp_lcd_get_panel_handle(void)
{
    return panel_handle;
}
```

### 4.2 触摸驱动 (main/bsp/bsp_touch.c)

```c
#include "bsp_touch.h"
#include "esp_lcd_touch_gt911.h"
#include "driver/i2c.h"

static const char *TAG = "BSP_TOUCH";

#define BSP_TOUCH_I2C_SDA     GPIO_NUM_6
#define BSP_TOUCH_I2C_SCL     GPIO_NUM_7
#define BSP_TOUCH_GPIO_INT    GPIO_NUM_8
#define BSP_TOUCH_GPIO_RST    GPIO_NUM_9

static esp_lcd_touch_handle_t touch_handle = NULL;
static esp_lcd_panel_io_handle_t io_handle = NULL;

esp_err_t bsp_touch_init(void)
{
    esp_err_t ret = ESP_OK;
    
    ESP_LOGI(TAG, "Initializing touch...");
    
    // 1. 配置I2C总线
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = BSP_TOUCH_I2C_SDA,
        .scl_io_num = BSP_TOUCH_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,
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

### 4.3 WiFi/CSI配置 (main/bsp/bsp_wifi.c)

```c
#include "bsp_wifi.h"
#include "esp_wifi.h"
#include "esp_csi.h"
#include "esp_event.h"
#include "esp_netif.h"

static const char *TAG = "BSP_WIFI";

// CSI回调函数
static void csi_callback(void *ctx, wifi_csi_info_t *data)
{
    // 处理CSI数据
    ESP_LOGD(TAG, "CSI received: len=%d, rssi=%d", data->len, data->rssi);
    
    // 将数据发送到处理队列
    // TODO: 实现数据队列
}

esp_err_t bsp_wifi_init(void)
{
    esp_err_t ret = ESP_OK;
    
    ESP_LOGI(TAG, "Initializing WiFi...");
    
    // 1. 初始化网络栈
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // 2. 初始化WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    // 3. 配置CSI
    wifi_csi_config_t csi_config = {
        .lltf_en = true,
        .htltf_en = true,
        .stbc_htltf2_en = true,
        .manu_scale = false,
        .shift = 0,
    };
    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(csi_callback, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));
    
    // 4. 配置WiFi模式
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    
    // 5. 配置5GHz频段 (信道36)
    ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT80));
    ESP_ERROR_CHECK(esp_wifi_set_channel(36, WIFI_SECOND_CHAN_BELOW));
    
    // 6. 启动WiFi
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "WiFi initialized successfully");
    return ret;
}

esp_err_t bsp_wifi_connect(const char *ssid, const char *password)
{
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "",
            .password = "",
        },
    };
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));
    
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_connect());
    
    ESP_LOGI(TAG, "Connecting to %s...", ssid);
    return ESP_OK;
}
```

---

## 五、编译和烧录

### 5.1 编译项目

```bash
cd ~/projects/sleep_monitor/sleep_monitor_project

# 设置目标芯片
idf.py set-target esp32p4

# 配置项目
idf.py menuconfig

# 编译
idf.py build
```

### 5.2 烧录固件

```bash
# 查找串口
ls /dev/ttyUSB*

# 烧录到WTDKP4C5-S1
idf.py -p /dev/ttyUSB0 flash

# 查看日志
idf.py -p /dev/ttyUSB0 monitor
```

### 5.3 烧录ESP32-C5固件

```bash
cd ~/projects/sleep_monitor/esp-hosted-mcu/slave

# 设置目标
idf.py set-target esp32c5

# 配置
idf.py menuconfig
# 选择: Component config -> Wi-Fi Remote -> Slave target -> esp32c5

# 编译
idf.py build

# 烧录 (使用C5的调试串口)
idf.py -p /dev/ttyUSB1 flash
```

---

## 六、调试技巧

### 6.1 常见问题

| 问题 | 可能原因 | 解决方案 |
|------|---------|---------|
| 屏幕不显示 | 初始化命令错误 | 检查ST7701S初始化序列 |
| 触摸无响应 | I2C地址错误 | 确认GT911地址0x5D或0x14 |
| CSI数据异常 | 频段配置错误 | 确认5GHz信道配置 |
| WiFi连接失败 | 认证方式不匹配 | 检查WPA2/WPA3配置 |
| 内存不足 | PSRAM未启用 | 检查sdkconfig PSRAM配置 |

### 6.2 日志级别设置

```c
// 在menuconfig中设置
// Component config -> Log output -> Default log verbosity

// 或在代码中动态设置
esp_log_level_set("BSP_LCD", ESP_LOG_DEBUG);
esp_log_level_set("CSI", ESP_LOG_VERBOSE);
```

### 6.3 性能监控

```c
// 查看内存使用情况
ESP_LOGI(TAG, "Free heap: %d bytes", esp_get_free_heap_size());
ESP_LOGI(TAG, "Free PSRAM: %d bytes", esp_get_free_psram_size());

// 查看任务堆栈使用情况
TaskStatus_t *task_stats = malloc(uxTaskGetNumberOfTasks() * sizeof(TaskStatus_t));
uxTaskGetSystemState(task_stats, uxTaskGetNumberOfTasks(), NULL);
// 分析task_stats...
free(task_stats);
```

---

## 七、下一步

完成基础搭建后，继续实现：

1. **CSI信号处理算法** - 参考完整方案文档第五章
2. **UI界面开发** - 使用ESP-Brookesia框架
3. **边缘AI模型** - 部署睡眠分期模型
4. **数据存储** - 实现本地和云端存储
5. **手机APP** - 开发配套应用程序

祝开发顺利！
