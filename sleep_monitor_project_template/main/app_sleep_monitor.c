/**
 * @file app_sleep_monitor.c
 * @brief Sleep Monitor Application Implementation
 */

#include "app_sleep_monitor.h"
#include "bsp_wifi.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>
#include <math.h>

static const char *TAG = "SLEEP_MONITOR";

// Task handles
static TaskHandle_t csi_processing_task_handle = NULL;
static TaskHandle_t ui_update_task_handle = NULL;

// Current result
static sleep_monitor_result_t current_result = {0};
static SemaphoreHandle_t result_mutex = NULL;

// Calibration state
static bool is_calibrated = false;
static float empty_baseline = 0.0f;

// Processing parameters
#define PROCESSING_WINDOW_MS    100     // 100ms processing window
#define SLEEP_STAGE_INTERVAL_MS 30000   // 30 seconds for sleep stage update
#define CSI_SAMPLE_RATE         100     // 100Hz
#define CSI_WINDOW_SIZE         3000    // 30 seconds of data

// CSI data buffer
typedef struct {
    float amplitude[CSI_WINDOW_SIZE];
    float phase[CSI_WINDOW_SIZE];
    uint32_t timestamp[CSI_WINDOW_SIZE];
    uint32_t index;
    uint32_t count;
} csi_buffer_t;

static csi_buffer_t csi_buffer = {0};

/**
 * @brief Process CSI data and extract vital signs
 */
static void process_csi_data(wifi_csi_info_t *csi_data)
{
    if (csi_data == NULL || csi_data->len == 0) {
        return;
    }
    
    // Calculate amplitude from CSI data
    // CSI data format: [imag, real] pairs
    float total_amplitude = 0.0f;
    int valid_samples = 0;
    
    for (int i = 0; i < csi_data->len / 2 && i < 64; i++) {
        int8_t imag = csi_data->buf[i * 2];
        int8_t real = csi_data->buf[i * 2 + 1];
        float amplitude = sqrtf((float)(imag * imag + real * real));
        total_amplitude += amplitude;
        valid_samples++;
    }
    
    if (valid_samples == 0) {
        return;
    }
    
    float avg_amplitude = total_amplitude / valid_samples;
    
    // Store in buffer
    csi_buffer.amplitude[csi_buffer.index] = avg_amplitude;
    csi_buffer.timestamp[csi_buffer.index] = esp_timer_get_time();
    csi_buffer.index = (csi_buffer.index + 1) % CSI_WINDOW_SIZE;
    if (csi_buffer.count < CSI_WINDOW_SIZE) {
        csi_buffer.count++;
    }
    
    // Occupancy detection
    if (is_calibrated) {
        float variance = 0.0f;
        for (uint32_t i = 0; i < csi_buffer.count; i++) {
            float diff = csi_buffer.amplitude[i] - empty_baseline;
            variance += diff * diff;
        }
        variance /= csi_buffer.count;
        
        // Simple threshold-based occupancy detection
        current_result.occupancy_prob = variance > 10.0f ? 1.0f : 0.0f;
        current_result.is_occupied = current_result.occupancy_prob > 0.7f;
        
        if (current_result.is_occupied && csi_buffer.count >= CSI_SAMPLE_RATE * 10) {
            // TODO: Implement respiration and heart rate extraction
            // For now, use placeholder values
            current_result.respiration_rate = 16.0f;  // Placeholder
            current_result.heart_rate = 72.0f;        // Placeholder
            current_result.sleep_stage = SLEEP_STAGE_LIGHT;
        }
    }
    
    current_result.timestamp = esp_timer_get_time();
}

/**
 * @brief CSI processing task
 */
static void csi_processing_task(void *pvParameters)
{
    ESP_LOGI(TAG, "CSI processing task started");
    
    uint32_t last_sleep_stage_time = 0;
    
    while (1) {
        // TODO: Get CSI data from queue
        // For now, just update the timestamp
        current_result.timestamp = esp_timer_get_time();
        
        vTaskDelay(pdMS_TO_TICKS(PROCESSING_WINDOW_MS));
    }
}

/**
 * @brief UI update task
 */
static void ui_update_task(void *pvParameters)
{
    ESP_LOGI(TAG, "UI update task started");
    
    while (1) {
        // Update UI with current results
        // This will be called by the UI layer
        
        vTaskDelay(pdMS_TO_TICKS(500));  // Update every 500ms
    }
}

esp_err_t app_sleep_monitor_start(void)
{
    ESP_LOGI(TAG, "Starting sleep monitor application");
    
    // Create mutex for result access
    result_mutex = xSemaphoreCreateMutex();
    if (result_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create result mutex");
        return ESP_FAIL;
    }
    
    // Initialize result
    memset(&current_result, 0, sizeof(sleep_monitor_result_t));
    current_result.sleep_stage = SLEEP_STAGE_UNKNOWN;
    
    // Create CSI processing task (on CPU 0)
    BaseType_t ret = xTaskCreatePinnedToCore(
        csi_processing_task,
        "csi_process",
        8192,
        NULL,
        5,
        &csi_processing_task_handle,
        0
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create CSI processing task");
        return ESP_FAIL;
    }
    
    // Create UI update task (on CPU 1)
    ret = xTaskCreatePinnedToCore(
        ui_update_task,
        "ui_update",
        4096,
        NULL,
        3,
        &ui_update_task_handle,
        1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create UI update task");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Sleep monitor application started");
    return ESP_OK;
}

esp_err_t app_sleep_monitor_stop(void)
{
    ESP_LOGI(TAG, "Stopping sleep monitor application");
    
    if (csi_processing_task_handle != NULL) {
        vTaskDelete(csi_processing_task_handle);
        csi_processing_task_handle = NULL;
    }
    
    if (ui_update_task_handle != NULL) {
        vTaskDelete(ui_update_task_handle);
        ui_update_task_handle = NULL;
    }
    
    if (result_mutex != NULL) {
        vSemaphoreDelete(result_mutex);
        result_mutex = NULL;
    }
    
    ESP_LOGI(TAG, "Sleep monitor application stopped");
    return ESP_OK;
}

esp_err_t app_sleep_monitor_get_result(sleep_monitor_result_t *result)
{
    if (result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    if (result_mutex == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    
    if (xSemaphoreTake(result_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        memcpy(result, &current_result, sizeof(sleep_monitor_result_t));
        xSemaphoreGive(result_mutex);
        return ESP_OK;
    }
    
    return ESP_ERR_TIMEOUT;
}

esp_err_t app_sleep_monitor_calibrate(uint32_t duration_ms)
{
    ESP_LOGI(TAG, "Starting calibration for %d ms...", duration_ms);
    
    // Reset calibration state
    is_calibrated = false;
    empty_baseline = 0.0f;
    
    // Collect baseline data
    uint32_t start_time = esp_timer_get_time();
    float sum = 0.0f;
    uint32_t count = 0;
    
    while ((esp_timer_get_time() - start_time) < (duration_ms * 1000)) {
        // TODO: Collect CSI data and calculate baseline
        // For now, use placeholder
        sum += 100.0f;
        count++;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    if (count > 0) {
        empty_baseline = sum / count;
        is_calibrated = true;
        ESP_LOGI(TAG, "Calibration completed. Baseline: %.2f", empty_baseline);
        return ESP_OK;
    }
    
    ESP_LOGE(TAG, "Calibration failed: no data collected");
    return ESP_FAIL;
}

bool app_sleep_monitor_is_calibrated(void)
{
    return is_calibrated;
}
