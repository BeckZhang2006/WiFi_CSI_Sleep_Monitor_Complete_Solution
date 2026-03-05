/**
 * @file csi_collector.c
 * @brief CSI Data Collector Implementation
 */

#include "csi_collector.h"
#include "esp_log.h"
#include "math.h"

static const char *TAG = "CSI_COLLECTOR";

static QueueHandle_t csi_queue = NULL;

// CSI callback function
static void csi_callback(void *ctx, wifi_csi_info_t *data)
{
    if (data == NULL || csi_queue == NULL) {
        return;
    }
    
    csi_raw_data_t csi_data;
    csi_data.timestamp = esp_timer_get_time();
    csi_data.type = data->type;
    csi_data.seq = data->seq;
    memcpy(csi_data.mac, data->mac, 6);
    csi_data.rssi = data->rssi;
    csi_data.rate = data->rate;
    csi_data.noise_floor = data->noise_floor;
    csi_data.fft_gain = data->fft_gain;
    csi_data.agc_gain = data->agc_gain;
    csi_data.channel = data->channel;
    csi_data.len = data->len;
    
    // Copy CSI data
    uint16_t copy_len = data->len < CSI_MAX_SUBCARRIERS * 2 ? data->len : CSI_MAX_SUBCARRIERS * 2;
    memcpy(csi_data.data, data->buf, copy_len);
    
    // Send to queue
    BaseType_t ret = xQueueSendFromISR(csi_queue, &csi_data, NULL);
    if (ret != pdTRUE) {
        ESP_LOGW(TAG, "CSI queue full, dropping data");
    }
}

esp_err_t csi_collector_init(void)
{
    ESP_LOGI(TAG, "Initializing CSI collector");
    
    // Create CSI data queue
    csi_queue = xQueueCreate(CSI_QUEUE_SIZE, sizeof(csi_raw_data_t));
    if (csi_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create CSI queue");
        return ESP_FAIL;
    }
    
    // Register CSI callback
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(csi_callback, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));
    
    ESP_LOGI(TAG, "CSI collector initialized");
    return ESP_OK;
}

esp_err_t csi_collector_get_data(csi_raw_data_t *data, TickType_t timeout)
{
    if (csi_queue == NULL || data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    if (xQueueReceive(csi_queue, data, timeout) == pdTRUE) {
        return ESP_OK;
    }
    
    return ESP_ERR_TIMEOUT;
}

esp_err_t csi_collector_process_data(csi_raw_data_t *raw, csi_processed_data_t *processed)
{
    if (raw == NULL || processed == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    processed->timestamp = raw->timestamp;
    processed->num_subcarriers = raw->len / 2;
    
    if (processed->num_subcarriers > CSI_MAX_SUBCARRIERS) {
        processed->num_subcarriers = CSI_MAX_SUBCARRIERS;
    }
    
    // Calculate amplitude and phase from raw CSI data
    for (uint16_t i = 0; i < processed->num_subcarriers; i++) {
        int8_t imag = raw->data[i * 2];
        int8_t real = raw->data[i * 2 + 1];
        
        processed->amplitude[i] = sqrtf((float)(imag * imag + real * real));
        processed->phase[i] = atan2f((float)imag, (float)real);
    }
    
    return ESP_OK;
}
