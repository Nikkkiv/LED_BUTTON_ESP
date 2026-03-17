idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES button common led_pwm uart_console)
