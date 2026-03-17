#pragma once

#include <stdint.h>

typedef enum {
    APP_EVT_BUTTON_SINGLE = 0,
    APP_EVT_BUTTON_DOUBLE,
    APP_EVT_BUTTON_LONG_START,
    APP_EVT_BUTTON_LONG_REPEAT,
    APP_EVT_BUTTON_LONG_STOP,
    APP_EVT_UART_SET_PWM,
} app_event_type_t;

typedef struct {
    app_event_type_t type;
    int value; /* Используется для APP_EVT_UART_SET_PWM */
} app_event_t;