/**
 * @file csi_preprocessor.c
 * @brief CSI Data Preprocessor Implementation
 */

#include "csi_preprocessor.h"
#include "esp_log.h"
#include "math.h"
#include "string.h"

static const char *TAG = "CSI_PREPROCESSOR";

esp_err_t preprocess_csi_data(csi_raw_data_t *raw, csi_processed_data_t *processed)
{
    if (raw == NULL || processed == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    processed->timestamp = raw->timestamp;
    processed->num_subcarriers = raw->len / 2;
    
    if (processed->num_subcarriers > CSI_MAX_SUBCARRIERS) {
        processed->num_subcarriers = CSI_MAX_SUBCARRIERS;
    }
    
    // Calculate amplitude and phase
    for (uint16_t i = 0; i < processed->num_subcarriers; i++) {
        int8_t imag = raw->data[i * 2];
        int8_t real = raw->data[i * 2 + 1];
        
        processed->amplitude[i] = sqrtf((float)(imag * imag + real * real));
        processed->phase[i] = atan2f((float)imag, (float)real);
    }
    
    // Unwrap phase
    preprocess_unwrap_phase(processed->phase, processed->num_subcarriers);
    
    return ESP_OK;
}

void preprocess_hampel_filter(float *data, uint32_t len, uint32_t window_size, float n_sigma)
{
    if (data == NULL || len == 0 || window_size == 0) {
        return;
    }
    
    float filtered[len];
    memcpy(filtered, data, len * sizeof(float));
    
    uint32_t half_window = window_size / 2;
    
    for (uint32_t i = half_window; i < len - half_window; i++) {
        // Extract window
        float window[window_size];
        for (uint32_t j = 0; j < window_size; j++) {
            window[j] = data[i - half_window + j];
        }
        
        // Calculate median
        // Simple bubble sort for small windows
        for (uint32_t m = 0; m < window_size - 1; m++) {
            for (uint32_t n = 0; n < window_size - m - 1; n++) {
                if (window[n] > window[n + 1]) {
                    float temp = window[n];
                    window[n] = window[n + 1];
                    window[n + 1] = temp;
                }
            }
        }
        float median = window[window_size / 2];
        
        // Calculate MAD (Median Absolute Deviation)
        float abs_dev[window_size];
        for (uint32_t j = 0; j < window_size; j++) {
            abs_dev[j] = fabsf(window[j] - median);
        }
        
        // Sort abs_dev
        for (uint32_t m = 0; m < window_size - 1; m++) {
            for (uint32_t n = 0; n < window_size - m - 1; n++) {
                if (abs_dev[n] > abs_dev[n + 1]) {
                    float temp = abs_dev[n];
                    abs_dev[n] = abs_dev[n + 1];
                    abs_dev[n + 1] = temp;
                }
            }
        }
        float mad = abs_dev[window_size / 2];
        
        // Calculate threshold
        float threshold = n_sigma * 1.4826f * mad;
        
        // Replace outlier
        if (fabsf(data[i] - median) > threshold) {
            filtered[i] = median;
        }
    }
    
    memcpy(data, filtered, len * sizeof(float));
}

void preprocess_select_subcarriers(csi_processed_data_t *csi_data,
                                    uint16_t *selected_indices,
                                    uint16_t *num_selected,
                                    uint16_t n_select)
{
    if (csi_data == NULL || selected_indices == NULL || num_selected == NULL) {
        return;
    }
    
    // Calculate variance for each subcarrier
    float variances[CSI_MAX_SUBCARRIERS];
    
    for (uint16_t i = 0; i < csi_data->num_subcarriers; i++) {
        variances[i] = csi_data->amplitude[i];
    }
    
    // Select top n_select subcarriers with highest variance
    *num_selected = (n_select < csi_data->num_subcarriers) ? n_select : csi_data->num_subcarriers;
    
    for (uint16_t i = 0; i < *num_selected; i++) {
        float max_var = -1.0f;
        uint16_t max_idx = 0;
        
        for (uint16_t j = 0; j < csi_data->num_subcarriers; j++) {
            bool already_selected = false;
            for (uint16_t k = 0; k < i; k++) {
                if (selected_indices[k] == j) {
                    already_selected = true;
                    break;
                }
            }
            
            if (!already_selected && variances[j] > max_var) {
                max_var = variances[j];
                max_idx = j;
            }
        }
        
        selected_indices[i] = max_idx;
    }
}

void preprocess_unwrap_phase(float *phase, uint32_t len)
{
    if (phase == NULL || len < 2) {
        return;
    }
    
    float cumsum = 0.0f;
    float prev_phase = phase[0];
    
    for (uint32_t i = 1; i < len; i++) {
        float diff = phase[i] - prev_phase;
        
        // Detect 2*pi jumps
        if (diff > M_PI) {
            cumsum -= 2 * M_PI;
        } else if (diff < -M_PI) {
            cumsum += 2 * M_PI;
        }
        
        phase[i] += cumsum;
        prev_phase = phase[i] - cumsum;
    }
}
