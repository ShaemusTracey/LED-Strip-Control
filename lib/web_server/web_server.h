#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include "esp_err.h"
#include <stdint.h>

typedef void(*colourChangeCallback_t)(uint8_t red, uint8_t green, uint8_t blue);

esp_err_t webserverStart(colourChangeCallback_t callback);

void webserverStop(void);

void webserverBroadcastColour(uint8_t red, uint8_t green, uint8_t blue);

#endif