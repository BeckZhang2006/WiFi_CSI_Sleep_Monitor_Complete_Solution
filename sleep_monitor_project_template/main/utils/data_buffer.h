/**
 * @file data_buffer.h
 * @brief Circular Data Buffer Header
 */

#ifndef DATA_BUFFER_H
#define DATA_BUFFER_H

#include "stdint.h"
#include "stdbool.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DATA_BUFFER_SIZE    10240  // 10KB buffer

// Circular buffer structure
typedef struct {
    uint8_t data[DATA_BUFFER_SIZE];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
} data_buffer_t;

/**
 * @brief Initialize data buffer
 * 
 * @param buffer Buffer structure
 * @return esp_err_t ESP_OK on success
 */
esp_err_t data_buffer_init(data_buffer_t *buffer);

/**
 * @brief Write data to buffer
 * 
 * @param buffer Buffer structure
 * @param data Data to write
 * @param len Data length
 * @return esp_err_t ESP_OK on success
 */
esp_err_t data_buffer_write(data_buffer_t *buffer, uint8_t *data, uint32_t len);

/**
 * @brief Read data from buffer
 * 
 * @param buffer Buffer structure
 * @param data Buffer to store read data
 * @param len Number of bytes to read
 * @return uint32_t Number of bytes actually read
 */
uint32_t data_buffer_read(data_buffer_t *buffer, uint8_t *data, uint32_t len);

/**
 * @brief Get available data count
 * 
 * @param buffer Buffer structure
 * @return uint32_t Available data count
 */
uint32_t data_buffer_available(data_buffer_t *buffer);

/**
 * @brief Clear buffer
 * 
 * @param buffer Buffer structure
 */
void data_buffer_clear(data_buffer_t *buffer);

#ifdef __cplusplus
}
#endif

#endif /* DATA_BUFFER_H */
