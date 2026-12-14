#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
//#include "freertos/queue.h"
// #include "driver/gpio.h"
// #include "esp_log.h"
// #include "rom/ets_sys.h"
// #include "radio.h"
// #include "esp_task_wdt.h"
// //#include "radio_data.h"

#include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_wifi_types.h"
#include "esp_timer.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"

// #include "lwip/err.h"
// #include "lwip/sys.h"

#include "wifi.h"

static const char *TAG = "wifi";
static TaskHandle_t taskHandle = NULL; // Used to pass back the created task's handle. 

const char* wifi_event_to_str(wifi_event_t event) {
    switch(event){
        case WIFI_EVENT_WIFI_READY:               return "Wi-Fi ready";
        case WIFI_EVENT_SCAN_DONE:                return "Finished scanning AP";
        case WIFI_EVENT_STA_START:                return "Station start";
        case WIFI_EVENT_STA_STOP:                 return "Station stop";
        case WIFI_EVENT_STA_CONNECTED:            return "Station connected to AP";
        case WIFI_EVENT_STA_DISCONNECTED:         return "Station disconnected from AP";
        case WIFI_EVENT_STA_AUTHMODE_CHANGE:      return "The auth mode of AP connected by device's station changed";

        case WIFI_EVENT_STA_WPS_ER_SUCCESS:       return "Station WPS succeeds in enrollee mode";
        case WIFI_EVENT_STA_WPS_ER_FAILED:        return "Station WPS fails in enrollee mode";
        case WIFI_EVENT_STA_WPS_ER_TIMEOUT:       return "Station WPS timeout in enrollee mode";
        case WIFI_EVENT_STA_WPS_ER_PIN:           return "Station WPS pin code in enrollee mode";
        case WIFI_EVENT_STA_WPS_ER_PBC_OVERLAP:   return "Station WPS overlap in enrollee mode";

        case WIFI_EVENT_AP_START:                 return "Soft-AP start";
        case WIFI_EVENT_AP_STOP:                  return "Soft-AP stop";
        case WIFI_EVENT_AP_STACONNECTED:          return "A station connected to Soft-AP";
        case WIFI_EVENT_AP_STADISCONNECTED:       return "A station disconnected from Soft-AP";
        case WIFI_EVENT_AP_PROBEREQRECVED:        return "Receive probe request packet in soft-AP interface";

        case WIFI_EVENT_FTM_REPORT:               return "Receive report of FTM procedure";

        case WIFI_EVENT_STA_BSS_RSSI_LOW:         return "AP's RSSI crossed configured threshold";
        case WIFI_EVENT_ACTION_TX_STATUS:         return "Status indication of Action Tx operation";
        case WIFI_EVENT_ROC_DONE:                 return "Remain-on-Channel operation complete";

        case WIFI_EVENT_STA_BEACON_TIMEOUT:       return "Station beacon timeout";

        case WIFI_EVENT_CONNECTIONLESS_MODULE_WAKE_INTERVAL_START:   return "Connectionless module wake interval start";

        case WIFI_EVENT_AP_WPS_RG_SUCCESS:       return "Soft-AP wps succeeds in registrar mode";
        case WIFI_EVENT_AP_WPS_RG_FAILED:        return "Soft-AP wps fails in registrar mode";
        case WIFI_EVENT_AP_WPS_RG_TIMEOUT:       return "Soft-AP wps timeout in registrar mode";
        case WIFI_EVENT_AP_WPS_RG_PIN:           return "Soft-AP wps pin code in registrar mode";
        case WIFI_EVENT_AP_WPS_RG_PBC_OVERLAP:   return "Soft-AP wps overlap in registrar mode";

        case WIFI_EVENT_ITWT_SETUP:              return "iTWT setup";
        case WIFI_EVENT_ITWT_TEARDOWN:           return "iTWT teardown";
        case WIFI_EVENT_ITWT_PROBE:              return "iTWT probe";
        case WIFI_EVENT_ITWT_SUSPEND:            return "iTWT suspend";
        case WIFI_EVENT_TWT_WAKEUP:              return "TWT wakeup";
        case WIFI_EVENT_BTWT_SETUP:              return "bTWT setup";
        case WIFI_EVENT_BTWT_TEARDOWN:           return "bTWT teardown";

        case WIFI_EVENT_NAN_SYNC_STARTED:         return "NAN Synchronization Discovery has started";
        case WIFI_EVENT_NAN_SYNC_STOPPED:         return "NAN Synchronization Discovery has stopped";
        case WIFI_EVENT_NAN_SVC_MATCH:            return "NAN Service Discovery match found";
        case WIFI_EVENT_NAN_REPLIED:              return "Replied to a NAN peer with Service Discovery match";
        case WIFI_EVENT_NAN_RECEIVE:              return "Received a Follow-up message";
        case WIFI_EVENT_NDP_INDICATION:           return "Received NDP Request from a NAN Peer";
        case WIFI_EVENT_NDP_CONFIRM:              return "NDP Confirm Indication";
        case WIFI_EVENT_NDP_TERMINATED:           return "NAN Datapath terminated indication";
        case WIFI_EVENT_HOME_CHANNEL_CHANGE:      return "Wi-Fi home channel change，doesn't occur when scanning";

        case WIFI_EVENT_STA_NEIGHBOR_REP:         return "Received Neighbor Report response";

        case WIFI_EVENT_AP_WRONG_PASSWORD:        return "a station tried to connect with wrong password";

        case WIFI_EVENT_STA_BEACON_OFFSET_UNSTABLE:  return "Station sampled beacon offset unstable";
        case WIFI_EVENT_DPP_URI_READY:            return "DPP URI is ready through Bootstrapping";
        case WIFI_EVENT_DPP_CFG_RECVD:            return "DPP Configuration Response; payload is wifi_event_dpp_config_received_t";
        case WIFI_EVENT_DPP_FAILED:               return "DPP failed";
        case WIFI_EVENT_NAN_PAIRING_INDICATION:   return "Received NAN Pairing indication (reserved)";
        case WIFI_EVENT_NAN_PAIRING_CONFIRM:      return "NAN pairing completed after NIK follow-up exchange";
        case WIFI_EVENT_NAN_CLUSTER_JOIN:         return "Posted when the device joins, starts, or merges into a NAN cluster";
        case WIFI_EVENT_MAX:                      return "Invalid Wi-Fi event ID";
        default: return "unknown event";
    }
}
const char* ip_event_to_str(ip_event_t event){
    switch(event){
        case IP_EVENT_STA_GOT_IP:               return "station got IP from connected AP";
        case IP_EVENT_STA_LOST_IP:              return "station lost IP and the IP is reset to 0";
        case IP_EVENT_ASSIGNED_IP_TO_CLIENT:    return "DHCP server assigned an IP to a connected client";
        case IP_EVENT_GOT_IP6:                  return "station or ap or ethernet interface v6IP addr is preferred";
        case IP_EVENT_ETH_GOT_IP:               return "ethernet got IP from connected AP";
        case IP_EVENT_ETH_LOST_IP:              return "ethernet lost IP and the IP is reset to 0";
        case IP_EVENT_PPP_GOT_IP:               return "PPP interface got IP";
        case IP_EVENT_PPP_LOST_IP:              return "PPP interface lost IP";
        case IP_EVENT_TX_RX:                    return "transmitting/receiving data packet";
        case IP_EVENT_NETIF_UP:                 return "unified netif status: interface became up";
        case IP_EVENT_NETIF_DOWN:               return "unified netif status: interface went down";
        case IP_EVENT_CUSTOM_GOT_IP:            return "custom netif got IP (for user-defined interfaces)";
        case IP_EVENT_CUSTOM_LOST_IP:           return "custom netif lost IP (for user-defined interfaces)";
        default: return "unknown event";

    }

}

