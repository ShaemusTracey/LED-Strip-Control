#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>
#include "esp_err.h"

/**
 * @brief Initialize WiFi Station and Connect to Network
 *        
 *        Initializes the WiFi driver, network stack, and event loop, then attempts to connect to the specified WiFi network as a station (client). 
 *        Registers event handlers to manage connection state and retries.
 * 
 * @param  ssid Pointer to ssid string
 * @param  password Pointer to password string
 * @return ESP_OK if connection successful and IP address obtained, ESP_FAIL if connection failed after MAX_RETRY_N attempts and
 *         ESP_ERR_NO_MEM if event group creation failed
 * @note This function blocks until WiFi connection either succeeds or fails
 * @note Automatically retries connection up to MAX_RETRY_N times on failure
 */
esp_err_t wifiStationInit(const char *ssid, const char *password);

/**
 * @brief Check if Connected to WiFi
 *        
 * @return True if connected to WiFi, Flase if not
 */
bool wifiConnected(void);

/**
 * @brief Obtain IP Address
 *        
 * @return Pointer to string holding IP address
 */
const char* getWifiIP(void);

#endif