/**
 * @file bsp_wifi.h
 * @brief WiFi and CSI Driver Header
 */

#ifndef BSP_WIFI_H
#define BSP_WIFI_H

#include "esp_err.h"
#include "esp_wifi.h"
#include "esp_csi.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize WiFi and CSI
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t bsp_wifi_init(void);

/**
 * @brief Connect to WiFi network
 * 
 * @param ssid Network SSID
 * @param password Network password
 * @return esp_err_t ESP_OK on success
 */
esp_err_t bsp_wifi_connect(const char *ssid, const char *password);

/**
 * @brief Set CSI callback function
 * 
 * @param callback CSI callback function
 * @param ctx User context
 * @return esp_err_t ESP_OK on success
 */
esp_err_t bsp_wifi_set_csi_callback(esp_wifi_csi_rx_cb_t callback, void *ctx);

/**
 * @brief Enable/disable CSI collection
 * 
 * @param enable true to enable, false to disable
 * @return esp_err_t ESP_OK on success
 */
esp_err_t bsp_wifi_set_csi_enabled(bool enable);

#ifdef __cplusplus
}
#endif

#endif /* BSP_WIFI_H */
