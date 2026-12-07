/* Blink Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "led_strip.h"
#include "sdkconfig.h"
#include "tm1637.h"
#include "ds18b20.h"

static const char *TAG = "main";

/* Use project configuration menu (idf.py menuconfig) to choose the GPIO to blink,
   or you can edit the following line and set a number here.
*/
static gpio_num_t BLINK_GPIO  = GPIO_NUM_26;
static gpio_num_t ENGINE_GPIO = GPIO_NUM_32;

#define tempMAX 6.0f
#define tempMIN 4.0f

static uint8_t s_led_state = 0;

static void configure_led(void){
    ESP_LOGI(TAG, "Example configured to blink GPIO %d LED!", BLINK_GPIO);
    gpio_reset_pin(BLINK_GPIO);
    gpio_reset_pin(ENGINE_GPIO);
    // Set the GPIO as a push/pull output
    gpio_set_direction(BLINK_GPIO,  GPIO_MODE_OUTPUT);
    gpio_set_direction(ENGINE_GPIO, GPIO_MODE_INPUT_OUTPUT);
    gpio_set_level(ENGINE_GPIO, 0);
}

static void blink_led(void){
    /* Set the GPIO level according to the state (LOW or HIGH)*/
    gpio_set_level(BLINK_GPIO,   s_led_state);
}

extern "C" void app_main(void){
    ESP_LOGW(TAG, "******************** START ********************");

    TM1637 displayC(GPIO_NUM_16, GPIO_NUM_4);
    TM1637 displayF(GPIO_NUM_2,  GPIO_NUM_15);

    DS18B20 sensorC(GPIO_NUM_21);
    DS18B20 sensorF(GPIO_NUM_19);

    /* Configure the peripheral according to the LED type */
    configure_led();

    try{
        displayC.init();
        displayC.set_brightness(2);
    }catch(TM1637_error e){
        ESP_LOGE(TAG,"displayC.init() error code: %d",e);
    }
    try{
        displayF.init();
        displayF.set_brightness(2);
    }catch(TM1637_error e){
        ESP_LOGE(TAG,"displayF.init() error code: %d",e);
    }

    try{
        sensorC.init();
    }catch(DS18B20_error e){
        ESP_LOGE(TAG,"sensorC.init() error code: %d",e);
    }

    char str[16];
    float tempC = 20.0f;
    float tempF = 20.0f;
    DS18B20_error errorC=E_OK;
    DS18B20_error errorF=E_OK;

    while (1) {
        // Start loop
        gpio_set_level(BLINK_GPIO,   1);

        // LED BLINKER
        //ESP_LOGI(TAG, "Turning the LED %s!", s_led_state == true ? "ON" : "OFF");
        //blink_led();
        // Toggle the LED state
        s_led_state = !s_led_state;

        // READ TEMPERATURE COLD
        try{
            tempC = sensorC.readTempereture();
            errorC = E_OK;
            ESP_LOGI(TAG, "SensorC [GPIO_%d] temp: %.2f", sensorC.getLineGPIO(), tempC);
        }catch(DS18B20_error e){
            errorC = e;
            ESP_LOGE(TAG,"SensorC error code: %d",e);
        }
        // READ TEMPERATURE FROST
        try{
            tempF = sensorF.readTempereture();
            errorF = E_OK;
            ESP_LOGI(TAG, "SensorF [GPIO_%d] temp: %.2f", sensorF.getLineGPIO(), tempF);
        }catch(DS18B20_error e){
            errorF = e;
            ESP_LOGE(TAG,"SensorF error code: %d",e);
        }

        // DO ACTION
        int isActive = gpio_get_level(ENGINE_GPIO); // read the current engine state
        // Too hot?
        if(tempC > tempMAX && !isActive){
            ESP_LOGI(TAG, "*** START ENGINE");
            gpio_set_level(ENGINE_GPIO, 1); // start engine
        }
        // Too cold?
        if(tempC < tempMIN && isActive){
            ESP_LOGI(TAG, "*** STOP  ENGINE");
            gpio_set_level(ENGINE_GPIO, 0); // stop engine
        }
        
        
        // DISPLAY COLD
        try{
            //sprintf(str,"%3.0f*",tempC);
            sprintf(str,"%4.0f",tempC*10);
            displayC.write_string(str, 0);
        }catch(TM1637_error e){
            ESP_LOGE(TAG,"displayC error code: %d",e);
        }

        // DISPLAY FROST
        try{
            //sprintf(str,"%3.0f*",tempF);
            sprintf(str,"%4.0f",tempF*10);
            displayF.write_string(str, 0);
        }catch(TM1637_error e){
            ESP_LOGE(TAG,"displayF error code: %d",e);
        }

        // End loop
        gpio_set_level(BLINK_GPIO,   0);

        // DELAY
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}
