/**
 * @file page_home.c
 * @brief Home Page Implementation
 */

#include "ui_manager.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "UI_HOME";

static lv_obj_t *page = NULL;
static lv_obj_t *label_status = NULL;
static lv_obj_t *label_heart_rate = NULL;
static lv_obj_t *label_respiration = NULL;
static lv_obj_t *label_sleep_stage = NULL;
static lv_obj_t *arc_heart_rate = NULL;
static lv_obj_t *arc_respiration = NULL;

lv_obj_t* page_home_create(lv_obj_t *parent)
{
    page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, lv_color_hex(0x1a1a2e), 0);
    
    // Title
    lv_obj_t *label_title = lv_label_create(page);
    lv_label_set_text(label_title, "Sleep Monitor");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0xffffff), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);
    
    // Status label
    label_status = lv_label_create(page);
    lv_label_set_text(label_status, "Monitoring...");
    lv_obj_set_style_text_font(label_status, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label_status, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(label_status, LV_ALIGN_TOP_MID, 0, 50);
    
    // Heart rate arc
    arc_heart_rate = lv_arc_create(page);
    lv_obj_set_size(arc_heart_rate, 120, 120);
    lv_arc_set_rotation(arc_heart_rate, 135);
    lv_arc_set_bg_angles(arc_heart_rate, 0, 270);
    lv_arc_set_value(arc_heart_rate, 0);
    lv_obj_set_style_arc_color(arc_heart_rate, lv_color_hex(0xe74c3c), LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_heart_rate, lv_color_hex(0x2d3436), LV_PART_MAIN);
    lv_obj_align(arc_heart_rate, LV_ALIGN_LEFT_MID, 20, 20);
    
    lv_obj_t *label_hr_title = lv_label_create(page);
    lv_label_set_text(label_hr_title, "Heart Rate");
    lv_obj_set_style_text_color(label_hr_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_hr_title, arc_heart_rate, LV_ALIGN_OUT_TOP_MID, 0, -10);
    
    label_heart_rate = lv_label_create(page);
    lv_label_set_text(label_heart_rate, "--");
    lv_obj_set_style_text_font(label_heart_rate, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(label_heart_rate, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(label_heart_rate, arc_heart_rate, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *label_hr_unit = lv_label_create(page);
    lv_label_set_text(label_hr_unit, "BPM");
    lv_obj_set_style_text_color(label_hr_unit, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_hr_unit, arc_heart_rate, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    // Respiration arc
    arc_respiration = lv_arc_create(page);
    lv_obj_set_size(arc_respiration, 120, 120);
    lv_arc_set_rotation(arc_respiration, 135);
    lv_arc_set_bg_angles(arc_respiration, 0, 270);
    lv_arc_set_value(arc_respiration, 0);
    lv_obj_set_style_arc_color(arc_respiration, lv_color_hex(0x3498db), LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_respiration, lv_color_hex(0x2d3436), LV_PART_MAIN);
    lv_obj_align(arc_respiration, LV_ALIGN_RIGHT_MID, -20, 20);
    
    lv_obj_t *label_rr_title = lv_label_create(page);
    lv_label_set_text(label_rr_title, "Respiration");
    lv_obj_set_style_text_color(label_rr_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_rr_title, arc_respiration, LV_ALIGN_OUT_TOP_MID, 0, -10);
    
    label_respiration = lv_label_create(page);
    lv_label_set_text(label_respiration, "--");
    lv_obj_set_style_text_font(label_respiration, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(label_respiration, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(label_respiration, arc_respiration, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *label_rr_unit = lv_label_create(page);
    lv_label_set_text(label_rr_unit, "BPM");
    lv_obj_set_style_text_color(label_rr_unit, lv_color_hex(0xb2bec3), 0);
    lv_obj_align_to(label_rr_unit, arc_respiration, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    // Sleep stage card
    lv_obj_t *card_sleep = lv_obj_create(page);
    lv_obj_set_size(card_sleep, 280, 80);
    lv_obj_set_style_bg_color(card_sleep, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(card_sleep, 15, 0);
    lv_obj_set_style_border_width(card_sleep, 0, 0);
    lv_obj_align(card_sleep, LV_ALIGN_BOTTOM_MID, 0, -30);
    
    lv_obj_t *label_sleep_title = lv_label_create(card_sleep);
    lv_label_set_text(label_sleep_title, "Sleep Stage");
    lv_obj_set_style_text_color(label_sleep_title, lv_color_hex(0xb2bec3), 0);
    lv_obj_align(label_sleep_title, LV_ALIGN_TOP_MID, 0, 10);
    
    label_sleep_stage = lv_label_create(card_sleep);
    lv_label_set_text(label_sleep_stage, "Not Sleeping");
    lv_obj_set_style_text_font(label_sleep_stage, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label_sleep_stage, lv_color_hex(0x4ecca3), 0);
    lv_obj_align(label_sleep_stage, LV_ALIGN_BOTTOM_MID, 0, -10);
    
    ESP_LOGI(TAG, "Home page created");
    return page;
}

void page_home_update(sleep_monitor_result_t *result)
{
    if (page == NULL || result == NULL) return;
    
    // Update heart rate
    if (result->heart_rate > 0) {
        char hr_str[8];
        snprintf(hr_str, sizeof(hr_str), "%.0f", result->heart_rate);
        lv_label_set_text(label_heart_rate, hr_str);
        
        int hr_value = (int)((result->heart_rate - 40) / 140.0f * 100);
        if (hr_value < 0) hr_value = 0;
        if (hr_value > 100) hr_value = 100;
        lv_arc_set_value(arc_heart_rate, hr_value);
    }
    
    // Update respiration
    if (result->respiration_rate > 0) {
        char rr_str[8];
        snprintf(rr_str, sizeof(rr_str), "%.0f", result->respiration_rate);
        lv_label_set_text(label_respiration, rr_str);
        
        int rr_value = (int)((result->respiration_rate - 6) / 24.0f * 100);
        if (rr_value < 0) rr_value = 0;
        if (rr_value > 100) rr_value = 100;
        lv_arc_set_value(arc_respiration, rr_value);
    }
    
    // Update sleep stage
    const char *stage_names[] = {"Awake", "REM", "Light", "Deep"};
    if (result->sleep_stage < 4) {
        lv_label_set_text(label_sleep_stage, stage_names[result->sleep_stage]);
    }
    
    // Update status
    if (result->is_occupied) {
        lv_label_set_text(label_status, "Monitoring - Occupied");
        lv_obj_set_style_text_color(label_status, lv_color_hex(0x4ecca3), 0);
    } else {
        lv_label_set_text(label_status, "Monitoring - Empty");
        lv_obj_set_style_text_color(label_status, lv_color_hex(0xe74c3c), 0);
    }
}
