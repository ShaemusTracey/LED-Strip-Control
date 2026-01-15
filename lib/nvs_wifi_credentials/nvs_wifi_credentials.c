#include "nvs_wifi_credentials.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

static const char *TAG = "NVS_CRED";

#define NVS_NAMESPACE "wifi_cred"
#define NVS_SSID_KEY "ssid"
#define NVS_PASS_KEY "password"

esp_err_t nvsSaveWifiCredentials(const char *ssid, const char *password) {
    nvs_handle_t handle;
    esp_err_t err;
    
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS: %s", esp_err_to_name(err));
        return err;
    }
    
    err = nvs_set_str(handle, NVS_SSID_KEY, ssid);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save SSID: %s", esp_err_to_name(err));
        nvs_close(handle);
        return err;
    }
    
    err = nvs_set_str(handle, NVS_PASS_KEY, password);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save password: %s", esp_err_to_name(err));
        nvs_close(handle);
        return err;
    }
    
    err = nvs_commit(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit NVS: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "WiFi credentials saved");
    }
    
    nvs_close(handle);
    return err;
}

esp_err_t nvs_LoadWifiCredentials(char *ssid, size_t ssid_len, char *password, size_t pass_len) {
    nvs_handle_t handle;
    esp_err_t err;
    
    err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return err;
    }
    
    size_t required_size = ssid_len;
    err = nvs_get_str(handle, NVS_SSID_KEY, ssid, &required_size);
    if (err != ESP_OK) {
        nvs_close(handle);
        return err;
    }
    
    required_size = pass_len;
    err = nvs_get_str(handle, NVS_PASS_KEY, password, &required_size);
    if (err != ESP_OK) {
        nvs_close(handle);
        return err;
    }
    
    nvs_close(handle);
    ESP_LOGI(TAG, "WiFi credentials loaded");
    return ESP_OK;
}

esp_err_t nvsClearWifiCredentials(void) {
    nvs_handle_t handle;
    esp_err_t err;
    
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return err;
    }
    
    nvs_erase_all(handle);
    nvs_commit(handle);
    nvs_close(handle);
    
    ESP_LOGI(TAG, "WiFi credentials cleared");
    return ESP_OK;
}