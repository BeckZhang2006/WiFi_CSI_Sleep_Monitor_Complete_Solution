/**
 * @file data_buffer.c
 * @brief Circular Data Buffer Implementation
 */

#include "data_buffer.h"
#include "string.h"

esp_err_t data_buffer_init(data_buffer_t *buffer)
{
    if (buffer == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    memset(buffer->data, 0, DATA_BUFFER_SIZE);
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    
    return ESP_OK;
}

esp_err_t data_buffer_write(data_buffer_t *buffer, uint8_t *data, uint32_t len)
{
    if (buffer == NULL || data == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    
    if (len > DATA_BUFFER_SIZE - buffer->count) {
        return ESP_ERR_NO_MEM;  // Not enough space
    }
    
    for (uint32_t i = 0; i < len; i++) {
        buffer->data[buffer->head] = data[i];
        buffer->head = (buffer->head + 1) % DATA_BUFFER_SIZE;
        buffer->count++;
    }
    
    return ESP_OK;
}

uint32_t data_buffer_read(data_buffer_t *buffer, uint8_t *data, uint32_t len)
{
    if (buffer == NULL || data == NULL) {
        return 0;
    }
    
    uint32_t read_len = (len < buffer->count) ? len : buffer->count;
    
    for (uint32_t i = 0; i < read_len; i++) {
        data[i] = buffer->data[buffer->tail];
        buffer->tail = (buffer->tail + 1) % DATA_BUFFER_SIZE;
        buffer->count--;
    }
    
    return read_len;
}

uint32_t data_buffer_available(data_buffer_t *buffer)
{
    if (buffer == NULL) {
        return 0;
    }
    
    return buffer->count;
}

void data_buffer_clear(data_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }
    
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}
