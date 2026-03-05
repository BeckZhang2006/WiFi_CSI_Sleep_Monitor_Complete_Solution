/**
 * @file page_settings.c
 * @brief Settings Page Implementation
 */

#include "ui_manager.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "UI_SETTINGS";

lv_obj_t* page_settings_create(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // Title
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "Settings");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // Settings list
    lv_obj_t *list = lv_list_create(page);
    lv_obj_set_size(list, 440, 500);
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(list, lv_color_hex(0x16213e), 0);
    
    // WiFi setting
    lv_obj_t *btn_wifi = lv_list_add_btn(list, LV_SYMBOL_WIFI, "WiFi Settings");
    lv_obj_set_style_bg_color(btn_wifi, lv_color_hex(0x1e2a4a), 0);
    
    // Display setting
    lv_obj_t *btn_display = lv_list_add_btn(list, LV_SYMBOL_IMAGE, "Display");
    lv_obj_set_style_bg_color(btn_display, lv_color_hex(0x1e2a4a), 0);
    
    // Calibration
    lv_obj_t *btn_calib = lv_list_add_btn(list, LV_SYMBOL_REFRESH, "Calibrate");
    lv_obj_set_style_bg_color(btn_calib, lv_color_hex(0x1e2a4a), 0);
    
    // About
    lv_obj_t *btn_about = lv_list_add_btn(list, LV_SYMBOL_HOME, "About");
    lv_obj_set_style_bg_color(btn_about, lv_color_hex(0x1e2a4a), 0);
    
    ESP_LOGI(TAG, "Settings page created");
    return page;
}