bool isWifiConnectedIndeed(void) {
    wifi_ap_record_t ap_info;
    return (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK);
}

//------------------------------------------------------------------------------------------------------
// STATE
static bool     isStarted      = false;
static bool     isConnected    = false;
static bool     keepConnection = false;
static int      retryNumber    = 0;
static uint16_t reconnectionInterval = 60; // seconds
bool isWifiConnected(void) {return isConnected;}

//------------------------------------------------------------------------------------------------------
// RECONNECTION TIMER
static esp_timer_handle_t timer = NULL;
static void oneshot_callback(void *arg){
    int64_t now = esp_timer_get_time();
    ESP_LOGW(TAG, "One-shot timer fired at %lld us (arg=%s)", now, (const char *)arg);
    if(keepConnection) esp_wifi_connect();
}
const esp_timer_create_args_t timer_args = {
    .callback = &oneshot_callback,
    .arg = (void*)"hello",
    .dispatch_method=ESP_TIMER_TASK,
    .name = "my_oneshot_timer",
    .skip_unhandled_events=true     //!< Setting to skip unhandled events in light sleep for periodic timers
};


//------------------------------------------------------------------------------------------------------
// Connect / Disconnect
void connectWiFi(uint16_t reconnection_interval_seconds){
    reconnectionInterval = reconnection_interval_seconds;
    keepConnection = true;
    if(isStarted) esp_wifi_connect();
}
void disconnectWiFi(){
    keepConnection = false;
    if(isStarted) esp_wifi_disconnect();
}

