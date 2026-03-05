/**
 * @file page_realtime.c
 * @brief Real-time Monitoring Page Implementation
 */

#include "ui_manager.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "UI_REALTIME";

static lv_obj_t *page = NULL;
static lv_obj_t *chart_csi = NULL;
static lv_obj_t *label_info = NULL;

lv_obj_t* page_realtime_create(lv_obj_t *parent)
{
    page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // Title
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "Real-time Data");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // CSI data chart
    chart_csi = lv_chart_create(page);
    lv_obj_set_size(chart_csi, 440, 200);
    lv_obj_align(chart_csi, LV_ALIGN_TOP_MID, 0, 60);
    lv_chart_set_type(chart_csi, LV_CHART_TYPE_LINE);
    lv_chart_set_range(chart_csi, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_obj_set_style_bg_color(chart_csi, lv_color_hex(0x16213e), 0);
    
    lv_chart_series_t *ser = lv_chart_add_series(chart_csi, 
                                                   lv_color_hex(0x4ecca3), 
                                                   LV_CHART_AXIS_PRIMARY_Y);
    
    // Info label
    label_info = lv_label_create(page);
    lv_label_set_text(label_info, "CSI Data Stream");
    lv_obj_set_style_text_color(label_info, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_info, LV_ALIGN_BOTTOM_MID, 0, -20);
    
    ESP_LOGI(TAG, "Realtime page created");
    return page;
}

void page_realtime_update(sleep_monitor_result_t *result)
{
    if (page == NULL || result == NULL) return;
    
    // Update chart with new data
    // TODO: Add real-time CSI data to chart
}
