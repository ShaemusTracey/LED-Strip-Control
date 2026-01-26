/////////////////// Libraries //////////////////
#include <string.h>
#include "web_server.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"
#include "server_content.h"

/////////////////// Initializations and Global Variables //////////////////
#define MAX_WS_CLIENTS 5                                        // Maximum Number of Actvie Clients

static const char *TAG = "WEBSERVER";                           // Log Tag
static httpd_handle_t server = NULL;                            // Server Handle       
static int websocket_fd[MAX_WS_CLIENTS] = {-1, -1, -1, -1, -1}; // Client ID     
static uint8_t clientNum = 0;                                   // Number of Active Clients
static colourChangeCallback_t userCallback = NULL;              // Callback Function  
static uint8_t red = 0;                                         // Received Red Value
static uint8_t green = 0;                                       // Received Green Value
static uint8_t blue = 0;                                        // Received Blue Value

/**
 * @brief HTTP GET Handler for Root URL
 * 
 * @param req Pointer to request 
 * @return ESP_OK if successful, ESP Error Constant if not
 * @note  Private handler within web_server Library
 */
static esp_err_t root_handler(httpd_req_t *req) {
    esp_err_t ret;
    ret = httpd_resp_set_type(req, "text/html");                    // Set HTTP Content Type/Subtype
    ret = httpd_resp_send(req, index_html, HTTPD_RESP_USE_STRLEN);  // Send Webpage as Response to HTTP GET Request
    return ret;
}

/**
 * @brief WebSocket Handler
 * 
 *        Handles WebSocket connection handshake, adding them as an active client if they haven't been accounted for, 
 *        and handles incoming JSON messages containing RGB data. Parses JSON message and invokes callback to update RGB values.
 * 
 * @param req Pointer to request 
 * @return ESP_OK if successful, ESP Error Constant if not
 * @note  Private handler within web_server Library
 * @note  Expected JSON format: {"red":0-255,"green":0-255,"blue":0-255}
 */
static esp_err_t wsHandler(httpd_req_t *req) {
    // First Connection, Upgrade to WebSocket Connection
    if (req->method == HTTP_GET) {
        ESP_LOGI(TAG, "WebSocket Handshake.");
        int tempClientNum = httpd_req_to_sockfd(req);
        // Check if Client Already Registered
        for(uint8_t i = 0; i < clientNum; i++) {
            if (tempClientNum == websocket_fd[i]) {
                ESP_LOGI(TAG, "WebSocket fd: %d already exists.", tempClientNum);
                return ESP_OK;
            }
        }
        // Add Client 
        if (clientNum < MAX_WS_CLIENTS) {
            websocket_fd[clientNum] = tempClientNum;
            ESP_LOGI(TAG, "Saved WebSocket fd: %d", websocket_fd[clientNum]);
            clientNum++;
            webserverBroadcastColour(red, green, blue);     // Update Client Server                    
        }
        return ESP_OK;
    }
    
    // Create WebSocket Packet Structure
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));   // Initialize to 0
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;               // Set to Text for JSON
    
    //Receive Data
    // Obtain Frame Length for Allocation
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);                       // Calling w/ max_len as 0 will Assign Frame Size in pkt->len
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "httpd_ws_recv_frame failed: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Allocate Buffer for Paylaod
    if (ws_pkt.len) {                                   // Length>0
        uint8_t *buf = calloc(1, ws_pkt.len + 1);       // Allocate Buffer for Received Bytes and Initialize to 0
        if (buf == NULL) {                              // Ensure Buffer Pointer Exists
            ESP_LOGE(TAG, "Failed to allocate memory.");
            return ESP_ERR_NO_MEM;
        }
        
        // Assign Paylaod Buffer
        ws_pkt.payload = buf;
        
        // Read Data Frame
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);                        // Populate Payload
        if (ret != ESP_OK) {                                                        // Ensure Success
            ESP_LOGE(TAG, "httpd_ws_recv_frame failed: %s", esp_err_to_name(ret));
            free(buf);
            return ret;
        }
        buf[ws_pkt.len] = '\0';             // Null Terminate Buffer for JSON Parsing and Printing
        
        // Parse JSON
        cJSON *json = cJSON_Parse((char *)buf);
        if (json != NULL) {
            cJSON *red_obj = cJSON_GetObjectItem(json, "red");
            cJSON *green_obj = cJSON_GetObjectItem(json, "green");
            cJSON *blue_obj = cJSON_GetObjectItem(json, "blue");
            
            // Check the cJSON Message
            if (red_obj && green_obj && blue_obj) {
                // Assign Sent RGB Values to Static Variables
                red = red_obj->valueint;
                green = green_obj->valueint;
                blue = blue_obj->valueint;
                
                ESP_LOGI(TAG, "Color: R=%d G=%d B=%d", red, green, blue);
                
                // Envoke Callback
                if (userCallback != NULL) {
                    userCallback(red, green, blue);
                } else {
                    ESP_LOGE(TAG, "Callback is NULL!");
                }
            } else {
                ESP_LOGE(TAG, "Missing JSON fields.");
            }

            // Free Memory
            cJSON_Delete(json);
        } else {
            ESP_LOGE(TAG, "JSON parse failed.");
        }
        
        // Free Memory
        free(buf);
    }
    
    return ESP_OK;
}

