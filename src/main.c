/////////////////// Libraries //////////////////
#include <stdio.h>
#include <ctype.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "wifi_manager.h"
#include "nvs_wifi_credentials.h"
#include "web_server.h"
#include "mdns.h"

/////////////////// Initializations and Global Variables //////////////////
// GPIO Pins
#define BLUE_PIN    GPIO_NUM_25
#define GREEN_PIN   GPIO_NUM_26
#define RED_PIN     GPIO_NUM_27

// LEDC PWM Timer Configuration
#define LEDC_SPEED_MODE     LEDC_LOW_SPEED_MODE
#define LEDC_TIMER_RES      LEDC_TIMER_8_BIT
#define LEDC_TIMER_NUM      LEDC_TIMER_0
#define LEDC_TIMER_FREQ     5000
#define LEDC_TIMER_CLK_CFG  LEDC_AUTO_CLK

// LEDC PWM Channel Configuration
#define LEDC_RED_CHANNEL    LEDC_CHANNEL_0
#define LEDC_GREEN_CHANNEL  LEDC_CHANNEL_1
#define LEDC_BLUE_CHANNEL   LEDC_CHANNEL_2
#define LEDC_INITIAL_DUTY   0
#define LEDC_INVERT_OUTPUT  0

// WiFi Credentials
#define MAX_SSID_LENGTH   32
#define MAX_PASS_LENGTH   64

// Log Tag
static const char *TAG = "LED_CTRL";

// mDNS Variables
static const char *hostName = "esp32LED";
static const char *instanceName = "ESP32 LED Controller";

// Visual Error Cues
typedef struct{
  uint8_t red;
  uint8_t green;
  uint8_t blue;
} colours;

colours errStates[]={
  {255,0,0},
  {0,255,0},
  {0,0,255}
};

/////////////////// Function Definitions //////////////////
/**
 * @brief Reads UART Input Buffer
 *        
 *        Reads UART input buffer one byte at a time until the newline or carriage return character byte is read.
 * 
 * @param buffer Pointer to starting address where input bytes will be stored
 * @param length Number of expected bytes 
 * @note  Blocks until newline/carriage return or read expected number of bytes
 */
void UARTReadLine(char *buffer, size_t maxLength);
/**
 * @brief Update LED Duty Cycle
 *        
 *        Updates each LED PWM channel duty cycle.
 * 
 * @param red channel value (0-255)
 * @param green channel value (0-255)
 * @param blue channel value (0-255)
 * @note  PWM channels setup with 8 bit resolution
 */
void setColour(uint8_t red, uint8_t green, uint8_t blue);
/**
 * @brief LED Colour Request from Web Server
 *        
 *        Responds to request from web server to change LED PWM channel duty cycle based off user input.
 * 
 * @param red channel value (0-255)
 * @param green channel value (0-255)
 * @param blue channel value (0-255)
 */
void handleColourChange(uint8_t red, uint8_t green, uint8_t blue);
/**
 * @brief Initialize LED PWM
 *        
 *        Configure and initialize both the timer and channels within the LED control (LEDC) peripheral.
 */
void PWMInit(void);
/**
 * @brief Initialize and Setup LEDC, WiFi, and mDNS
 *        
 *        Runs PWMInit fucntion to initialize LEDC. Checks for saved WiFi credentials in nvs and connects if they exist. If not, promts user to 
 *        enter SSID and password to connect to WiFi network. Once succesfully connected, saves network to nvs and creates a mDNS for easier web
 *        server access.
 * 
 * @note  LED sequence to indicate if wifi could not be connected to and has user re-enter WiFi credentials
 * @note  LED sequence and blocks further program execution if web server fails to start
 */
void sysInit(void);

/////////////////// Functions //////////////////

void UARTReadLine(char *buffer, size_t length) {
  // Safety Check
  if (buffer == NULL || length == 0) {
    return;
  }

  size_t pos = 0;
  while (pos < length - 1) {
    // Read Byte
    char c;
    uart_read_bytes(UART_NUM_0, &c, 1, portMAX_DELAY);

    // Skip Leading Newlines/Carriage Returns
    if (pos == 0 && (c == '\n' || c == '\r')) {
      continue;
    }

    // Newline/Carriage Return Read
    if (c == '\n' ||  c == '\r') {
      buffer[pos] = '\0';         // Null Terminator
      return;
    }
    // Populate Buffer
    buffer[pos] = c;
    pos++;
  }

  // Terminate when Max Expected Bytes Read
  buffer[pos] = '\0';
  return;
}

