idf_component_register(SRCS "button_fsm.c" "button_service.c"
                       INCLUDE_DIRS "include"
                       REQUIRES common esp_driver_gpio)
