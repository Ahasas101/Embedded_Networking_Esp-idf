#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "sdkconfig.h"

#define input_pin   15
#define led_pin     2

volatile uint32_t state = 0;

void IRAM_ATTR input_pin_handler(void *arg)
{
    state = !state;
}

void app_main(void)
{
    gpio_set_direction(led_pin, GPIO_MODE_OUTPUT); // set the direction as output
    gpio_set_level(led_pin, 0); // set the led to low
    gpio_set_direction(input_pin, GPIO_MODE_INPUT); // set the direction as input
    gpio_set_pull_mode(input_pin, GPIO_PULLUP_ONLY); // set to pull up mode
    gpio_set_intr_type(input_pin, GPIO_INTR_POSEDGE); // set to posedge detection
    gpio_install_isr_service(0); //enable the interrupt
    gpio_isr_handler_add(input_pin, input_pin_handler, NULL);  // register your handler
    while(1)
    {
        gpio_set_level(led_pin, state);
        vTaskDelay(pdMS_TO_TICKS(10));


    }
}
