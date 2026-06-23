    #include <stdio.h>
    #include <string.h>
    #include "freertos/FreeRTOS.h"
    #include "freertos/task.h"
    #include "driver/gpio.h"
    #include "esp_log.h"
    #include "sdkconfig.h"
    #include "esp_wifi.h"
    #include "esp_netif.h"
    #include "esp_event.h"
    #include "esp_wifi_default.h"
    #include "nvs_flash.h"
    #include "sys/socket.h"
    #include "arpa/inet.h"
    #include <unistd.h>
    #include <endian.h>

    static const char *TAG = "WIFI";
    #define server_port     (int)5000
    #define server_ip       "10.146.220.96"


    void tcp_client(void)
    {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        int err;
        if(sock < 0)
        {
            ESP_LOGI("SOCKET", "Socket init failed...");
            return;
        }
        struct sockaddr_in server_addr = {0};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port =  htons(server_port);

        /*Below api is used to copy the server ip in the form that is required by the connect */
        inet_pton(AF_INET, server_ip, &server_addr.sin_addr.s_addr);
        err = connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
        if(err != 0)
        {
            ESP_LOGI("SOCKET", "Connet api failed...");
            close(sock);
            return;
        }

        /*Sending test data*/
        char tx[] = "Hello from ESP32, life is beautiful!!!";
        int len = send(sock, tx, strlen(tx), 0);
        if(len < 0)
        {
            ESP_LOGI("SOCKET", "Send api failed...");
            close(sock);
            return;
        }
        char rx[100];
        
        int rx_len = recv(sock, rx, sizeof(rx)-1, 0);
        if(rx_len < 0)
        {
            ESP_LOGI("SOCKET", "Receive failed...");
        }
        rx[rx_len] = '\0';
        ESP_LOGI("SOCEKT", "Received: %s",rx);
        close(sock);

    }

 void wifi_event_handler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
    {
        if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
        {
            ESP_LOGI(TAG, "WiFi Started");
            ESP_ERROR_CHECK(esp_wifi_connect());
        }
        else if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
        {
            ESP_LOGI(TAG, "Wifi disconnected trying to reconnect...");
            ESP_ERROR_CHECK(esp_wifi_connect());
        }
        else if(event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
        {
            ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
            tcp_client();

        }
    }


    void app_main(void)
    {
        //0. Initiliaze the nvs flash
        ESP_ERROR_CHECK(nvs_flash_init());


        //1. Initilaize the networking stack using esp net if
        ESP_ERROR_CHECK(esp_netif_init());
    
        //2. Create a default  event loop
        ESP_ERROR_CHECK(esp_event_loop_create_default());


        //3. This creates the default wifi sta interface, dhcp client, default routing, lwip binding
        esp_netif_create_default_wifi_sta();


        //4. Now initialize the wifi driver
        wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
        ESP_ERROR_CHECK(esp_wifi_init(&config));


        //5. Now lets register the event handlers for wifi and sta
        ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
        ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));
    
        //6. Configure password and ssid for station mode
        wifi_config_t wifi_config = {0};
        strcpy((char *)wifi_config.sta.ssid, "POCO X7");
        strcpy((char *)wifi_config.sta.password, "thereispassword");

        //7. Set the wifi mode
        esp_wifi_set_mode(WIFI_MODE_STA);
        
        //8. Apply the configurations
        esp_wifi_set_config(WIFI_IF_STA, &wifi_config);

        //9. Start the wifi
        esp_wifi_start();

}  
