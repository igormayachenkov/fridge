/* Blink Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include <stdio.h>
#include <string.h>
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
#include "backend.h"
#include "sender.h"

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

static const int LOOP_INTERVAL  = 290;
static const int LOOP_NUM       = 100;

static const char* EVENT_START      = "start";
static const char* EVENT_SWITCH_ON  = "on";
static const char* EVENT_SWITCH_OFF = "off";

// BACKEND MESSAGES
char  request [100]; // buffer for request
char* msgToProcess=NULL;
void onResponse(char* resp) { 
    ESP_LOGW(TAG, "onResponse '%s'",resp);
    msgToProcess = resp; // keep the respoce to process later
};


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

    // BACKEND CONNECTION
    //Backend backend("188.120.249.76",8888); // remote
    Backend backend("192.168.1.75",8888); // home config

    // STATE SENDER
    Sender sender(
        backend, // output channel
        1, // task core ID
        10 // task prio
    );


    ESP_LOGW(TAG, "******************** START LOOP ********************");
    const char* event = EVENT_START; // could be enum...
    while (1) {
        // Start loop
        gpio_set_level(BLINK_GPIO,   1);
        gpio_set_level(ERROR_GPIO,   0);

        // Process the server message
        bool networkError;
        if(msgToProcess){
            networkError = false;
            ESP_LOGW(TAG, "process message '%s'",msgToProcess);

            // Check when the event was received
            if(event){
                if(strcmp(event,msgToProcess)==0){
                    event = NULL;
                }
            }

            // Clear the message to process
            msgToProcess=NULL;
        }else 
            networkError = true; // response not received


        // READ and DISPLAY TEMPERATUREs 
        cold.loop();
        frost.loop();

        // DO ACTION
        int isActive = gpio_get_level(POWER_GPIO); // read the current engine state
        // Too hot?
        if(cold.temp > tempMAX && !isActive){
            ESP_LOGI(TAG, ">>> START ENGINE");
            isActive = 1; // start engine
            if(event!=EVENT_START)// do not clear start event
                event = EVENT_SWITCH_ON;
        }
        // Too cold?
        if(cold.temp < tempMIN && isActive){
            ESP_LOGI(TAG, ">>> STOP  ENGINE");
            isActive = 0; // stop engine
            if(event!=EVENT_START)// do not clear start event
                event = EVENT_SWITCH_OFF;
        }
        gpio_set_level(POWER_GPIO, isActive); // set engine state

        // SEND STATISTICS
        sprintf(request,"fhome %.2f %.2f %d %s", 
            cold.temp, frost.temp, isActive, // telemetria
            event?event:"null"
        );
        sender.send_receive(request,onResponse);
        
        // End loop
        gpio_set_level(BLINK_GPIO, 0);

        // DELAY & ERROR
        // Set error flag
        if(cold.hasError() || frost.hasError()){
            // Hardware error
            gpio_set_level(ERROR_GPIO, 1);
            // Single delay
            vTaskDelay(LOOP_INTERVAL*LOOP_NUM / portTICK_PERIOD_MS);
        }else if(networkError){
            // Network error
            int blink=1;
            for(int k=0; k<LOOP_NUM; k++){
                // Blink
                gpio_set_level(ERROR_GPIO, blink);
                blink = !blink;
                // Short delay
                vTaskDelay(LOOP_INTERVAL / portTICK_PERIOD_MS);
            }
        }else {
            // No error
            gpio_set_level(ERROR_GPIO, 0);
            // Single delay
            vTaskDelay(LOOP_INTERVAL*LOOP_NUM / portTICK_PERIOD_MS);
        }



    }
}
