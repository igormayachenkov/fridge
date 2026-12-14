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
#include "channel.h"
#include "wifi.h"

static const char *TAG = "main";

/* Use project configuration menu (idf.py menuconfig) to choose the GPIO to blink,
   or you can edit the following line and set a number here.
*/

// LEDs
static gpio_num_t ERROR_GPIO = GPIO_NUM_32;
static gpio_num_t BLINK_GPIO = GPIO_NUM_33;
static gpio_num_t POWER_GPIO = GPIO_NUM_13;
static void configure_leds(void){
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

#define tempMAX 6.0f
#define tempMIN 4.0f



extern "C" void app_main(void){
    ESP_LOGW(TAG, "********************   INIT   ********************");
    configure_leds();

    // CHANNELS
    Channel cold("cold ", 
        GPIO_NUM_21, // sensor
        GPIO_NUM_16, // display CLK
        GPIO_NUM_4   // display DIO
    );
    Channel frost("frost", 
        GPIO_NUM_19, // sensor
        GPIO_NUM_2,  // display CLK
        GPIO_NUM_15  // display DIO
    );
    cold.init();
    frost.init();

    // WIFI
    initWiFi(
        "MGTS_GPON_1178", // SSID 
        "K1V03ZUV"       // password 
    );
    connectWiFi(30); // reconnection_interval_seconds



    ESP_LOGW(TAG, "******************** START LOOP ********************");
    while (1) {
        // Start loop
        gpio_set_level(BLINK_GPIO,   1);
        gpio_set_level(ERROR_GPIO,   0);

        // READ TEMPERATURE and DISPLAY
        cold.loop();
        frost.loop();

        // DO ACTION
        int isActive = gpio_get_level(POWER_GPIO); // read the current engine state
        // Too hot?
        if(cold.temp > tempMAX && !isActive){
            ESP_LOGI(TAG, ">>> START ENGINE");
            gpio_set_level(POWER_GPIO, 1); // start engine
        }
        // Too cold?
        if(cold.temp < tempMIN && isActive){
            ESP_LOGI(TAG, ">>> STOP  ENGINE");
            gpio_set_level(POWER_GPIO, 0); // stop engine
        }
        
        // Set error flag
        if(cold.hasError() || frost.hasError()){
            gpio_set_level(ERROR_GPIO, 1);
        }
        // End loop
        gpio_set_level(BLINK_GPIO, 0);

        // DELAY
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}
