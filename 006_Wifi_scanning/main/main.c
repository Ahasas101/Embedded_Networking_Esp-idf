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

static const char *TAG = "WIFI_SCAN";
#define MAX_APS 16

void wifi_event_handler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_SCAN_DONE)
    {
        ESP_LOGI(TAG, "Scan Completed");
        uint16_t ap_count = MAX_APS;

        wifi_ap_record_t ap_info[MAX_APS];

        ESP_ERROR_CHECK(
            esp_wifi_scan_get_ap_records(&ap_count, ap_info)
        );

        ESP_LOGI(TAG, "Found %d APs", ap_count);

        for(int i=0;i<ap_count;i++)
        {
            printf(
                "\nSSID    : %s\n"
                "RSSI    : %d dBm\n"
                "Channel : %d\n",

                ap_info[i].ssid,
                ap_info[i].rssi,
                ap_info[i].primary
            );
        }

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

    //5. Now lets register the event handlers for wifi
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL);
    
    //6. Set the wifi mode
    esp_wifi_set_mode(WIFI_MODE_STA);

    //7. Start the wifi
    esp_wifi_start();

    //8. Start the scanning
    ESP_LOGI(TAG, "Scanning...");
    wifi_scan_config_t scan = {0};
    esp_wifi_scan_start(&scan, false);

}   
