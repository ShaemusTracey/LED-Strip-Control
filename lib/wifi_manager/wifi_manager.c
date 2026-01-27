/////////////////// Libraries //////////////////
#include <string.h>
#include <stdbool.h>
#include "wifi_manager.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

/////////////////// Initializations and Global Variables //////////////////
#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_FAIL_BIT       BIT1
#define MAX_RETRY_N         5

static const char *TAG = "WIFI";            // Log Tag
static EventGroupHandle_t wifiEventGroup;   // Event Group to hold WiFi Connected/Failed Bits
static esp_netif_t *netif = NULL;           // Network Interface Object
static char ipAddress[16] = {0};            // IP Address String
static uint8_t retryCount = 0;              // WiFi Connection Attempts Count
static bool wifiInit = false;               // Prevent Recalling init() >1

/**
 * @brief WiFi Event Handler
 *        
 *        Initializes WiFi driver and connects to a WiFi network as a station. Acts as event handler for all WiFi and IP events that occur.
 *        Sets bits within event group that are used as flags/return variables throughout library. 
 * 
 * @param arg Any additional information outside of eventData 
 * @param eventBase Category/Type of event
 * @param eventID Number ID of event
 * @param eventData Extra infomration about the event
 * @note  Private handler within wifi_manager Library
 */
static void wifiEventHandler(void *arg, esp_event_base_t eventBase, int32_t eventID, void *eventData){
    // Connect to WiFi Access Point once WiFi is Started 
    if(eventBase == WIFI_EVENT && eventID == WIFI_EVENT_STA_START){
        esp_wifi_connect();
        ESP_LOGI(TAG, "Wifi started, connecting...");
    }
    // Retry Connecting to WiFi Access Point if Connection Failed
    else if(eventBase == WIFI_EVENT && eventID == WIFI_EVENT_STA_DISCONNECTED){
        // Retry Attempts
        if(retryCount < MAX_RETRY_N){
            esp_wifi_connect();
            retryCount++;
            ESP_LOGW(TAG, "Retry connecting %d/%d",retryCount, MAX_RETRY_N);
        }
        // Failed Max Connection Attempts
        else{
            xEventGroupSetBits(wifiEventGroup,WIFI_FAIL_BIT);                           // Set Event Group Bit
            ESP_LOGE(TAG, "Failed to connect to wifi after %d atempts.", MAX_RETRY_N);
        }
    }
    // Connected to WiFi Access Point and Received IP Address
    else if (eventBase == IP_EVENT && eventID == IP_EVENT_STA_GOT_IP){
        ip_event_got_ip_t *event = (ip_event_got_ip_t*)eventData;                       // Cast eventData to Correct Type
        snprintf(ipAddress, sizeof(ipAddress), IPSTR, IP2STR(&event->ip_info.ip));      // Copy IP Address to Local Variable
        retryCount = 0;                                                                 // Reset Connection Attempts Counter
        xEventGroupSetBits(wifiEventGroup, WIFI_CONNECTED_BIT);                         // Set Event Group Bit
    }
}

esp_err_t wifiStationInit(const char *ssid, const char *password){
    if (!wifiInit) {
        // Create Event Group
        wifiEventGroup = xEventGroupCreate();

        // Event Group Error Checking
        if(wifiEventGroup == NULL){
            ESP_LOGE(TAG, "Failed to create event group!");
            return ESP_ERR_NO_MEM;
        }

        // Networking Infastructure    
        ESP_ERROR_CHECK(esp_netif_init());                  // Initialize Network Stack - Abstraction Layer for TCP/IP Stack
        ESP_ERROR_CHECK(esp_event_loop_create_default());   // Create Default Event Loop to handel WiFi/IP Events
        netif = esp_netif_create_default_wifi_sta();        // Create Network Interface Object for WiFi Station Mode

        // Initialize WiFi Driver
        wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
        ESP_ERROR_CHECK(esp_wifi_init(&cfg));

        // Register Event Callbacks
        esp_event_handler_instance_t instance_wifi_event;
        esp_event_handler_instance_t instance_got_ip;
        ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifiEventHandler, NULL, &instance_wifi_event));  // Any WiFi Event
        ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifiEventHandler, NULL, &instance_got_ip));     // IP Obtained Event
        wifiInit = true;
    }
    // Configure WiFi Connection Settings
    wifi_config_t wifiConfig = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };

    // Write WiFi SSID and Password to Configuration Members
    strncpy((char *)wifiConfig.sta.ssid, ssid, sizeof(wifiConfig.sta.ssid) - 1);
    strncpy((char *)wifiConfig.sta.password, password, sizeof(wifiConfig.sta.password) - 1);

    // Setup WiFi and Start
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));                  // Station Mode
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifiConfig));     // WiFi Connection Settings
    ESP_ERROR_CHECK(esp_wifi_start());                                  // Start WiFi Station
    ESP_LOGI(TAG, "Connecting to SSID: %s", ssid);

    // Wait for Connection Result
    EventBits_t bits = xEventGroupWaitBits(wifiEventGroup, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

    // Return Connection Result
    if (bits & WIFI_CONNECTED_BIT) {
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        esp_wifi_stop();
        return ESP_FAIL;
    }
    return ESP_ERR_INVALID_STATE;   // Should Not Reach Line
}

bool wifiConnected(void) {
    if (xEventGroupGetBits(wifiEventGroup) & WIFI_CONNECTED_BIT) {
        return true;
    }
    else{
        return false;
    }
}

const char* getWifiIP(void) {
    return ipAddress;
}