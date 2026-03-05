/**
 * @file file_storage.c
 * @brief File Storage Implementation
 */

#include "file_storage.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "esp_log.h"
#include "string.h"
#include "stdio.h"

static const char *TAG = "FILE_STORAGE";

static wl_handle_t s_wl_handle = WL_INVALID_HANDLE;

esp_err_t file_storage_init(void)
{
    ESP_LOGI(TAG, "Initializing file storage");
    
    // Mount FAT filesystem on internal flash
    const esp_vfs_fat_mount_config_t mount_config = {
        .max_files = 4,
        .format_if_mount_failed = true,
        .allocation_unit_size = CONFIG_WL_SECTOR_SIZE,
    };
    
    esp_err_t err = esp_vfs_fat_spiflash_mount_rw_wl(
        STORAGE_MOUNT_POINT, "storage", &mount_config, &s_wl_handle);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount FAT filesystem: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "File storage initialized at %s", STORAGE_MOUNT_POINT);
    return ESP_OK;
}

esp_err_t file_storage_save_sleep_data(sleep_monitor_result_t *result)
{
    if (result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    FILE *f = fopen(SLEEP_DATA_FILE, "a");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open sleep data file for writing");
        return ESP_FAIL;
    }
    
    // Write CSV format: timestamp,occupied,respiration_rate,heart_rate,sleep_stage
    fprintf(f, "%llu,%d,%.2f,%.2f,%d\n",
            result->timestamp,
            result->is_occupied ? 1 : 0,
            result->respiration_rate,
            result->heart_rate,
            result->sleep_stage);
    
    fclose(f);
    ESP_LOGD(TAG, "Sleep data saved");
    
    return ESP_OK;
}

esp_err_t file_storage_load_sleep_data(sleep_monitor_result_t *results, 
                                        uint32_t max_count, 
                                        uint32_t *actual_count)
{
    if (results == NULL || actual_count == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    FILE *f = fopen(SLEEP_DATA_FILE, "r");
    if (f == NULL) {
        ESP_LOGW(TAG, "No sleep data file found");
        *actual_count = 0;
        return ESP_OK;
    }
    
    uint32_t count = 0;
    char line[256];
    
    while (fgets(line, sizeof(line), f) != NULL && count < max_count) {
        int occupied;
        sscanf(line, "%llu,%d,%f,%f,%d",
               &results[count].timestamp,
               &occupied,
               &results[count].respiration_rate,
               &results[count].heart_rate,
               (int*)&results[count].sleep_stage);
        results[count].is_occupied = (occupied != 0);
        count++;
    }
    
    fclose(f);
    *actual_count = count;
    
    ESP_LOGI(TAG, "Loaded %d sleep data records", count);
    return ESP_OK;
}

esp_err_t file_storage_save_settings(const char *settings_json)
{
    if (settings_json == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    FILE *f = fopen(SETTINGS_FILE, "w");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open settings file for writing");
        return ESP_FAIL;
    }
    
    fprintf(f, "%s", settings_json);
    fclose(f);
    
    ESP_LOGI(TAG, "Settings saved");
    return ESP_OK;
}

esp_err_t file_storage_load_settings(char *settings_json, uint32_t max_len)
{
    if (settings_json == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    FILE *f = fopen(SETTINGS_FILE, "r");
    if (f == NULL) {
        ESP_LOGW(TAG, "No settings file found");
        settings_json[0] = '\0';
        return ESP_OK;
    }
    
    if (fgets(settings_json, max_len, f) == NULL) {
        settings_json[0] = '\0';
    }
    
    fclose(f);
    ESP_LOGI(TAG, "Settings loaded");
    return ESP_OK;
}

esp_err_t file_storage_get_data_count(uint32_t *count)
{
    if (count == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    FILE *f = fopen(SLEEP_DATA_FILE, "r");
    if (f == NULL) {
        *count = 0;
        return ESP_OK;
    }
    
    uint32_t line_count = 0;
    char line[256];
    
    while (fgets(line, sizeof(line), f) != NULL) {
        line_count++;
    }
    
    fclose(f);
    *count = line_count;
    
    return ESP_OK;
}
