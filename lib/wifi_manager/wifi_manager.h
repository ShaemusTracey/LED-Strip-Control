#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "esp_err.h"
#include <stdbool.h>

esp_err_t wifiStationInit(const char *ssid, const char *password);

bool wifiConnected(void);

const char* getWifiIP(void);

#endif