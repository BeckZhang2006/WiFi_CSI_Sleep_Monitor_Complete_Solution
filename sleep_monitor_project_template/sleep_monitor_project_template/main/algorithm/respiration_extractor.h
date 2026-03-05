/**
 * @file respiration_extractor.h
 * @brief Respiration Signal Extractor Header
 */

#ifndef RESPIRATION_EXTRACTOR_H
#define RESPIRATION_EXTRACTOR_H

#include "stdint.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RESPIRATION_SAMPLE_RATE     100.0f  // Hz
#define RESPIRATION_LOWCUT          0.1f    // Hz (6 BPM)
#define RESPIRATION_HIGHCUT         0.5f    // Hz (30 BPM)

/**
 * @brief Extract respiration signal from CSI data
 * 
 * @param csi_amplitude CSI amplitude data
 * @param len Data length
 * @param respiration_signal Output respiration signal
 */
void respiration_extract_signal(float *csi_amplitude, uint32_t len, float *respiration_signal);

/**
 * @brief Calculate respiration rate from signal
 * 
 * @param respiration_signal Respiration signal
 * @param len Signal length
 * @return float Respiration rate in breaths per minute
 */
float respiration_calculate_rate(float *respiration_signal, uint32_t len);

/**
 * @brief Bandpass filter for respiration frequency range
 * 
 * @param input Input signal
 * @param output Filtered output
 * @param len Signal length
 * @param lowcut Low cutoff frequency
 * @param highcut High cutoff frequency
 * @param fs Sample rate
 */
void respiration_bandpass_filter(float *input, float *output, uint32_t len,
                                  float lowcut, float highcut, float fs);

#ifdef __cplusplus
}
#endif

#endif /* RESPIRATION_EXTRACTOR_H */
