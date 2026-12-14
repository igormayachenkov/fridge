#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdint.h>
#include <string.h>
#include "backend.h"
#include "sender.h"

static const char *TAG = "sender";

Sender::Sender(Backend &backend, int coreId, int taskPrio):backend(backend){
    // Create task
    BaseType_t result = xTaskCreatePinnedToCore(
        //taskRadio,       /* Function that implements the task. */
        taskFunction,       /* Function that implements the task. */
        "Sender",         /* Text name for the task. */
        4096,            /* Stack size in words, not bytes. */
        ( void * ) this,    /* Parameter passed into the task. */
        tskIDLE_PRIORITY+taskPrio,/* Priority at which the task is created. */
        &taskHandle, // Used to pass back a handle by which the created task can be referenced.
        coreId //core ID
    );      
    if( result == pdPASS )  ESP_LOGI(TAG, "Sender Task created");
    else{
        ESP_LOGE(TAG, "Sender Task NOT created, result: %d", result);
    }
}
// void Sender::taskFunction( void *pvParameters ){
//     ((Sender*)pvParameters)->task();
//     vTaskDelete( NULL );
// }
void Sender::task(){
    uint32_t ulNotifiedValue;
    while(1){
        /* Block indefinitely until a notification arrives, then clear all bits on exit */
        xTaskNotifyWait(
            0x00,               /* ulBitsToClearOnEntry */
            ULONG_MAX,          /* ulBitsToClearOnExit */
            &ulNotifiedValue,   /* Receives the notification value before clearing */
            portMAX_DELAY       /* Block forever until notified */
        );


        if(request){
            ESP_LOGW(TAG, "Sender Task loop, request: '%s'",request);
            // Try to send
            for (int i=0; i<3; i++){
                if(backend.send_receive(request,response)){
                    //ESP_LOGW(TAG, "onResponse '%s'",response);
                    onRespose(response);
                    break;
                }
                vTaskDelay( 1000 / portTICK_PERIOD_MS );
            }
            // Free the external data
            request = NULL;
        }
    }

}


void Sender::send_receive(char* request, char* response, void (*onRespose)(char*)){
    ESP_LOGW(TAG, "send '%s'", request);

    // Save the pointers to the external data 
    this->request  = request;
    this->response = response;
    this->onRespose=onRespose;

    // Start worker task
    xTaskNotify(taskHandle, 0, eNoAction);
}

