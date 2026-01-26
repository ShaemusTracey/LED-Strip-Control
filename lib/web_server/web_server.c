/////////////////// Libraries //////////////////
#include <string.h>
#include "web_server.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"
#include "server_content.h"

/////////////////// Initializations and Global Variables //////////////////
static const char *TAG = "WEBSERVER";                   // Log Tag
static httpd_handle_t server = NULL;
static colourChangeCallback_t userCallback = NULL;      
static uint8_t red = 0;
static uint8_t green = 0;
static uint8_t blue = 0;

static esp_err_t root_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, index_html, HTTPD_RESP_USE_STRLEN);  // ← index_html comes from web_content.h
    return ESP_OK;
}

// WebSocket handler - called when WebSocket messages arrive
static esp_err_t wsHandler(httpd_req_t *req) {
    if (req->method == HTTP_GET) {
        ESP_LOGI(TAG, "WebSocket handshake");
        return ESP_OK;
    }
    
    // WebSocket frame received
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    
    // Get frame length
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "httpd_ws_recv_frame failed: %s", esp_err_to_name(ret));
        return ret;
    }
    
    if (ws_pkt.len) {
        // Allocate buffer for payload
        uint8_t *buf = calloc(1, ws_pkt.len + 1);
        if (buf == NULL) {
            ESP_LOGE(TAG, "Failed to allocate memory");
            return ESP_ERR_NO_MEM;
        }
        
        ws_pkt.payload = buf;
        
        // Receive actual frame
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "httpd_ws_recv_frame failed: %s", esp_err_to_name(ret));
            free(buf);
            return ret;
        }
        
        // Null-terminate the string
        buf[ws_pkt.len] = '\0';
        
        ESP_LOGI(TAG, "Received: %s", buf);
        
        // Parse JSON
        cJSON *json = cJSON_Parse((char *)buf);
        if (json != NULL) {
            cJSON *red_obj = cJSON_GetObjectItem(json, "red");
            cJSON *green_obj = cJSON_GetObjectItem(json, "green");
            cJSON *blue_obj = cJSON_GetObjectItem(json, "blue");
            
            // Check the cJSON objects
            if (red_obj && green_obj && blue_obj) {
                // Assign to static variables
                red = red_obj->valueint;
                green = green_obj->valueint;
                blue = blue_obj->valueint;
                
                ESP_LOGI(TAG, "Color: R=%d G=%d B=%d", red, green, blue);
                
                // Call user's callback!
                if (userCallback != NULL) {
                    userCallback(red, green, blue);
                } else {
                    ESP_LOGE(TAG, "Callback is NULL!");
                }
            } else {
                ESP_LOGE(TAG, "Missing JSON fields");
            }
            
            cJSON_Delete(json);
        } else {
            ESP_LOGE(TAG, "JSON parse failed");
        }
        
        free(buf);
    }
    
    return ESP_OK;
}

void webserverBroadcastColour(uint8_t red, uint8_t green, uint8_t blue) {
    if (server == NULL) {
        return;
    }
    
    char json_str[100];
    snprintf(json_str, sizeof(json_str), 
             "{\"red\":%d,\"green\":%d,\"blue\":%d}", 
             red, green, blue);
    
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.payload = (uint8_t *)json_str;
    ws_pkt.len = strlen(json_str);
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    
    ESP_LOGI(TAG, "Broadcast: R=%d G=%d B=%d", red, green, blue);
}

esp_err_t webserverStart(colourChangeCallback_t callback) {
    if (server != NULL) {
        ESP_LOGW(TAG, "Server already running");
        return ESP_OK;
    }
    
    // Store user's callback
    userCallback = callback;
    
    // HTTP server config
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_open_sockets = 7;
    
    // Start server
    esp_err_t ret = httpd_start(&server, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start server: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Register root handler (serves HTML page)
    httpd_uri_t root = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = root_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &root);
    
    // Register WebSocket handler
    httpd_uri_t ws = {
        .uri       = "/ws",
        .method    = HTTP_GET,
        .handler   = wsHandler,
        .user_ctx  = NULL,
        .is_websocket = true
    };
    httpd_register_uri_handler(server, &ws);
    
    ESP_LOGI(TAG, "Web server started");
    return ESP_OK;
}

void webserverStop(void) {
    if (server != NULL) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "Web server stopped");
    }
}