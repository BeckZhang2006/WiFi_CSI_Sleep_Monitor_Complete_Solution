/**
 * @file main.c
 * @brief WiFi CSI Sleep Monitor - Main Entry Point
 * 
 * Copyright (c) 2025
 * 
 * This is the main entry point for the WiFi CSI based non-contact sleep monitoring system
 * using WTDKP4C5-S1 development board with ESP32-P4 and ESP32-C5.
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_timer.h"

#include "bsp_lcd.h"
#include "bsp_touch.h"
#include "bsp_wifi.h"
#include "app_sleep_monitor.h"
#include "lvgl.h"
#include "esp_brookesia.h"
#include "esp_brookesia_phone.h"

static const char *TAG = "MAIN";

// LVGL display and touch handles
static lv_disp_t *lvgl_disp = NULL;
static lv_indev_t *lvgl_touch_indev = NULL;

// ESP-Brookesia phone handle
static esp_brookesia_phone_handle_t phone_handle = NULL;

/**
 * @brief LVGL tick task
 * Increments the LVGL tick counter every 1ms
 */
static void lvgl_tick_task(void *arg)
{
    while (1) {
        lv_tick_inc(1);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

/**
 * @brief LVGL task handler
 * Processes LVGL tasks
 */
static void lvgl_task(void *arg)
{
    while (1) {
        uint32_t task_delay_ms = lv_timer_handler();
        if (task_delay_ms > 500) {
            task_delay_ms = 500;
        } else if (task_delay_ms < 5) {
            task_delay_ms = 5;
        }
        vTaskDelay(pdMS_TO_TICKS(task_delay_ms));
    }
}

/**
 * @brief Initialize LVGL library
 */
static esp_err_t lvgl_init(void)
{
    ESP_LOGI(TAG, "Initializing LVGL...");
    
    // Initialize LVGL
    lv_init();
    
    // Create LVGL tick task
    xTaskCreate(lvgl_tick_task, "lvgl_tick", 2048, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "LVGL initialized");
    return ESP_OK;
}

/**
 * @brief Initialize LVGL display driver
 */
static esp_err_t lvgl_display_init(void)
{
    ESP_LOGI(TAG, "Initializing LVGL display...");
    
    esp_lcd_panel_handle_t panel_handle = bsp_lcd_get_panel_handle();
    if (panel_handle == NULL) {
        ESP_LOGE(TAG, "LCD panel not initialized");
        return ESP_FAIL;
    }
    
    // Allocate draw buffers from PSRAM
    void *buf1 = heap_caps_malloc(480 * 640 * sizeof(lv_color16_t) / 10, MALLOC_CAP_SPIRAM);
    void *buf2 = heap_caps_malloc(480 * 640 * sizeof(lv_color16_t) / 10, MALLOC_CAP_SPIRAM);
    
    if (buf1 == NULL || buf2 == NULL) {
        ESP_LOGE(TAG, "Failed to allocate draw buffers");
        return ESP_ERR_NO_MEM;
    }
    
    // Initialize display driver
    lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = 480;
    disp_drv.ver_res = 640;
    disp_drv.flush_cb = bsp_lcd_flush_cb;
    disp_drv.draw_buf = lv_disp_draw_buf_init(&disp_drv, buf1, buf2, 480 * 640 / 10);
    disp_drv.user_data = panel_handle;
    lvgl_disp = lv_disp_drv_register(&disp_drv);
    
    ESP_LOGI(TAG, "LVGL display initialized");
    return ESP_OK;
}

/**
 * @brief Initialize LVGL touch input driver
 */
static esp_err_t lvgl_touch_init(void)
{
    ESP_LOGI(TAG, "Initializing LVGL touch...");
    
    esp_lcd_touch_handle_t touch_handle = bsp_touch_get_handle();
    if (touch_handle == NULL) {
        ESP_LOGE(TAG, "Touch not initialized");
        return ESP_FAIL;
    }
    
    // Initialize touch input driver
    lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = bsp_touch_read_cb;
    indev_drv.user_data = touch_handle;
    lvgl_touch_indev = lv_indev_drv_register(&indev_drv);
    
    ESP_LOGI(TAG, "LVGL touch initialized");
    return ESP_OK;
}

/**
 * @brief Initialize ESP-Brookesia UI framework
 */
static esp_err_t brookesia_init(void)
{
    ESP_LOGI(TAG, "Initializing ESP-Brookesia...");
    
    // Phone configuration
    esp_brookesia_phone_config_t phone_config = {
        .device = {
            .name = "SleepMonitor",
            .screen_width = 480,
            .screen_height = 640,
            .screen_rotation = LV_DISP_ROT_NONE,
        },
        .home = {
            .enable_wallpaper = true,
            .wallpaper = NULL,  // Use default
        },
        .status_bar = {
            .enable = true,
            .height = 30,
        },
        .navigation_bar = {
            .enable = true,
            .height = 50,
        },
    };
    
    // Create phone
    phone_handle = esp_brookesia_phone_create(&phone_config);
    if (phone_handle == NULL) {
        ESP_LOGE(TAG, "Failed to create phone");
        return ESP_FAIL;
    }
    
    // Start phone
    ESP_ERROR_CHECK(esp_brookesia_phone_begin(phone_handle));
    
    ESP_LOGI(TAG, "ESP-Brookesia initialized");
    return ESP_OK;
}

/**
 * @brief Main entry point
 */
void app_main(void)
{
    ESP_LOGI(TAG, "================================");
    ESP_LOGI(TAG, "WiFi CSI Sleep Monitor Starting");
    ESP_LOGI(TAG, "Version: 1.0.0");
    ESP_LOGI(TAG, "================================");
    
    // Print system info
    ESP_LOGI(TAG, "Free heap: %d bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free PSRAM: %d bytes", esp_get_free_psram_size());
    
    // 1. Initialize NVS
    ESP_LOGI(TAG, "Step 1: Initializing NVS...");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, "NVS initialized");
    
    // 2. Initialize LCD
    ESP_LOGI(TAG, "Step 2: Initializing LCD...");
    ESP_ERROR_CHECK(bsp_lcd_init());
    ESP_LOGI(TAG, "LCD initialized");
    
    // 3. Initialize touch
    ESP_LOGI(TAG, "Step 3: Initializing touch...");
    ESP_ERROR_CHECK(bsp_touch_init());
    ESP_LOGI(TAG, "Touch initialized");
    
    // 4. Initialize LVGL
    ESP_LOGI(TAG, "Step 4: Initializing LVGL...");
    ESP_ERROR_CHECK(lvgl_init());
    ESP_ERROR_CHECK(lvgl_display_init());
    ESP_ERROR_CHECK(lvgl_touch_init());
    ESP_LOGI(TAG, "LVGL initialized");
    
    // 5. Initialize ESP-Brookesia
    ESP_LOGI(TAG, "Step 5: Initializing ESP-Brookesia...");
    ESP_ERROR_CHECK(brookesia_init());
    ESP_LOGI(TAG, "ESP-Brookesia initialized");
    
    // 6. Initialize WiFi
    ESP_LOGI(TAG, "Step 6: Initializing WiFi...");
    ESP_ERROR_CHECK(bsp_wifi_init());
    ESP_LOGI(TAG, "WiFi initialized");
    
    // 7. Start sleep monitor application
    ESP_LOGI(TAG, "Step 7: Starting sleep monitor application...");
    ESP_ERROR_CHECK(app_sleep_monitor_start());
    ESP_LOGI(TAG, "Sleep monitor application started");
    
    // 8. Create LVGL task
    ESP_LOGI(TAG, "Step 8: Creating LVGL task...");
    xTaskCreatePinnedToCore(lvgl_task, "lvgl_task", 8192, NULL, 5, NULL, 1);
    ESP_LOGI(TAG, "LVGL task created");
    
    ESP_LOGI(TAG, "================================");
    ESP_LOGI(TAG, "System initialized successfully!");
    ESP_LOGI(TAG, "Free heap: %d bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free PSRAM: %d bytes", esp_get_free_psram_size());
    ESP_LOGI(TAG, "================================");
    
    // Main loop - can be used for system monitoring
    while (1) {
        // Print memory status every 30 seconds
        ESP_LOGI(TAG, "System status - Free heap: %d, Free PSRAM: %d",
                 esp_get_free_heap_size(), esp_get_free_psram_size());
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
