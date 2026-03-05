/**
 * @file bsp_touch.h
 * @brief Touch Screen Driver Header for GT911
 */

#ifndef BSP_TOUCH_H
#define BSP_TOUCH_H

#include "esp_err.h"
#include "esp_lcd_touch.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize touch screen
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t bsp_touch_init(void);

/**
 * @brief Get touch handle
 * 
 * @return esp_lcd_touch_handle_t Touch handle
 */
esp_lcd_touch_handle_t bsp_touch_get_handle(void);

/**
 * @brief LVGL touch read callback
 * 
 * @param drv LVGL input device driver
 * @param data Touch data
 */
void bsp_touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data);

#ifdef __cplusplus
}
#endif

#endif /* BSP_TOUCH_H */
