#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "sdkconfig.h"

void app_main(void)
{
    gpio_set_direction(2, GPIO_MODE_OUTPUT);
    gpio_set_level(2, 0);
    gpio_set_direction(15, GPIO_MODE_INPUT);
    gpio_set_pull_mode(15, GPIO_PULLUP_ONLY);
    uint32_t state = 1;

    while(1)
    {
        if(gpio_get_level(15) == 0)
        {
             gpio_set_level(2, state);
             vTaskDelay(pdMS_TO_TICKS(100));
             state = !state;
        }
    }
}
