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

static const char *TAG = "WIFI";

void wifi_event_handler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        ESP_LOGI(TAG, "WiFi Started");
        esp_wifi_connect();
    }
    else if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGI(TAG, "Wifi disconnected trying to reconnect...");
        esp_wifi_connect();
    }
    else if(event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
    }
}



void app_main(void)
{
    //0. Initiliaze the nvs flash
    nvs_flash_init();

    //1. Initilaize the networking stack using esp net if
    esp_netif_init();
    
    //2. Create a default  event loop
    esp_event_loop_create_default();

    //3. This creates the default wifi sta interface, dhcp client, default routing, lwip binding
    esp_netif_create_default_wifi_sta();

    //4. Now initialize the wifi driver
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&config);

    //5. Now lets register the event handlers for wifi and sta 
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL);
    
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