void setColour(uint8_t red, uint8_t green, uint8_t blue) {
  ledc_set_duty(LEDC_SPEED_MODE, LEDC_RED_CHANNEL, red);
  ledc_set_duty(LEDC_SPEED_MODE, LEDC_GREEN_CHANNEL, green);
  ledc_set_duty(LEDC_SPEED_MODE, LEDC_BLUE_CHANNEL, blue);

  ledc_update_duty(LEDC_SPEED_MODE, LEDC_RED_CHANNEL);
  ledc_update_duty(LEDC_SPEED_MODE, LEDC_GREEN_CHANNEL);
  ledc_update_duty(LEDC_SPEED_MODE, LEDC_BLUE_CHANNEL);
}

void handleColourChange(uint8_t red, uint8_t green, uint8_t blue) {
  ESP_LOGI(TAG, "Browser set colour: R=%d, G=%d, B=%d", red, green, blue);
  setColour(red, green, blue);                // Set LEDC 
  webserverBroadcastColour(red, green, blue); // Broadcast to Server Clients
}

void PWMInit(void) {
  // LEDC PWM Timer Configuration
  ledc_timer_config_t timer_conf = {
    .speed_mode = LEDC_SPEED_MODE,          
    .duty_resolution = LEDC_TIMER_RES,
    .timer_num = LEDC_TIMER_NUM,   
    .freq_hz = LEDC_TIMER_FREQ,
    .clk_cfg = LEDC_TIMER_CLK_CFG
  };

  // Check Configuration Validity
  esp_err_t timer_err = ledc_timer_config(&timer_conf);
  if (timer_err != ESP_OK) {
    ESP_LOGE(TAG, "Timer config failed: %s", esp_err_to_name(timer_err));
    return;
  }
  ESP_LOGI(TAG, "Timer configured successfully.");

  // LEDC PWM Red Channel Configuration
  ledc_channel_config_t red_channel = {
    .gpio_num = RED_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_RED_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = LEDC_INITIAL_DUTY,                            
    .hpoint = 0,
    .flags = {
      .output_invert = LEDC_INVERT_OUTPUT  
    }
  };

  // Check Configuration Validity
  esp_err_t red_err = ledc_channel_config(&red_channel);
  if (red_err != ESP_OK) {
    ESP_LOGE(TAG, "RED channel config failed: %s", esp_err_to_name(red_err));    
    return;
  }
  ESP_LOGI(TAG, "RED channel configured.");

  // PWM Channel Configuration
  ledc_channel_config_t green_channel = {
    .gpio_num = GREEN_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_GREEN_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = LEDC_INITIAL_DUTY,
    .hpoint = 0,
    .flags = {
      .output_invert = LEDC_INVERT_OUTPUT
    }
  };

  // Check Configuration Validity
  esp_err_t green_err = ledc_channel_config(&green_channel);
  if (green_err != ESP_OK) {
    ESP_LOGE(TAG, "GREEN channel config failed: %s", esp_err_to_name(green_err));
    return;
  }
  ESP_LOGI(TAG, "GREEN channel configured.");

  // PWM Channel Configuration
  ledc_channel_config_t blue_channel = {
    .gpio_num = BLUE_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_BLUE_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = LEDC_INITIAL_DUTY,
    .hpoint = 0,
    .flags = {
      .output_invert = LEDC_INVERT_OUTPUT
    }
  };

  // Check Configuration Validity
  esp_err_t blue_err = ledc_channel_config(&blue_channel);
  if (blue_err != ESP_OK) {
    ESP_LOGE(TAG, "BLUE channel config failed: %s", esp_err_to_name(blue_err));
    return;
  }
  ESP_LOGI(TAG, "BLUE channel configured.");
}

