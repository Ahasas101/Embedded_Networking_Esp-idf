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
#include "mqtt_client.h"
#include "esp_crt_bundle.h"


static const char *TAG = "WIFI";

#define  mqtt_broeker "mqtts://c1c69fb46268432c9313eb1c38a795b7.s1.eu.hivemq.cloud:8883"
#define user_name    "esp32"
#define pass       "Pass@123"

void mqtt_publish(esp_mqtt_event_handle_t event)
{
    esp_mqtt_client_publish(event->client, "test/esp32", "Hello MQTT", 0, 1, 0);

}

void mqtt_subscribe(esp_mqtt_event_handle_t event)
{
    esp_mqtt_client_subscribe(event->client, "test/esp32", 1);
}

void mqtt_event_handler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    esp_mqtt_event_handle_t event =(esp_mqtt_event_handle_t)event_data;

    switch(event->event_id)
    {
        case MQTT_EVENT_CONNECTED:
                ESP_LOGI("MQTT", "Connected to Broker");
                #if 1
                mqtt_subscribe(event);
                #endif
                mqtt_publish(event);
                break;

        case MQTT_EVENT_SUBSCRIBED:
                ESP_LOGI("MQTT", "Subscribed to Broker");
                break;
        
        case MQTT_EVENT_PUBLISHED:
                ESP_LOGI("MQTT", "Published data to Broker");
                break;
        
        case MQTT_EVENT_DATA:
                ESP_LOGI("MQTT", "Topic=%.*s", event->topic_len, event->topic);
                ESP_LOGI("MQTT", "Data=%.*s", event->data_len, event->data);
                break;

        case MQTT_EVENT_DISCONNECTED:
                ESP_LOGI("MQTT","Disconnected");
                break;

        default:
            break;
    }

}




void mqtt_client_init(void)
{
    /*1. Mqtt client init*/
    esp_mqtt_client_handle_t client_handle;
    esp_mqtt_client_config_t config = {
            .broker.address.uri = mqtt_broeker,
            .broker.verification.crt_bundle_attach = esp_crt_bundle_attach,
            .credentials.username = user_name,
            .credentials.authentication.password = pass
    };
    client_handle = esp_mqtt_client_init(&config);

    /*2. Mqtt event handler registration*/
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(client_handle,
                                         MQTT_EVENT_ANY,
                                         &mqtt_event_handler,
                                         NULL));
    
    /*3. Connect the client*/
    ESP_ERROR_CHECK(esp_mqtt_client_start(client_handle));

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
            mqtt_client_init();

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


        //5. Now lets register the event handlers for wifi, sta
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
