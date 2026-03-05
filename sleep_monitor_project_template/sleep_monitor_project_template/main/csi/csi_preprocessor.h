/**
 * @file csi_preprocessor.h
 * @brief CSI Data Preprocessor Header
 */

#ifndef CSI_PREPROCESSOR_H
#define CSI_PREPROCESSOR_H

#include "stdint.h"
#include "stdbool.h"
#include "csi_collector.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PREPROCESSOR_WINDOW_SIZE    100

/**
 * @brief Preprocess raw CSI data
 * 
 * @param raw Raw CSI data
 * @param processed Processed CSI data
 * @return esp_err_t ESP_OK on success
 */
esp_err_t preprocess_csi_data(csi_raw_data_t *raw, csi_processed_data_t *processed);

/**
 * @brief Apply Hampel filter to remove outliers
 * 
 * @param data Data array
 * @param len Data length
 * @param window_size Window size
 * @param n_sigma Number of standard deviations
 */
void preprocess_hampel_filter(float *data, uint32_t len, uint32_t window_size, float n_sigma);

/**
 * @brief Select best subcarriers based on variance
 * 
 * @param csi_data CSI data
 * @param selected_indices Output selected indices
 * @param num_selected Number of selected subcarriers
 * @param n_select Number to select
 */
void preprocess_select_subcarriers(csi_processed_data_t *csi_data,
                                    uint16_t *selected_indices,
                                    uint16_t *num_selected,
                                    uint16_t n_select);

/**
 * @brief Unwrap phase data
 * 
 * @param phase Phase array
 * @param len Array length
 */
void preprocess_unwrap_phase(float *phase, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* CSI_PREPROCESSOR_H */
