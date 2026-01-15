#include "wifi_manager.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include <string.h>

static const char *TAG = "WIFI";

static EventGroupHandle_t wifiEventGroup;

static esp_netif_t *netif = NULL;

static char ipAddress[16] = {0};

#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_FAIL_BIT       BIT1
#define MAX_RETRY_N         5
static uint8_t retryCount = 0;

static void wifiEventHandler(void *arg, esp_event_base_t eventBase, int32_t eventID, void *eventData){
    if(eventBase == WIFI_EVENT && eventID == WIFI_EVENT_STA_START){
        esp_wifi_connect();
        ESP_LOGI(TAG, "Wifi started, connecting...");
    }
    else if(eventBase == WIFI_EVENT && eventID == WIFI_EVENT_STA_DISCONNECTED){
        if(retryCount < MAX_RETRY_N){
            esp_wifi_connect();
            retryCount++;
            ESP_LOGW(TAG, "Retry connecting %d/%d",retryCount, MAX_RETRY_N);
        }
        else{
            xEventGroupSetBits(wifiEventGroup,WIFI_FAIL_BIT);
            ESP_LOGE(TAG, "Failed to connect to wifi after %d atempts.", MAX_RETRY_N);
        }
    }
    else if (eventBase == IP_EVENT && eventID == IP_EVENT_STA_GOT_IP){
        ip_event_got_ip_t *event = (ip_event_got_ip_t*)eventData;
        snprintf(ipAddress, sizeof(ipAddress), IPSTR, IP2STR(&event->ip_info.ip));
        retryCount = 0;
        xEventGroupSetBits(wifiEventGroup, WIFI_CONNECTED_BIT);
    }
}

esp_err_t wifiStationInit(const char *ssid, const char *password){
    // Setup Event Group
    wifiEventGroup = xEventGroupCreate();

    // Event Group Error Checking
    if(wifiEventGroup == NULL){
        ESP_LOGE(TAG, "Failed to create event group!");
        return ESP_ERR_NO_MEM;
    }

    
    ESP_ERROR_CHECK(esp_netif_init());                  // Setup network Stack - Abstraction Layer for TCP/IP Stack
    ESP_ERROR_CHECK(esp_event_loop_create_default());   // Create Event Loop
    netif = esp_netif_create_default_wifi_sta();        // Create Network Interface Object for WiFi Station Mode

    // Initialize WiFi Driver
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register Event Callbacks
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifiEventHandler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifiEventHandler, NULL, &instance_got_ip));

    // Configure WiFi
    wifi_config_t wifiConfig = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    strncpy((char *)wifiConfig.sta.ssid, ssid, sizeof(wifiConfig.sta.ssid) - 1);
    strncpy((char *)wifiConfig.sta.password, password, sizeof(wifiConfig.sta.password) - 1);

    // Setup WiFi and Start
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifiConfig));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "Connecting to SSID: %s", ssid);

    // Wait for Connection Result
    EventBits_t bits = xEventGroupWaitBits (wifiEventGroup, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

    // Return Connection Result
    if (bits & WIFI_CONNECTED_BIT) {
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        return ESP_FAIL;
    }

    return ESP_ERR_TIMEOUT;
}

bool wifiConnected(void) {
    if (!wifiEventGroup) {
        return false;
    }
    return (xEventGroupGetBits(wifiEventGroup) & WIFI_CONNECTED_BIT) != 0;
}

const char* getWifiIP(void) {
    return ipAddress;
}