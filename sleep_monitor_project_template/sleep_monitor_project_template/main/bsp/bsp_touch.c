/**
 * @file bsp_touch.c
 * @brief Touch Screen Driver Implementation for GT911
 */

#include "bsp_touch.h"
#include "esp_lcd_touch_gt911.h"
#include "driver/i2c.h"
#include "esp_log.h"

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
    
    // Configure reset and interrupt GPIOs
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BSP_TOUCH_GPIO_RST) | (1ULL << BSP_TOUCH_GPIO_INT),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    
    // Reset touch controller
    gpio_set_level(BSP_TOUCH_GPIO_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(BSP_TOUCH_GPIO_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // 1. Configure I2C bus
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
    
    // 2. Configure touch controller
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
    
    // 3. Create touch device
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_NUM_0, 
                                              &io_config, &io_handle));
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(io_handle, &tp_cfg, &touch_handle));
    
    // Read touch ID
    uint8_t touch_id[4];
    esp_lcd_touch_read_id(touch_handle, touch_id);
    ESP_LOGI(TAG, "Touch ID: 0x%02X 0x%02X 0x%02X 0x%02X", 
             touch_id[0], touch_id[1], touch_id[2], touch_id[3]);
    
    ESP_LOGI(TAG, "Touch initialized successfully");
    return ret;
}

esp_lcd_touch_handle_t bsp_touch_get_handle(void)
{
    return touch_handle;
}

void bsp_touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    esp_lcd_touch_handle_t touch_handle = (esp_lcd_touch_handle_t)drv->user_data;
    
    uint16_t touch_x[1];
    uint16_t touch_y[1];
    uint16_t touch_strength[1];
    uint8_t touch_cnt = 0;
    
    // Read touch data
    bool touched = esp_lcd_touch_get_coordinates(touch_handle, touch_x, touch_y, 
                                                  touch_strength, &touch_cnt, 1);
    
    if (touched && touch_cnt > 0) {
        data->point.x = touch_x[0];
        data->point.y = touch_y[0];
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}
