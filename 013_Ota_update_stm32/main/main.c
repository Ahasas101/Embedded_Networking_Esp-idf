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
#include "driver/uart.h"
#include "nvs_flash.h"
#include "sys/socket.h"
#include "arpa/inet.h"
#include <unistd.h>
#include <endian.h>
#include "esp_crt_bundle.h"
#include "esp_https_ota.h"


static const char *TAG = "WIFI";

#define  mqtt_broeker "mqtts://c1c69fb46268432c9313eb1c38a795b7.s1.eu.hivemq.cloud:8883"
#define user_name    "esp32"
#define pass       "Pass@123"
#define OTA_URL "https://github.com/Ahasas101/OTAF_Releases/releases/download/v1.0/001_blink.bin"

#define rx_buffer_size      (int)256

uint8_t rx_buffer[rx_buffer_size]; 



void stm_update(void)
{
        uart_config_t uart2 ={0};
        uart2.baud_rate = 115200;
        uart2.parity = UART_PARITY_EVEN;
        uart2.stop_bits = UART_STOP_BITS_1;
        uart2.data_bits = UART_DATA_8_BITS;
        uart2.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        uart2.source_clk = UART_SCLK_DEFAULT;
        uart_param_config(UART_NUM_2, (const uart_config_t *)&uart2);
        uart_set_pin(UART_NUM_2,17,16,UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        uart_driver_install(UART_NUM_2, rx_buffer_size, 0, 0, NULL, 0);

        //1. Send 0x7F
        uint8_t sync = 0x7F;
        uart_write_bytes(UART_NUM_2, &sync, 1);
        uint8_t rx;
        uart_read_bytes(UART_NUM_2, &rx, 1, pdMS_TO_TICKS(1000));
        if(rx == 0x79)
        {
            ESP_LOGI("Stm32 Bootloader", "Ack Received");
        }
        else
        {
            ESP_LOGI("Stm32 Bootloader", "Failure at sync...");
            return;
        }
        
        uint8_t get[2] = {0x00, 0xFF};
        uart_write_bytes(UART_NUM_2, get, 2);
        rx = 0;
        uart_read_bytes(UART_NUM_2, &rx, 1, pdMS_TO_TICKS(1000));
        if(rx != 0x79)
        {
            ESP_LOGI("Stm32 Bootloader", "Failure at GET...");
            return;
        }
        uint8_t count;
        uart_read_bytes(UART_NUM_2, &count, 1, pdMS_TO_TICKS(1000));
        uart_read_bytes(UART_NUM_2, rx_buffer, count+2, pdMS_TO_TICKS(1000));
        uart_read_bytes(UART_NUM_2, &rx, 1, pdMS_TO_TICKS(1000));
        if(rx != 0x79)
        {
            ESP_LOGI("Stm32 Bootloader", "No Get Ack");
        }



        

        






}

void ota_event_handler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    switch(event_id)
    {
        case ESP_HTTPS_OTA_START:
            ESP_LOGI("OTA", "OTA Started");
            break;

        case ESP_HTTPS_OTA_CONNECTED:
            ESP_LOGI("OTA", "Connected to Server");
            break;

        case ESP_HTTPS_OTA_GET_IMG_DESC:
            ESP_LOGI("OTA", "Reading Image Header");
            break;

        case ESP_HTTPS_OTA_VERIFY_CHIP_ID:
            ESP_LOGI("OTA", "Verifying Chip");
            break;

        case ESP_HTTPS_OTA_DECRYPT_CB:
            ESP_LOGI("OTA", "Decrypt Callback");
            break;

        case ESP_HTTPS_OTA_WRITE_FLASH:
            ESP_LOGI("OTA", "Writing Flash");
            break;

        case ESP_HTTPS_OTA_UPDATE_BOOT_PARTITION:
            ESP_LOGI("OTA", "Updating Boot Partition");
            break;

        case ESP_HTTPS_OTA_FINISH:
            ESP_LOGI("OTA", "OTA Finished");
            break;

        case ESP_HTTPS_OTA_ABORT:
            ESP_LOGI("OTA", "OTA Aborted");
            break;

        default:
            break;
    }
}



void ota_update(void)
{
    esp_http_client_config_t http_config = 
    {
        .url = OTA_URL,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .buffer_size = 8192,
        .buffer_size_tx = 4096,
    };
    esp_https_ota_config_t ota_config = {
    .http_config = &http_config,
};
    esp_err_t err = esp_https_ota(&ota_config);
        if(err == ESP_OK)
    {
        ESP_LOGI("OTA","Update Success");
        esp_restart();
    }
    else
    {
        ESP_LOGI("OTA","Update Failed");
    }


}

void ota_task(void *arg)
{
    ESP_ERROR_CHECK(esp_event_handler_register(ESP_HTTPS_OTA_EVENT, ESP_EVENT_ANY_ID, &ota_event_handler, NULL));
    ota_update();
    vTaskDelete(NULL);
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
            xTaskCreate(ota_task,"ota_task",8192,NULL,5, NULL);

        }
    }

void wifi_setup(void)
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

void app_main(void)
{
    //wifi_setup();
    stm_update();
    while(1)
    {

    }


}  
