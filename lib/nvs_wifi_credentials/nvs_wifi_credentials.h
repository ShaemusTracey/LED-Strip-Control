#ifndef NVS_WIFI_CREDENTIALS_H
#define NVS_WIFI_CREDENTIALS_H

#include "esp_err.h"
#include <stddef.h>

// Save WiFi Credentials to NVS
esp_err_t nvsSaveWifiCredentials(const char *ssid, const char *password);

// Load WiFi Credentials from NVS
// Returns ESP_OK if found, ESP_ERR_NVS_NOT_FOUND if not 
esp_err_t nvs_LoadWifiCredentials(char *ssid, size_t ssid_len, char *password, size_t pass_len);

// Clear Saved WiFi Credentials
esp_err_t nvsClearWifiCredentials(void);

#endif