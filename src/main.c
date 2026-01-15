#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "esp_log.h"

static const char *TAG = "LED_CTRL";

#define RED_PIN     GPIO_NUM_25
#define GREEN_PIN   GPIO_NUM_26
#define BLUE_PIN    GPIO_NUM_27

#define LEDC_SPEED_MODE     LEDC_LOW_SPEED_MODE
#define LEDC_TIMER_RES      LEDC_TIMER_8_BIT
#define LEDC_TIMER_NUM      LEDC_TIMER_0
#define LEDC_TIMER_FREQ     5000
#define LEDC_TIMER_CLK_CFG  LEDC_AUTO_CLK

#define LEDC_RED_CHANNEL    LEDC_CHANNEL_0
#define LEDC_GREEN_CHANNEL  LEDC_CHANNEL_1
#define LEDC_BLUE_CHANNEL   LEDC_CHANNEL_2


void PWMInit(void){
  // PWM Timer Configuration
  ledc_timer_config_t timer_conf = {
    .speed_mode = LEDC_SPEED_MODE,          
    .duty_resolution = LEDC_TIMER_RES,
    .timer_num = LEDC_TIMER_NUM,   
    .freq_hz = LEDC_TIMER_FREQ,
    .clk_cfg = LEDC_TIMER_CLK_CFG
  };

  esp_err_t timer_err = ledc_timer_config(&timer_conf);
  if(timer_err != ESP_OK){
    ESP_LOGE(TAG, "Timer config failed: %s", esp_err_to_name(timer_err));
    return;
  }
  ESP_LOGI(TAG, "Timer configured successfully");

  // PWM Channel Configuration
  ledc_channel_config_t red_channel = {
    .gpio_num = RED_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_RED_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = 0,
    .hpoint = 0,
    .flags = {
      .output_invert = 1  // INVERT OUTPUT
    }
  };

  esp_err_t red_err = ledc_channel_config(&red_channel);
  if(red_err != ESP_OK){
    ESP_LOGE(TAG, "RED channel config failed: %s", esp_err_to_name(red_err));    return;
  }
  ESP_LOGI(TAG, "RED channel configured");

  // PWM Channel Configuration
  ledc_channel_config_t green_channel = {
    .gpio_num = GREEN_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_GREEN_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = 0,
    .hpoint = 0,
    .flags = {
      .output_invert = 1  // INVERT OUTPUT
    }
  };

  esp_err_t green_err = ledc_channel_config(&green_channel);
  if(green_err != ESP_OK){
    ESP_LOGE(TAG, "GREEN channel config failed: %s", esp_err_to_name(green_err));
    return;
  }
  ESP_LOGI(TAG, "GREEN channel configured");

  // PWM Channel Configuration
  ledc_channel_config_t blue_channel = {
    .gpio_num = BLUE_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_BLUE_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = 0,
    .hpoint = 0,
    .flags = {
      .output_invert = 1  // INVERT OUTPUT
    }
  };

  esp_err_t blue_err = ledc_channel_config(&blue_channel);
  if(blue_err != ESP_OK){
    ESP_LOGE(TAG, "BLUE channel config failed: %s", esp_err_to_name(blue_err));
    return;
  }
  ESP_LOGI(TAG, "BLUE channel configured");
}

void setColour(uint8_t red, uint8_t green, uint8_t blue){
  ledc_set_duty(LEDC_SPEED_MODE, LEDC_RED_CHANNEL, red);
  ledc_set_duty(LEDC_SPEED_MODE, LEDC_GREEN_CHANNEL, green);
  ledc_set_duty(LEDC_SPEED_MODE, LEDC_BLUE_CHANNEL, blue);

  ledc_update_duty(LEDC_SPEED_MODE, LEDC_RED_CHANNEL);
  ledc_update_duty(LEDC_SPEED_MODE, LEDC_GREEN_CHANNEL);
  ledc_update_duty(LEDC_SPEED_MODE, LEDC_BLUE_CHANNEL);

  ESP_LOGI(TAG, "Color set to R:%d G:%d B:%d\n", red, green, blue);
}

void app_main(void){

  PWMInit();

  while(1){
    ESP_LOGI(TAG,"RED");
    setColour(255,0,0);
    vTaskDelay(pdMS_TO_TICKS(5000));

    ESP_LOGI(TAG,"GREEN");
    setColour(0,255,0);
    vTaskDelay(pdMS_TO_TICKS(5000));

    ESP_LOGI(TAG,"BLUE");
    setColour(0,0,255);
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}
