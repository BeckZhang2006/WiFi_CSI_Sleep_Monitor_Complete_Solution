/**
 * @file app_sleep_monitor.h
 * @brief Sleep Monitor Application Header
 */

#ifndef APP_SLEEP_MONITOR_H
#define APP_SLEEP_MONITOR_H

#include "esp_err.h"
#include "stdint.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

// Sleep stage definitions
typedef enum {
    SLEEP_STAGE_WAKE = 0,   // Awake
    SLEEP_STAGE_REM,        // REM sleep
    SLEEP_STAGE_LIGHT,      // Light sleep
    SLEEP_STAGE_DEEP,       // Deep sleep
    SLEEP_STAGE_UNKNOWN     // Unknown/Error
} sleep_stage_t;

// Sleep monitor result structure
typedef struct {
    bool is_occupied;           // Bed occupancy status
    float occupancy_prob;       // Occupancy probability (0-1)
    float respiration_rate;     // Respiration rate (breaths per minute)
    float heart_rate;           // Heart rate (beats per minute)
    float hrv_sdnn;             // Heart rate variability - SDNN (ms)
    float hrv_rmssd;            // Heart rate variability - RMSSD (ms)
    sleep_stage_t sleep_stage;  // Current sleep stage
    float sleep_stage_prob[4];  // Probability for each sleep stage
    uint32_t movement_count;    // Movement count in current window
    float snr;                  // Signal-to-noise ratio (dB)
    uint32_t timestamp;         // Timestamp of measurement
} sleep_monitor_result_t;

/**
 * @brief Start sleep monitor application
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t app_sleep_monitor_start(void);

/**
 * @brief Stop sleep monitor application
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t app_sleep_monitor_stop(void);

/**
 * @brief Get current sleep monitor result
 * 
 * @param result Pointer to result structure
 * @return esp_err_t ESP_OK on success
 */
esp_err_t app_sleep_monitor_get_result(sleep_monitor_result_t *result);

/**
 * @brief Calibrate empty bed baseline
 * 
 * @param duration_ms Calibration duration in milliseconds
 * @return esp_err_t ESP_OK on success
 */
esp_err_t app_sleep_monitor_calibrate(uint32_t duration_ms);

/**
 * @brief Check if calibration is complete
 * 
 * @return true if calibrated
 * @return false if not calibrated
 */
bool app_sleep_monitor_is_calibrated(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_SLEEP_MONITOR_H */
