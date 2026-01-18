#include "web_server.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "WEBSERVER";

static httpd_handle_t server = NULL;

static colourChangeCallback_t userCallback = NULL;

static uint8_t red = 0;
static uint8_t green = 0;
static uint8_t blue = 0;

// The webpage HTML (embedded)
static const char index_html[] = 
"<!DOCTYPE html>"
"<html>"
"<head>"
"    <meta name='viewport' content='width=device-width, initial-scale=1'>"
"    <title>LED Controller</title>"
"    <style>"
"        body {"
"            font-family: Arial, sans-serif;"
"            text-align: center;"
"            margin: 50px;"
"            background: #1a1a1a;"
"            color: white;"
"        }"
"        h1 { color: #4CAF50; }"
"        .color-preview {"
"            width: 200px;"
"            height: 200px;"
"            margin: 20px auto;"
"            border: 3px solid white;"
"            border-radius: 10px;"
"        }"
"        input[type='range'] {"
"            width: 300px;"
"            margin: 10px;"
"        }"
"        .slider-container {"
"            margin: 20px;"
"        }"
"        label {"
"            display: inline-block;"
"            width: 80px;"
"            text-align: right;"
"            margin-right: 10px;"
"        }"
"        #status {"
"            margin: 20px;"
"            padding: 10px;"
"            background: #333;"
"            border-radius: 5px;"
"        }"
"    </style>"
"</head>"
"<body>"
"    <h1>ESP32 LED Controller</h1>"
"    <div id='status'>Connecting...</div>"
"    <div class='color-preview' id='preview'></div>"
"    <div class='slider-container'>"
"        <label>Red:</label>"
"        <input type='range' id='red' min='0' max='255' value='0'>"
"        <span id='red-val'>0</span>"
"    </div>"
"    <div class='slider-container'>"
"        <label>Green:</label>"
"        <input type='range' id='green' min='0' max='255' value='0'>"
"        <span id='green-val'>0</span>"
"    </div>"
"    <div class='slider-container'>"
"        <label>Blue:</label>"
"        <input type='range' id='blue' min='0' max='255' value='0'>"
"        <span id='blue-val'>0</span>"
"    </div>"
"    <script>"
"        const ws = new WebSocket('ws://' + window.location.host + '/ws');"
"        "
"        ws.onopen = () => {"
"            document.getElementById('status').textContent = 'Connected';"
"            document.getElementById('status').style.background = '#2d5016';"
"        };"
"        "
"        ws.onclose = () => {"
"            document.getElementById('status').textContent = 'Disconnected';"
"            document.getElementById('status').style.background = '#501616';"
"        };"
"        "
"        ws.onmessage = (event) => {"
"            const data = JSON.parse(event.data);"
"            updateSliders(data.red, data.green, data.blue);"
"        };"
"        "
"        function updateSliders(r, g, b) {"
"            document.getElementById('red').value = r;"
"            document.getElementById('green').value = g;"
"            document.getElementById('blue').value = b;"
"            document.getElementById('red-val').textContent = r;"
"            document.getElementById('green-val').textContent = g;"
"            document.getElementById('blue-val').textContent = b;"
"            document.getElementById('preview').style.background = 'rgb('+r+','+g+','+b+')';"
"        }"
"        "
"        function sendColor() {"
"            const r = parseInt(document.getElementById('red').value);"
"            const g = parseInt(document.getElementById('green').value);"
"            const b = parseInt(document.getElementById('blue').value);"
"            ws.send(JSON.stringify({red: r, green: g, blue: b}));"
"            updateSliders(r, g, b);"
"        }"
"        "
"        document.getElementById('red').oninput = sendColor;"
"        document.getElementById('green').oninput = sendColor;"
"        document.getElementById('blue').oninput = sendColor;"
"    </script>"
"</body>"
"</html>";

static esp_err_t root_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, index_html, HTTPD_RESP_USE_STRLEN);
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
            cJSON *red = cJSON_GetObjectItem(json, "red");
            cJSON *green = cJSON_GetObjectItem(json, "green");
            cJSON *blue = cJSON_GetObjectItem(json, "blue");
            
            if (red && green && blue) {
                red = red->valueint;
                green = green->valueint;
                blue = blue->valueint;
                
                ESP_LOGI(TAG, "Color: R=%d G=%d B=%d", red, green, blue);
                
                // Call user's callback!
                if (userCallback != NULL) {
                    user_callback(red, green, blue);
                }
            }
            
            cJSON_Delete(json);
        }
        
        free(buf);
    }
    
    return ESP_OK;
}

void webserverBroadcastColour(uint8_t red, uint8_t green, uint8_t blue) {
    if (server == NULL) {
        return;  // Server not running
    }
    
    // Update stored state
    red = red;
    green = green;
    blue = blue;
    
    // Create JSON string
    char json_str[100];
    snprintf(json_str, sizeof(json_str), 
             "{\"red\":%d,\"green\":%d,\"blue\":%d}", 
             red, green, blue);
    
    // Prepare WebSocket frame
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.payload = (uint8_t *)json_str;
    ws_pkt.len = strlen(json_str);
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    
    // Send to all clients
    size_t clients = max_clients;
    for (size_t i = 0; i < clients; i++) {
        int client_fd = httpd_get_client_fd_from_sockfd(server, i);
        if (client_fd > 0) {
            httpd_ws_send_frame_async(server, client_fd, &ws_pkt);
        }
    }
    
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