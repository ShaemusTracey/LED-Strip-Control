#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Callback Function
 * 
 *        Pointer to function within main that can update system state based off user input.
 * 
 * @param red Channel value (0-255)
 * @param green Channel value (0-255)
 * @param blue Channel value (0-255)
 */
typedef void(*colourChangeCallback_t)(uint8_t red, uint8_t green, uint8_t blue);

/**
 * @brief Start Web Server
 * 
 *        Configures and starts webserver as WebSocket, assigns static callback fucntion, and registers handler functions for both
 *        root and WebSocket uri's. 
 * 
 * @param callback Pointer to function used to send RGB data obtained from server
 */
esp_err_t webserverStart(colourChangeCallback_t callback);

/**
 * @brief Broadcast Colour Updates
 * 
 *        Broadcasts colour update to all active clients connected to web server to update the current state of the system.
 * 
 * @param red Channel value (0-255)
 * @param green Channel value (0-255)
 * @param blue Channel value (0-255)
 * @note  Fucntion is intended to be invoked by callback function within main
 */
void webserverBroadcastColour(uint8_t red, uint8_t green, uint8_t blue);

/**
 * @brief Stop Web Server
 * 
 *        Deallocates/delete memory and resources used by web server.
 */
void webserverStop(void);

#endif