#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <stdint.h>
#include "esp_err.h"

typedef void(*colourChangeCallback_t)(uint8_t red, uint8_t green, uint8_t blue);

void webserverBroadcastColour(uint8_t red, uint8_t green, uint8_t blue);

esp_err_t webserverStart(colourChangeCallback_t callback);

void webserverStop(void);

#endif