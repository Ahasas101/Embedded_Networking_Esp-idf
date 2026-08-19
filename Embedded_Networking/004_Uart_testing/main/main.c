    #include <stdio.h>
    #include <string.h>
    #include "freertos/FreeRTOS.h"
    #include "freertos/task.h"
    #include "driver/gpio.h"
    #include "driver/uart.h"
    #include "esp_log.h"
    #include "sdkconfig.h"
    #include "driver/dac_types.h"

    #define rx_buffer_size   (int)256

    char tx_buffer[] = {"Hello, Testing the UART1 interface of ESP32\n"};
    char rx_buffer[rx_buffer_size];
    uint32_t state = 0;
    

    void app_main(void)
    {

        gpio_set_direction(2, GPIO_MODE_OUTPUT); // configure the onboard led
        gpio_set_level(2, 0);
        
        uart_config_t uart1;
        uart1.baud_rate = 115200;
        uart1.parity = UART_PARITY_DISABLE;
        uart1.stop_bits = UART_STOP_BITS_1;
        uart1.data_bits = UART_DATA_8_BITS;
        uart1.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        uart1.source_clk = UART_SCLK_DEFAULT;

        uart_param_config(UART_NUM_2, (const uart_config_t *)&uart1); // uart 2 configured

        // set the uart pins
        uart_set_pin(UART_NUM_2,17,16,UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

        // uart driver install or enable the uart
        uart_driver_install(UART_NUM_2, rx_buffer_size, 0, 0, NULL, 0); 

        // transmitting the test data
        uart_write_bytes(UART_NUM_2, (const void*)tx_buffer, strlen(tx_buffer));

         while(1)
        {
            uart_read_bytes(UART_NUM_2, rx_buffer, 7, portMAX_DELAY);
            if(!strcmp(rx_buffer, "toggle\n"))
            {
                state = !state;
            }
            gpio_set_level(2, state);
            
        }
    }
