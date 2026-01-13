#include <Arduino.h>
#include "driver/ledc.h"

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


void PWMInit(){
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
    Serial.printf("Timer config failed: %d\n", timer_err);
    return;
  }
  Serial.println("Timer configured successfully");

  // PWM Channel Configuration
  ledc_channel_config_t red_channel = {
    .gpio_num = RED_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_RED_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = 0,
    .hpoint = 0,
    //flags
  };

  esp_err_t red_err = ledc_channel_config(&red_channel);
  if(red_err != ESP_OK){
    Serial.printf("RED channel config failed: %d\n", red_err);
    return;
  }
  Serial.println("RED channel configured");

  // PWM Channel Configuration
  ledc_channel_config_t green_channel = {
    .gpio_num = GREEN_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_GREEN_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = 0,
    .hpoint = 0,
    //flags
  };

  esp_err_t green_err = ledc_channel_config(&green_channel);
  if(green_err != ESP_OK){
    Serial.printf("GREEN channel config failed: %d\n", green_err);
    return;
  }
  Serial.println("GREEN channel configured");

  // PWM Channel Configuration
  ledc_channel_config_t blue_channel = {
    .gpio_num = BLUE_PIN,                   
    .speed_mode = LEDC_SPEED_MODE, 
    .channel = LEDC_BLUE_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER_NUM,
    .duty = 0,
    .hpoint = 0,
    //flags
  };

  esp_err_t blue_err = ledc_channel_config(&blue_channel);
  if(blue_err != ESP_OK){
    Serial.printf("BLUE channel config failed: %d\n", blue_err);
    return;
  }
  Serial.println("BLUE channel configured");
}

void setup() {
  Serial.begin(9600);
}

void loop() {
  Serial.println("Hello!");
}
