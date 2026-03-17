idf_component_register(SRCS "ringbuf.c" "uart_parser.c" "uart_service.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common led_pwm esp_driver_uart)
