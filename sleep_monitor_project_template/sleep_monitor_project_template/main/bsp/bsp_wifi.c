/**
 * @file bsp_wifi.c
 * @brief WiFi and CSI Driver Implementation
 */

#include "bsp_wifi.h"
#include "esp_wifi.h"
#include "esp_csi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "freertos/queue.h"

static const char *TAG = "BSP_WIFI";

// CSI data queue
#define CSI_QUEUE_SIZE 100
static QueueHandle_t csi_queue = NULL;

// CSI callback
static esp_wifi_csi_rx_cb_t user_csi_callback = NULL;
static void *user_csi_ctx = NULL;

// Internal CSI callback
static void csi_callback(void *ctx, wifi_csi_info_t *data)
{
    if (data == NULL) {
        return;
    }
    
    ESP_LOGD(TAG, "CSI received: len=%d, rssi=%d, rate=0x%02X", 
             data->len, data->rssi, data->rate);
    
    // Call user callback if set
    if (user_csi_callback != NULL) {
        user_csi_callback(user_csi_ctx, data);
    }
}

// WiFi event handler
static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG, "WiFi STA started");
                break;
            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG, "WiFi connected");
                break;
            case WIFI_EVENT_STA_DISCONNECTED:
                ESP_LOGI(TAG, "WiFi disconnected");
                break;
            default:
                break;
        }
    } else if (event_base == IP_EVENT) {
        switch (event_id) {
            case IP_EVENT_STA_GOT_IP: {
                ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
                ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
                break;
            }
            default:
                break;
        }
    }
}

esp_err_t bsp_wifi_init(void)
{
    esp_err_t ret = ESP_OK;
    
    ESP_LOGI(TAG, "Initializing WiFi...");
    
    // Create CSI queue
    csi_queue = xQueueCreate(CSI_QUEUE_SIZE, sizeof(wifi_csi_info_t));
    if (csi_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create CSI queue");
        return ESP_FAIL;
    }
    
    // 1. Initialize network stack
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    
    // 2. Register event handlers
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, 
                                                &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, 
                                                &wifi_event_handler, NULL));
    
    // 3. Initialize WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    // 4. Configure CSI
    wifi_csi_config_t csi_config = {
        .lltf_en = true,
        .htltf_en = true,
        .stbc_htltf2_en = true,
        .manu_scale = false,
        .shift = 0,
    };
    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(csi_callback, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));
    
    // 5. Configure WiFi mode
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    
    // 6. Configure 5GHz band (channel 36 for 80MHz)
    ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT80));
    ESP_ERROR_CHECK(esp_wifi_set_channel(36, WIFI_SECOND_CHAN_BELOW));
    
    // 7. Start WiFi
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "WiFi initialized successfully");
    ESP_LOGI(TAG, "CSI enabled on 5GHz channel 36, 80MHz bandwidth");
    return ret;
}

esp_err_t bsp_wifi_connect(const char *ssid, const char *password)
{
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "",
            .password = "",
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);
    
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_connect());
    
    ESP_LOGI(TAG, "Connecting to %s...", ssid);
    return ESP_OK;
}

esp_err_t bsp_wifi_set_csi_callback(esp_wifi_csi_rx_cb_t callback, void *ctx)
{
    user_csi_callback = callback;
    user_csi_ctx = ctx;
    return ESP_OK;
}

esp_err_t bsp_wifi_set_csi_enabled(bool enable)
{
    ESP_ERROR_CHECK(esp_wifi_set_csi(enable));
    ESP_LOGI(TAG, "CSI %s", enable ? "enabled" : "disabled");
    return ESP_OK;
}
