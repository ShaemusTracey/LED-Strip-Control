/////////////////// Libraries //////////////////
#include "nvs_wifi_credentials.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

/////////////////// Initializations and Global Variables //////////////////
#define NVS_NAMESPACE "wifi_cred"
#define NVS_SSID_KEY "ssid"
#define NVS_PASS_KEY "password"

// Log Tag
static const char *TAG = "NVS_CRED";

esp_err_t nvsSaveWifiCredentials(const char *ssid, const char *password) {
    // Variables
    nvs_handle_t handle;    // Handle to NVS Namespace
    esp_err_t err;          // ESP Error Constant
    
    // Open NVS Namespace
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS: %s", esp_err_to_name(err));
        return err;
    }
    
    // Write WiFi SSID to NVS
    err = nvs_set_str(handle, NVS_SSID_KEY, ssid);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save SSID: %s", esp_err_to_name(err));
        nvs_close(handle);
        return err;
    }
    
    // Write WiFi Password to NVS
    err = nvs_set_str(handle, NVS_PASS_KEY, password);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save password: %s", esp_err_to_name(err));
        nvs_close(handle);
        return err;
    }
    
    // Ensure SSID and Password are Committed to NVS 
    err = nvs_commit(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit NVS: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "WiFi credentials saved");
    }
    
    // Close NVS Namespace
    nvs_close(handle);
    return err;
}

esp_err_t nvs_LoadWifiCredentials(char *ssid, size_t ssidLen, char *password, size_t passLen) {
    // Variables
    nvs_handle_t handle;    // Handle to NVS Namespace
    esp_err_t err;          // ESP Error Constant
    
    // Open NVS Namespace
    err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return err;
    }
    
    // Read WiFi SSID from NVS Namespace using Key
    size_t required_size = ssidLen;
    err = nvs_get_str(handle, NVS_SSID_KEY, ssid, &required_size);
    if (err != ESP_OK) {
        nvs_close(handle);
        return err;
    }
    
    // Read WiFi Password from NVS Namespace using Key
    required_size = passLen;
    err = nvs_get_str(handle, NVS_PASS_KEY, password, &required_size);
    if (err != ESP_OK) {
        nvs_close(handle);
        return err;
    }
    
    // Close NVS Namespace
    nvs_close(handle);
    ESP_LOGI(TAG, "WiFi credentials loaded");
    return ESP_OK;
}

esp_err_t nvsClearWifiCredentials(void) {
    // Variables
    nvs_handle_t handle;    // Handle to NVS Namespace
    esp_err_t err;          // ESP Error Constant
    
    // Open NVS Namespace
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return err;
    }

    // Clear Keys Saved within NVS Namespace
    err = nvs_erase_all(handle);
    if (err != ESP_OK) {
        return err;
    }

    // Ensure Saved Keys were Erased
    err = nvs_commit(handle);
    if (err != ESP_OK) {
        return err;
    }

    // Close NVS Namespace
    nvs_close(handle);
    
    ESP_LOGI(TAG, "WiFi credentials cleared");
    return ESP_OK;
}