esp_err_t webserverStart(colourChangeCallback_t callback) {
    // Ensure Server not Initialized
    if (server != NULL) {
        ESP_LOGW(TAG, "Server already running");
        return ESP_OK;
    }
    
    // Assign Callback
    userCallback = callback;
    
    // HTTP Server Config
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_open_sockets = MAX_WS_CLIENTS;
    
    // Start server
    esp_err_t ret = httpd_start(&server, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start server: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Register Root Handler - HTML Webpage
    httpd_uri_t root = {
        .uri       = "/",           // Show Webpage
        .method    = HTTP_GET,      // Request Page Only
        .handler   = root_handler,  // Function holding HTML Page
        .user_ctx  = NULL           // Optional user Data
    };
    ret = httpd_register_uri_handler(server, &root);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register root handler: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Register WebSocket Handler - Only Envoked by Javascript in HTML
    httpd_uri_t ws = {
        .uri       = "/ws",         // Indicate WebSocket
        .method    = HTTP_GET,      // Requests Only
        .handler   = wsHandler,     // Fucntion handling Requests
        .user_ctx  = NULL,          // Optional user Data
        .is_websocket = true        // Indicate WebSocket
    };
    ret = httpd_register_uri_handler(server, &ws);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register rweb socket: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "Web server started");
    return ESP_OK;
}

void webserverBroadcastColour(uint8_t red, uint8_t green, uint8_t blue) {
    // Ensure more than 1 Client and Server Exists
    if ((clientNum <= 1) || (server == NULL)) {
        return;
    }

    // Create JSON Message of Current RGB Values
    char json_str[100];
    snprintf(json_str, sizeof(json_str), "{\"red\":%d,\"green\":%d,\"blue\":%d}", red, green, blue);
    
    // Create WebSocket Packet Structure
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));                   // Initialize to 0
    ws_pkt.payload = (uint8_t *)json_str;                           // Assign JSON Message to Payload
    ws_pkt.len = strlen(json_str);                                  // Payload Length
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;                               // Type

    // Send WebSocket Packet to Active Clients
    ESP_LOGI(TAG, "Number of Expected Clients=%d", clientNum);
    for(uint8_t i = 0; i < clientNum; i++) {
        ESP_LOGI(TAG, "Broadcasting to fd=%d: %s", websocket_fd[i], json_str);
        esp_err_t ret = httpd_ws_send_frame_async(server, websocket_fd[i], &ws_pkt);
        ESP_LOGI(TAG, "Send result: %s", esp_err_to_name(ret));
        // Delete Inactive Clients
        if (ret != ESP_OK) {
            ESP_LOGI(TAG, "Client %d is not connected anymore.", websocket_fd[i]);
            // Update Array
            for(uint8_t j = i; j < (clientNum - 1); j++) {
                websocket_fd[j] = websocket_fd[j+1];
            }
            websocket_fd[clientNum-1] = -1;
            clientNum--;
            i--;
        }
    }
    ESP_LOGI(TAG, "Number of Existing Clients=%d", clientNum);
}

void webserverStop(void) {
    if (server != NULL) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "Web server stopped.");
    }
}