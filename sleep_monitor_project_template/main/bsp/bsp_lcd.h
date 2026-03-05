/**
 * @file bsp_lcd.h
 * @brief LCD Display Driver Header for ST7701S MIPI DSI
 */

#ifndef BSP_LCD_H
#define BSP_LCD_H

#include "esp_err.h"
#include "esp_lcd_panel_ops.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize LCD display
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t bsp_lcd_init(void);

/**
 * @brief Set LCD backlight brightness
 * 
 * @param brightness Brightness level (0-100)
 */
void bsp_lcd_set_brightness(uint8_t brightness);

/**
 * @brief Get LCD panel handle
 * 
 * @return esp_lcd_panel_handle_t Panel handle
 */
esp_lcd_panel_handle_t bsp_lcd_get_panel_handle(void);

/**
 * @brief LVGL flush callback
 * 
 * @param disp LVGL display driver
 * @param area Area to flush
 * @param color_p Color buffer
 */
void bsp_lcd_flush_cb(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p);

#ifdef __cplusplus
}
#endif

#endif /* BSP_LCD_H */
