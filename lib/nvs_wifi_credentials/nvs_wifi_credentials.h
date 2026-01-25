#ifndef NVS_WIFI_CREDENTIALS_H
#define NVS_WIFI_CREDENTIALS_H

/////////////////// Libraries //////////////////
#include <stddef.h>
#include "esp_err.h"

/**
 * @brief  Save WiFi Credentials to NVS
 * 
 * @param  ssid Pointer to ssid string
 * @param  password Pointer to password string
 * @return ESP_OK if credentials successfuly saved, error code if not 
 */
esp_err_t nvsSaveWifiCredentials(const char *ssid, const char *password);

/**
 * @brief  Load WiFi Credentials to NVS
 * 
 * @param  ssid Pointer to store saved ssid
 * @param  ssidLen Max size of saved ssid
 * @param  password Pointer to store saved password
 * @param  passwordLen Max size of saved password
 * @return ESP_OK if WiFi credentials found, ESP_ERR_NVS_NOT_FOUND if not 
 * @note   Configured to have 1 set of WiFi credentials in NVS
 */
esp_err_t nvs_LoadWifiCredentials(char *ssid, size_t ssidLen, char *password, size_t passLen);

/**
 * @brief Clear Saved WiFi Credentials
 * 
 * @return ESP_OK if credentials successfuly saved, error code if not 
 */
esp_err_t nvsClearWifiCredentials(void);

#endif