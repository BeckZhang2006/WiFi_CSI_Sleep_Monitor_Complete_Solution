/**
 * @file ui_manager.h
 * @brief UI Manager Header
 */

#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "esp_err.h"
#include "app_sleep_monitor.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

// Page IDs
typedef enum {
    UI_PAGE_HOME = 0,
    UI_PAGE_REALTIME,
    UI_PAGE_SLEEP_REPORT,
    UI_PAGE_HISTORY,
    UI_PAGE_SETTINGS,
    UI_PAGE_MAX
} ui_page_id_t;

/**
 * @brief Initialize UI manager
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t ui_manager_init(void);

/**
 * @brief Update UI with sleep monitor data
 * 
 * @param result Sleep monitor result
 * @return esp_err_t ESP_OK on success
 */
esp_err_t ui_manager_update(sleep_monitor_result_t *result);

/**
 * @brief Switch to a specific page
 * 
 * @param page_id Page ID
 * @return esp_err_t ESP_OK on success
 */
esp_err_t ui_manager_switch_page(ui_page_id_t page_id);

/**
 * @brief Get current page ID
 * 
 * @return ui_page_id_t Current page ID
 */
ui_page_id_t ui_manager_get_current_page(void);

// Page creation functions
lv_obj_t* page_home_create(lv_obj_t *parent);
lv_obj_t* page_realtime_create(lv_obj_t *parent);
lv_obj_t* page_sleep_report_create(lv_obj_t *parent);
lv_obj_t* page_history_create(lv_obj_t *parent);
lv_obj_t* page_settings_create(lv_obj_t *parent);

// Page update functions
void page_home_update(sleep_monitor_result_t *result);
void page_realtime_update(sleep_monitor_result_t *result);
void page_sleep_report_update(sleep_monitor_result_t *result);

#ifdef __cplusplus
}
#endif

#endif /* UI_MANAGER_H */