//------------------------------------------------------------------------------------------------------
// WIFI EVENT HANDLERs
// works in the system event loop task
static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data){
    ESP_LOGW(TAG, "===> wifi_event %d  %s", event_id, wifi_event_to_str((wifi_event_t)event_id));
    if(event_id == WIFI_EVENT_STA_START ){
        isStarted = true;
        isConnected = false;
        if(keepConnection)
            esp_wifi_connect();
    }else if(event_id == WIFI_EVENT_STA_DISCONNECTED){
        isConnected = false;
        if(keepConnection){
            retryNumber++;
            if (retryNumber < 3) {
                esp_wifi_connect();
            }else{
                retryNumber = 0;
                // Start reconnection timer
                ESP_ERROR_CHECK(esp_timer_start_once(timer, reconnectionInterval*1000000)); // us
                ESP_LOGW(TAG, "Started one-shot timer at %lld us", esp_timer_get_time());
            }
        }
    } // else if(event_id == WIFI_EVENT_STA_CONNECTED) - isConnected can be set here
}
static void ip_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data){
    ESP_LOGW(TAG, "===> ip_event %d  %s", event_id, ip_event_to_str((ip_event_t)event_id));
    // Set connected state
    isConnected = true;
    retryNumber = 0;
}

//------------------------------------------------------------------------------------------------------
// INIT
void initWiFi(const char* ssid, const char* pass){
    // Init NVS
    // Non-volatile storage (NVS) library is designed to store key-value pairs in flash.
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize the underlying TCP/IP stack (typically lwIP) for network interfaces on Espressif chips
    ESP_ERROR_CHECK(esp_netif_init());

    // Create ESP-IDF's shared default event loop, 
    // which system components (like Wi-Fi) and application code use to post and handle events.
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // esp_netif_create_default_wifi_sta() is an ESP-IDF function 
    // that creates and returns a default network interface (esp_netif_t *) 
    // configured for Wi-Fi Station (STA) mode. It attaches the Wi-Fi driver to the TCP/IP stack and registers default Wi-Fi/IP event 
    esp_netif_create_default_wifi_sta();

    // initializes the Wi-Fi driver, allocates required resources (control structures, 
    // RX/TX buffers, NVS state), and starts the Wi-Fi task.
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register an event handler callback instance with the default event loop to respond to specific events
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &ip_event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    //--------------------------------------------------------------------------------------------------                                                    
    // Config and start wifi station
    wifi_sta_config_t sta={};
    strcpy((char*)sta.ssid,     ssid);
    strcpy((char*)sta.password, pass);
    sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    strcpy((char*)sta.sae_h2e_identifier, "");
    sta.disable_wpa3_compatible_mode = 0;
    wifi_config_t wifi_config = { .sta = sta };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA) );
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config) );
    ESP_ERROR_CHECK(esp_wifi_start() );

    //-----------------------------------------------------------------------
    // Create reconnection timer
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));
}
