/**
 * @file sleep_stage_model.h
 * @brief Sleep Stage Classification Model Header
 */

#ifndef SLEEP_STAGE_MODEL_H
#define SLEEP_STAGE_MODEL_H

#include "stdint.h"
#include "stdbool.h"
#include "app_sleep_monitor.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MODEL_INPUT_FEATURES    20
#define MODEL_NUM_CLASSES       4

// Sleep stage definitions
typedef enum {
    SLEEP_STAGE_WAKE_VAL = 0,
    SLEEP_STAGE_REM_VAL,
    SLEEP_STAGE_LIGHT_VAL,
    SLEEP_STAGE_DEEP_VAL,
} sleep_stage_value_t;

/**
 * @brief Initialize sleep stage model
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t sleep_stage_model_init(void);

/**
 * @brief Extract features for sleep stage classification
 * 
 * @param respiration_signal Respiration signal
 * @param heart_rate_signal Heart rate signal
 * @param movement_signal Movement signal
 * @param len Signal length
 * @param features Output feature vector
 * @return esp_err_t ESP_OK on success
 */
esp_err_t sleep_stage_extract_features(float *respiration_signal,
                                        float *heart_rate_signal,
                                        float *movement_signal,
                                        uint32_t len,
                                        float *features);

/**
 * @brief Classify sleep stage
 * 
 * @param features Feature vector
 * @param num_features Number of features
 * @return sleep_stage_t Predicted sleep stage
 */
sleep_stage_t sleep_stage_classify(float *features, uint32_t num_features);

/**
 * @brief Get sleep stage name
 * 
 * @param stage Sleep stage
 * @return const char* Stage name string
 */
const char* sleep_stage_get_name(sleep_stage_t stage);

#ifdef __cplusplus
}
#endif

#endif /* SLEEP_STAGE_MODEL_H */
