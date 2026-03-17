idf_component_register(SRCS "led_service.c" "pwm_logic.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common esp_driver_ledc)
