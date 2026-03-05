/**
 * @file bsp_lcd.c
 * @brief LCD Display Driver Implementation for ST7701S MIPI DSI
 */

#include "bsp_lcd.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_st7701.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"

static const char *TAG = "BSP_LCD";

// MIPI DSI Configuration
#define BSP_LCD_MIPI_DSI_LANE_NUM          2
#define BSP_LCD_MIPI_DSI_LANE_BITRATE_MBPS 1000
#define BSP_LCD_GPIO_RST                   GPIO_NUM_51
#define BSP_LCD_GPIO_BL                    GPIO_NUM_26

// ST7701S Initialization Commands (480x640)
static const st7701_lcd_init_cmd_t st7701s_init_cmds[] = {
    // SETEXTC: Enable extension commands
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x13}, 5, 0},
    {0xEF, (uint8_t[]){0x08}, 1, 0},
    
    // Display basic settings
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x10}, 5, 0},
    {0xC0, (uint8_t[]){0x4F, 0x00}, 2, 0},  // Line setting
    {0xC1, (uint8_t[]){0x10, 0x0C}, 2, 0},  // Porch control
    {0xC2, (uint8_t[]){0x01, 0x14}, 2, 0},  // Inversion setting
    {0xCC, (uint8_t[]){0x10}, 1, 0},
    
    // Gamma positive polarity
    {0xB0, (uint8_t[]){0x0A, 0x18, 0x1E, 0x12, 0x16, 0x0C, 0x0E, 0x0D, 
                       0x0C, 0x29, 0x06, 0x14, 0x13, 0x29, 0x33, 0x1C}, 16, 0},
    {0xB1, (uint8_t[]){0x0A, 0x19, 0x21, 0x0A, 0x0C, 0x00, 0x0C, 0x03,
                       0x03, 0x23, 0x01, 0x0E, 0x0C, 0x27, 0x2B, 0x1C}, 16, 0},
    
    // Power settings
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
    
    // Exit sleep and display on
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x00}, 5, 0},
    {0x11, (uint8_t[]){0x00}, 0, 120},  // Sleep out, 120ms delay
    {0x29, (uint8_t[]){0x00}, 0, 0},    // Display on
    {0x35, (uint8_t[]){0x00}, 1, 0},    // Tearing effect on
};

static esp_lcd_panel_handle_t panel_handle = NULL;
static esp_lcd_dsi_bus_handle_t bus_handle = NULL;

esp_err_t bsp_lcd_init(void)
{
    esp_err_t ret = ESP_OK;
    
    ESP_LOGI(TAG, "Initializing LCD...");
    
    // Configure reset GPIO
    gpio_config_t rst_gpio_config = {
        .pin_bit_mask = (1ULL << BSP_LCD_GPIO_RST),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&rst_gpio_config);
    
    // Reset LCD
    gpio_set_level(BSP_LCD_GPIO_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(BSP_LCD_GPIO_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));
    
    // 1. Configure MIPI DSI bus
    esp_lcd_dsi_bus_config_t bus_config = {
        .bus_id = 0,
        .num_data_lanes = BSP_LCD_MIPI_DSI_LANE_NUM,
        .phy_clk_src = MIPI_DSI_PHY_CLK_SRC_DEFAULT,
        .lane_bit_rate_mbps = BSP_LCD_MIPI_DSI_LANE_BITRATE_MBPS,
    };
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_config, &bus_handle));
    
    // 2. Configure DPI panel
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
    
    // 3. Create ST7701S panel
    esp_lcd_st7701_panel_config_t st7701_config = {
        .dsi_bus = bus_handle,
        .dpi_config = &dpi_config,
        .init_cmds = st7701s_init_cmds,
        .init_cmds_size = sizeof(st7701s_init_cmds) / sizeof(st7701_lcd_init_cmd_t),
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7701(&st7701_config, &panel_handle));
    
    // 4. Initialize panel
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    
    // 5. Configure backlight PWM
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
    
    // Set initial brightness
    bsp_lcd_set_brightness(100);
    
    ESP_LOGI(TAG, "LCD initialized successfully: 480x640 RGB565");
    return ret;
}

void bsp_lcd_set_brightness(uint8_t brightness)
{
    if (brightness > 100) brightness = 100;
    uint32_t duty = brightness * 255 / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    ESP_LOGD(TAG, "Brightness set to %d%%", brightness);
}

esp_lcd_panel_handle_t bsp_lcd_get_panel_handle(void)
{
    return panel_handle;
}

void bsp_lcd_flush_cb(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
    esp_lcd_panel_handle_t panel_handle = (esp_lcd_panel_handle_t)disp->user_data;
    
    int offsetx1 = area->x1;
    int offsetx2 = area->x2;
    int offsety1 = area->y1;
    int offsety2 = area->y2;
    
    // Copy color buffer to panel
    esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, color_p);
    
    // Notify LVGL that flush is complete
    lv_disp_flush_ready(disp);
}
