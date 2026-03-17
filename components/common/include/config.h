#pragma once

#include "driver/ledc.h"
#include "driver/uart.h"

/* ========= GPIO / PERIPHERALS ========= */

#define APP_LED_GPIO                    2
#define APP_BUTTON_GPIO                 0
#define APP_BUTTON_ACTIVE_LEVEL         0

/* UART для команд: используем UART0 платы */
#define APP_UART_PORT                   UART_NUM_0
#define APP_UART_TX_GPIO                UART_PIN_NO_CHANGE
#define APP_UART_RX_GPIO                UART_PIN_NO_CHANGE
#define APP_UART_BAUDRATE               115200

/* ========= PWM ========= */

#define APP_PWM_MIN_PERCENT             0
#define APP_PWM_MAX_PERCENT             100
#define APP_PWM_STEP_PERCENT            10

#define APP_LED_PWM_FREQ_HZ             5000
#define APP_LED_PWM_RESOLUTION          LEDC_TIMER_10_BIT
#define APP_LED_PWM_MODE                LEDC_LOW_SPEED_MODE
#define APP_LED_PWM_TIMER               LEDC_TIMER_0
#define APP_LED_PWM_CHANNEL             LEDC_CHANNEL_0

/* ========= BUTTON TIMINGS ========= */

#define APP_DEBOUNCE_MS                 40
#define APP_DOUBLE_CLICK_GAP_MS         300
#define APP_LONG_PRESS_MS               800
#define APP_LONG_REPEAT_MS              2000

/* ========= BUFFERS / QUEUES ========= */

#define APP_EVENT_QUEUE_LEN             16
#define APP_BUTTON_ISR_QUEUE_LEN        16
#define APP_RINGBUF_SIZE                256
#define APP_UART_READ_CHUNK             64

/* ========= TASKS ========= */

#define APP_BUTTON_TASK_STACK           4096
#define APP_BUTTON_TASK_PRIO            8

#define APP_LED_TASK_STACK              4096
#define APP_LED_TASK_PRIO               7

#define APP_UART_TASK_STACK             4096
#define APP_UART_TASK_PRIO              6