/**
 * @file file_storage.h
 * @brief File Storage Header
 */

#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H

#include "esp_err.h"
#include "stdint.h"
#include "stdbool.h"
#include "app_sleep_monitor.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STORAGE_MOUNT_POINT     "/storage"
#define SLEEP_DATA_FILE         "/storage/sleep_data.csv"
#define SETTINGS_FILE           "/storage/settings.json"

/**
 * @brief Initialize file storage
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t file_storage_init(void);

/**
 * @brief Save sleep data to file
 * 
 * @param result Sleep monitor result
 * @return esp_err_t ESP_OK on success
 */
esp_err_t file_storage_save_sleep_data(sleep_monitor_result_t *result);

/**
 * @brief Load sleep data from file
 * 
 * @param results Array to store results
 * @param max_count Maximum number of results to load
 * @param actual_count Actual number of results loaded
 * @return esp_err_t ESP_OK on success
 */
esp_err_t file_storage_load_sleep_data(sleep_monitor_result_t *results, 
                                        uint32_t max_count, 
                                        uint32_t *actual_count);

/**
 * @brief Save settings to file
 * 
 * @param settings_json JSON string of settings
 * @return esp_err_t ESP_OK on success
 */
esp_err_t file_storage_save_settings(const char *settings_json);

/**
 * @brief Load settings from file
 * 
 * @param settings_json Buffer to store settings JSON
 * @param max_len Maximum buffer length
 * @return esp_err_t ESP_OK on success
 */
esp_err_t file_storage_load_settings(char *settings_json, uint32_t max_len);

/**
 * @brief Get total sleep data count
 * 
 * @param count Pointer to store count
 * @return esp_err_t ESP_OK on success
 */
esp_err_t file_storage_get_data_count(uint32_t *count);

#ifdef __cplusplus
}
#endif

#endif /* FILE_STORAGE_H */