void sysInit(void){
  // Variables
    char wifiSSID[MAX_SSID_LENGTH];
    char wifiPass[MAX_PASS_LENGTH];
    char choice[2];
    bool credentialReceived = false;
    bool wifiConnected = false;

    PWMInit();

  /*
    ESP_ERROR_CHECK(nvs_flash_erase());
    nvs_flash_init();
    char temp[] = {'s','s','s'};
    memcpy(wifiSSID, temp, sizeof(temp));
    memcpy(wifiPass, temp, sizeof(temp));
    nvsSaveWifiCredentials(wifiSSID, wifiPass);
    */


  // Initialize NVS
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {       // Check for Recoverable NVS Errors
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  // Check for Saved WiFi Credentials
  ret = nvs_LoadWifiCredentials(wifiSSID, MAX_SSID_LENGTH, wifiPass, MAX_PASS_LENGTH);

  while (!wifiConnected) {
    if (ret != ESP_OK) {
      do {
        // Erase Old NVS Data
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());

        // Erase String Data Populated from NVS
        memset(wifiSSID, 0, MAX_SSID_LENGTH);
        memset(wifiPass, 0, MAX_PASS_LENGTH);
        

        printf("\n========================================\n");
        printf("    No Saved WiFi Credentials\n");
        printf("========================================\n\n");

        // Get SSID
        printf("\nEnter WiFi SSID: ");
        fflush(stdout); 
        UARTReadLine(wifiSSID, MAX_SSID_LENGTH);
        printf("%s\n", wifiSSID);       
        
        // Get Password  
        printf("\nEnter WiFi Password: ");
        fflush(stdout); 
        UARTReadLine(wifiPass, MAX_PASS_LENGTH);
        printf("%s\n", wifiPass);
        
        // Confirm Credentials
        printf("\n========================================\n");
        printf("Configuration:\n");
        printf("  SSID: %s\n", wifiSSID);
        printf("  Password: %s\n", wifiPass);
        printf("========================================\n");
        printf("\nContinue? [y/n]");
        fflush(stdout);

        // Proceed based off User Input
        UARTReadLine(choice, 2);
        choice[0] = (char)toupper((unsigned char)choice[0]);
        if(choice[0] == 'Y'){
          credentialReceived = true;
        }
      } while (!credentialReceived);
    }
      
    // Connect to WiFi
    printf("\nConnecting to: %s\n", wifiSSID);
    ret = wifiStationInit(wifiSSID, wifiPass);
      
    if (ret == ESP_OK) {
      ESP_LOGI(TAG, "SUCCESS! IP: %s", getWifiIP());

      // Save WiFi Credentials
      nvsSaveWifiCredentials(wifiSSID, wifiPass);

      // Setup mDNS
      ESP_ERROR_CHECK(mdns_init());
      ESP_ERROR_CHECK(mdns_hostname_set(hostName));
      ESP_LOGI(TAG, "mDNS hostname set to: [%s]", hostName);
      ESP_ERROR_CHECK(mdns_instance_name_set(instanceName));

      // Start Web Server
      ESP_LOGI(TAG, "Starting web server...");
      ret = webserverStart(handleColourChange);
      if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Web server started successfully.\n");
        printf("\n========================================\n");
        printf("Open browser and visit:\n");
        printf("http://%s.local\n", hostName);
        printf("========================================\n\n");
        wifiConnected = true;
      } 
      else {
        ESP_LOGE(TAG, "Failed to start web server.");
        uint8_t i = 0;
        // Inidication if no Serial Connection
        while(1) {                
          vTaskDelay(pdMS_TO_TICKS(500));
          setColour(errStates[i].red,errStates[i].green,errStates[i].blue);
          i = (i+1)%(sizeof(errStates)/sizeof(errStates[0]));
        }
      }
    } 
    else {
      ESP_LOGE(TAG, "Failed to connect to WiFi");
      uint8_t i = 0;
      // Inidication if no Serial Connection
      while(1) {
        vTaskDelay(pdMS_TO_TICKS(250));
        setColour(errStates[i].red,errStates[i].green,errStates[i].blue);
        i = (i+1)%(sizeof(errStates)/sizeof(errStates[0]));
        if (i == 0) {
          break;
        }
      }
    }
  }
}

void app_main(void){
  // Configure and Setup UART Communication
  uart_config_t uart_config = {
    .baud_rate = 115200,
    .data_bits = UART_DATA_8_BITS,
    .parity = UART_PARITY_DISABLE,
    .stop_bits = UART_STOP_BITS_1,
    .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
  };
  ESP_ERROR_CHECK(uart_param_config(UART_NUM_0, &uart_config));
  ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, 1024, 0, 0, NULL, 0));

  // Delay for UART
  vTaskDelay(pdMS_TO_TICKS(2000));  

  // Initialize LEDC WiFi, and mDNS
  sysInit();

  while(1){
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
