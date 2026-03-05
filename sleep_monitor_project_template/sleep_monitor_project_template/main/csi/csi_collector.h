/**
 * @file csi_collector.h
 * @brief CSI Data Collector Header
 */

#ifndef CSI_COLLECTOR_H
#define CSI_COLLECTOR_H

#include "esp_err.h"
#include "esp_wifi.h"
#include "esp_csi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CSI_MAX_SUBCARRIERS     256
#define CSI_QUEUE_SIZE          100

// CSI raw data structure
typedef struct {
    uint32_t timestamp;
    uint8_t type;
    uint16_t seq;
    uint8_t mac[6];
    int8_t rssi;
    uint8_t rate;
    int8_t noise_floor;
    uint8_t fft_gain;
    uint8_t agc_gain;
    uint8_t channel;
    uint16_t len;
    int8_t data[CSI_MAX_SUBCARRIERS * 2];
} csi_raw_data_t;

// CSI processed data structure
typedef struct {
    uint32_t timestamp;
    uint16_t num_subcarriers;
    float amplitude[CSI_MAX_SUBCARRIERS];
    float phase[CSI_MAX_SUBCARRIERS];
} csi_processed_data_t;

/**
 * @brief Initialize CSI collector
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t csi_collector_init(void);

/**
 * @brief Get CSI data from queue
 * 
 * @param data Pointer to store CSI data
 * @param timeout Timeout in ticks
 * @return esp_err_t ESP_OK on success, ESP_ERR_TIMEOUT if timeout
 */
esp_err_t csi_collector_get_data(csi_raw_data_t *data, TickType_t timeout);

/**
 * @brief Process raw CSI data
 * 
 * @param raw Raw CSI data
 * @param processed Processed CSI data
 * @return esp_err_t ESP_OK on success
 */
esp_err_t csi_collector_process_data(csi_raw_data_t *raw, csi_processed_data_t *processed);

#ifdef __cplusplus
}
#endif

#endif /* CSI_COLLECTOR_H */
