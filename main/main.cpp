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
static gpio_num_t ERROR_GPIO = GPIO_NUM_32;
static gpio_num_t BLINK_GPIO = GPIO_NUM_33;
static gpio_num_t POWER_GPIO = GPIO_NUM_13;

#define tempMAX 6.0f
#define tempMIN 4.0f

static void configure_led(void){
    gpio_reset_pin(ERROR_GPIO);
    gpio_reset_pin(BLINK_GPIO);
    gpio_reset_pin(POWER_GPIO);
    gpio_set_direction(ERROR_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(POWER_GPIO, GPIO_MODE_INPUT_OUTPUT);
    gpio_set_level(ERROR_GPIO, 0);
    gpio_set_level(BLINK_GPIO, 0);
    gpio_set_level(POWER_GPIO, 0);
}

extern "C" void app_main(void){
    ESP_LOGW(TAG, "********************   INIT   ********************");

    TM1637 displayC(GPIO_NUM_16, GPIO_NUM_4);
    TM1637 displayF(GPIO_NUM_2,  GPIO_NUM_15);

    DS18B20 sensorC(GPIO_NUM_21);
    DS18B20 sensorF(GPIO_NUM_19);

    configure_led();

    try{
        displayC.init();
    }catch(TM1637_error e){
        ESP_LOGE(TAG,"displayC.init() error code: %d",e);
    }
    try{
        displayF.init();
    }catch(TM1637_error e){
        ESP_LOGE(TAG,"displayF.init() error code: %d",e);
    }

    try{
        sensorC.init();
    }catch(DS18B20_error e){
        ESP_LOGE(TAG,"sensorC.init() error code: %d",e);
    }

    char str[16];
    float tempC = 99.0f;
    float tempF = 99.0f;
    DS18B20_error errorSensorC  = E_DS18B20_OK;
    DS18B20_error errorSensorF  = E_DS18B20_OK;
    TM1637_error  errorDisplayC = E_TM1637_OK;
    TM1637_error  errorDisplayF = E_TM1637_OK;

    ESP_LOGW(TAG, "******************** START LOOP ********************");
    while (1) {
        // Start loop
        gpio_set_level(BLINK_GPIO,   1);
        gpio_set_level(ERROR_GPIO,   0);

        // READ TEMPERATURE COLD
        try{
            tempC = sensorC.readTempereture();
            errorSensorC = E_DS18B20_OK;
            ESP_LOGI(TAG, "SensorC [GPIO_%d] temp: %.2f", sensorC.getLineGPIO(), tempC);
        }catch(DS18B20_error e){
            errorSensorC = e;
            ESP_LOGE(TAG,"SensorC error code: %d",e);
        }
        // READ TEMPERATURE FROST
        try{
            tempF = sensorF.readTempereture();
            errorSensorF = E_DS18B20_OK;
            ESP_LOGI(TAG, "SensorF [GPIO_%d] temp: %.2f", sensorF.getLineGPIO(), tempF);
        }catch(DS18B20_error e){
            errorSensorF = e;
            ESP_LOGE(TAG,"SensorF error code: %d",e);
        }

        // DO ACTION
        int isActive = gpio_get_level(POWER_GPIO); // read the current engine state
        // Too hot?
        if(tempC > tempMAX && !isActive){
            ESP_LOGI(TAG, "*** START ENGINE");
            gpio_set_level(POWER_GPIO, 1); // start engine
        }
        // Too cold?
        if(tempC < tempMIN && isActive){
            ESP_LOGI(TAG, "*** STOP  ENGINE");
            gpio_set_level(POWER_GPIO, 0); // stop engine
        }
        
        
        // DISPLAY COLD
        try{
            if(errorSensorC==E_DS18B20_OK){
                // Show temperature
                //sprintf(str,"%3.0f*",tempC);
                sprintf(str,"%4.0f",tempC*10);
            }else{
                // Show error
                sprintf(str,"E%d  ",errorSensorC);
            }
            displayC.write_string(str, 0);
            displayC.set_brightness(2);
            errorDisplayC = E_TM1637_OK;
        }catch(TM1637_error e){
            errorDisplayC = e;
            ESP_LOGE(TAG,"displayC error code: %d",e);
        }

        // DISPLAY FROST
        try{
            if(errorSensorF==E_DS18B20_OK){
                // Show temperature
                //sprintf(str,"%3.0f*",tempF);
                sprintf(str,"%4.0f",tempF*10);
            }else{
                // Show error
                sprintf(str,"E%d  ",errorSensorF);
            }
            displayF.write_string(str, 0);
            displayF.set_brightness(2);
            errorDisplayF = E_TM1637_OK;
        }catch(TM1637_error e){
            errorDisplayF = e;
            ESP_LOGE(TAG,"displayF error code: %d",e);
        }

        // Show error
        if(errorSensorC || errorSensorF || errorDisplayC || errorDisplayF){
            gpio_set_level(ERROR_GPIO, 1);
        }
        // End loop
        gpio_set_level(BLINK_GPIO, 0);

        // DELAY
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}
