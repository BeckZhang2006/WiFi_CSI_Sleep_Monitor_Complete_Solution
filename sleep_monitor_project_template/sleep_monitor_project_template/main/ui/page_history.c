/**
 * @file page_history.c
 * @brief History Page Implementation
 */

#include "ui_manager.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "UI_HISTORY";

lv_obj_t* page_history_create(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // Title
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "History");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // History list
    lv_obj_t *list = lv_list_create(page);
    lv_obj_set_size(list, 440, 500);
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(list, lv_color_hex(0x16213e), 0);
    
    // Sample history items
    lv_obj_t *btn1 = lv_list_add_btn(list, NULL, "2025-03-01 - Score: 82");
    lv_obj_set_style_bg_color(btn1, lv_color_hex(0x1e2a4a), 0);
    
    lv_obj_t *btn2 = lv_list_add_btn(list, NULL, "2025-03-02 - Score: 88");
    lv_obj_set_style_bg_color(btn2, lv_color_hex(0x1e2a4a), 0);
    
    lv_obj_t *btn3 = lv_list_add_btn(list, NULL, "2025-03-03 - Score: 85");
    lv_obj_set_style_bg_color(btn3, lv_color_hex(0x1e2a4a), 0);
    
    ESP_LOGI(TAG, "History page created");
    return page;
}
