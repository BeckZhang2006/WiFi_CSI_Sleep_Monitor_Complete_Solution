/**
 * @file page_sleep_report.c
 * @brief Sleep Report Page Implementation
 */

#include "ui_manager.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "UI_REPORT";

static lv_obj_t *page = NULL;
static lv_obj_t *label_sleep_score = NULL;
static lv_obj_t *label_total_sleep = NULL;
static lv_obj_t *label_deep_sleep = NULL;
static lv_obj_t *label_rem_sleep = NULL;
static lv_obj_t *chart_sleep_stages = NULL;

lv_obj_t* page_sleep_report_create(lv_obj_t *parent)
{
    page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // Title
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "Sleep Report");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // Sleep score circle
    lv_obj_t *card_score = lv_obj_create(page);
    lv_obj_set_size(card_score, 100, 100);
    lv_obj_set_style_bg_color(card_score, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(card_score, 50, 0);
    lv_obj_set_style_border_width(card_score, 3, 0);
    lv_obj_set_style_border_color(card_score, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(card_score, LV_ALIGN_TOP_LEFT, 20, 60);
    
    lv_obj_t *label_score_title = lv_label_create(card_score);
    lv_label_set_text(label_score_title, "Score");
    lv_obj_set_style_text_color(label_score_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_score_title, LV_ALIGN_TOP_MID, 0, 15);
    
    label_sleep_score = lv_label_create(card_score);
    lv_label_set_text(label_sleep_score, "85");
    lv_obj_set_style_text_font(label_sleep_score, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(label_sleep_score, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(label_sleep_score, LV_ALIGN_CENTER, 0, 5);
    
    // Sleep stats
    lv_obj_t *card_stats = lv_obj_create(page);
    lv_obj_set_size(card_stats, 200, 100);
    lv_obj_set_style_bg_color(card_stats, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(card_stats, 15, 0);
    lv_obj_set_style_border_width(card_stats, 0, 0);
    lv_obj_align(card_stats, LV_ALIGN_TOP_RIGHT, -20, 60);
    
    lv_obj_t *label_total_title = lv_label_create(card_stats);
    lv_label_set_text(label_total_title, "Total Sleep");
    lv_obj_set_style_text_color(label_total_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_total_title, LV_ALIGN_TOP_LEFT, 10, 10);
    
    label_total_sleep = lv_label_create(card_stats);
    lv_label_set_text(label_total_sleep, "7h 32m");
    lv_obj_set_style_text_color(label_total_sleep, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(label_total_sleep, label_total_title, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    lv_obj_t *label_deep_title = lv_label_create(card_stats);
    lv_label_set_text(label_deep_title, "Deep Sleep");
    lv_obj_set_style_text_color(label_deep_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_deep_title, LV_ALIGN_LEFT_MID, 10, 0);
    
    label_deep_sleep = lv_label_create(card_stats);
    lv_label_set_text(label_deep_sleep, "1h 45m");
    lv_obj_set_style_text_color(label_deep_sleep, lv_color_hex(0x3498db), 0);
    lv_obj_align_to(label_deep_sleep, label_deep_title, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    lv_obj_t *label_rem_title = lv_label_create(card_stats);
    lv_label_set_text(label_rem_title, "REM");
    lv_obj_set_style_text_color(label_rem_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_rem_title, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    
    label_rem_sleep = lv_label_create(card_stats);
    lv_label_set_text(label_rem_sleep, "1h 52m");
    lv_obj_set_style_text_color(label_rem_sleep, lv_color_hex(0x9b59b6), 0);
    lv_obj_align_to(label_rem_sleep, label_rem_title, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    // Sleep stages chart
    chart_sleep_stages = lv_chart_create(page);
    lv_obj_set_size(chart_sleep_stages, 440, 180);
    lv_obj_align(chart_sleep_stages, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_chart_set_type(chart_sleep_stages, LV_CHART_TYPE_BAR);
    lv_chart_set_range(chart_sleep_stages, LV_CHART_AXIS_PRIMARY_Y, 0, 3);
    lv_obj_set_style_bg_color(chart_sleep_stages, lv_color_hex(0x16213e), 0);
    
    lv_chart_series_t *ser = lv_chart_add_series(chart_sleep_stages, 
                                                   lv_color_hex(0x4ecca3), 
                                                   LV_CHART_AXIS_PRIMARY_Y);
    
    ESP_LOGI(TAG, "Sleep report page created");
    return page;
}

void page_sleep_report_update(sleep_monitor_result_t *result)
{
    if (page == NULL || result == NULL) return;
    
    // Update sleep report with new data
    // TODO: Update chart and labels with actual sleep data
}
