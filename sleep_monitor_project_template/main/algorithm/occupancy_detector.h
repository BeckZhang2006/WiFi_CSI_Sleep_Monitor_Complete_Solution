/**
 * @file occupancy_detector.h
 * @brief Bed Occupancy Detector Header
 */

#ifndef OCCUPANCY_DETECTOR_H
#define OCCUPANCY_DETECTOR_H

#include "esp_err.h"
#include "stdbool.h"
#include "csi/csi_collector.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Calibrate empty bed baseline
 * 
 * @param csi_data Array of CSI data samples
 * @param sample_count Number of samples
 * @return esp_err_t ESP_OK on success
 */
esp_err_t occupancy_calibrate(csi_processed_data_t *csi_data, uint32_t sample_count);

/**
 * @brief Detect bed occupancy
 * 
 * @param csi_data Current CSI data
 * @return float Occupancy probability (0-1)
 */
float occupancy_detect(csi_processed_data_t *csi_data);

/**
 * @brief Check if calibration is complete
 * 
 * @return true if calibrated
 * @return false if not calibrated
 */
bool occupancy_is_calibrated(void);

#ifdef __cplusplus
}
#endif

#endif /* OCCUPANCY_DETECTOR_H */
