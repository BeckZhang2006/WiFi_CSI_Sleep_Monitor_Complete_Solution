/**
 * @file heart_rate_extractor.h
 * @brief Heart Rate Signal Extractor Header
 */

#ifndef HEART_RATE_EXTRACTOR_H
#define HEART_RATE_EXTRACTOR_H

#include "stdint.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HEART_RATE_SAMPLE_RATE      100.0f  // Hz
#define HEART_RATE_LOWCUT           1.0f    // Hz (60 BPM)
#define HEART_RATE_HIGHCUT          2.0f    // Hz (120 BPM)

/**
 * @brief Extract heart rate signal from CSI data
 * 
 * @param csi_amplitude CSI amplitude data
 * @param len Data length
 * @param heart_rate_signal Output heart rate signal
 */
void hr_extract_signal(float *csi_amplitude, uint32_t len, float *heart_rate_signal);

/**
 * @brief Calculate heart rate from signal
 * 
 * @param heart_rate_signal Heart rate signal
 * @param len Signal length
 * @return float Heart rate in beats per minute
 */
float hr_calculate_rate(float *heart_rate_signal, uint32_t len);

/**
 * @brief Calculate HRV SDNN
 * 
 * @param heart_rate_signal Heart rate signal
 * @param len Signal length
 * @return float SDNN in milliseconds
 */
float hr_calculate_hrv_sdnn(float *heart_rate_signal, uint32_t len);

/**
 * @brief Calculate HRV RMSSD
 * 
 * @param heart_rate_signal Heart rate signal
 * @param len Signal length
 * @return float RMSSD in milliseconds
 */
float hr_calculate_hrv_rmssd(float *heart_rate_signal, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* HEART_RATE_EXTRACTOR_H */
