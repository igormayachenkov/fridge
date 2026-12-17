#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>
#include <netdb.h>            // struct addrinfo
#include <arpa/inet.h>
#include "backend.h"

static const char *TAG = "backend";

bool Backend::send_receive(const char* message, char* response, int resp_len){
    ESP_LOGW(TAG, "send_receive '%s'", message);

    int sock=-1; // the socket
    //char rx_buffer[128];
    //char host_ip[] = host;
    int addr_family = 0;
    int ip_protocol = 0;
    int err = 0;

    bool result = false;
    try{
        struct sockaddr_in dest_addr;
        inet_pton(AF_INET, host, &dest_addr.sin_addr);
        dest_addr.sin_family = AF_INET;
        dest_addr.sin_port = htons(port);
        addr_family = AF_INET;
        ip_protocol = IPPROTO_IP;

        // Create socket
        sock =  socket(addr_family, SOCK_STREAM, ip_protocol);
        if (sock < 0) throw "Unable to create socket"; 
        ESP_LOGI(TAG, "Socket created: %d, connecting to %s:%d",sock, host, port);

        // Connect
        err = connect(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        if (err != 0) throw "Unable to connect";
        ESP_LOGI(TAG, "Successfully connected");

        // Send
        err = send(sock, message, strlen(message), 0);
        if (err < 0) throw "Error occurred during sending";
        ESP_LOGI(TAG, "Successfully sent");

        // Receive
        int len = recv(sock, response, resp_len - 1, 0);
        // Error occurred during receiving
        if (len < 0) throw "recv failed";
        response[len] = 0; // Null-terminate whatever we received and treat like a string
        ESP_LOGI(TAG, "Received %d bytes", len);
        ESP_LOGI(TAG, "%s", response);
        result = true;
    }catch(char const* e){
        ESP_LOGE(TAG, "%s: %s", e, strerror(errno));
        result = false;
    }catch(...){
        ESP_LOGE(TAG, "error");
        result = false;
    }

    // Close socket
    if (sock != -1) {
        ESP_LOGI(TAG, "Shutting down socket...");
        shutdown(sock, 0);
        close(sock);
    }

    return result;
}
