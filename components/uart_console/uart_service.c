#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"

#include "config.h"
#include "events.h"
#include "led_service.h"
#include "ringbuf.h"
#include "uart_parser.h"
#include "uart_service.h"

static const char *TAG = "uart_service";

static QueueHandle_t s_app_evt_queue = NULL;

static void uart_send_text(const char *text)
{
    uart_write_bytes(APP_UART_PORT, text, strlen(text));
}

static void uart_handle_line(const char *line)
{
    uart_cmd_t cmd = uart_parser_parse_line(line);

    switch (cmd.type) {
    case UART_CMD_GET_PWM: {
        char resp[16];
        snprintf(resp, sizeof(resp), "%d\r\n", led_service_get_percent());
        uart_send_text(resp);
        break;
    }

    case UART_CMD_SET_PWM: {
        app_event_t evt = {
            .type = APP_EVT_UART_SET_PWM,
            .value = cmd.value,
        };

        if (xQueueSend(s_app_evt_queue, &evt, pdMS_TO_TICKS(10)) == pdPASS) {
            uart_send_text("OK\r\n");
        } else {
            uart_send_text("ERR BUSY\r\n");
        }
        break;
    }

    case UART_CMD_INVALID:
    default:
        uart_send_text("ERR\r\n");
        break;
    }
}

static void uart_task(void *arg)
{
    (void)arg;

    uint8_t rx_chunk[APP_UART_READ_CHUNK];
    ringbuf256_t rb;
    bool discarding_until_eol = false;

    ringbuf256_init(&rb);

    ESP_LOGI(TAG, "uart task started on UART%d", APP_UART_PORT);

    while (1) {
        int len = uart_read_bytes(
            APP_UART_PORT,
            rx_chunk,
            sizeof(rx_chunk),
            pdMS_TO_TICKS(50)
        );

        if (len <= 0) {
            continue;
        }

        for (int i = 0; i < len; i++) {
            const uint8_t ch = rx_chunk[i];

            if (discarding_until_eol) {
                if (ch == '\r' || ch == '\n') {
                    discarding_until_eol = false;
                    ringbuf256_reset(&rb);
                    uart_send_text("ERR OVERFLOW\r\n");
                }
                continue;
            }

            if (!ringbuf256_push(&rb, ch)) {
                ringbuf256_reset(&rb);
                discarding_until_eol = true;
                ESP_LOGW(TAG, "ring buffer overflow, discard current frame");
                continue;
            }

            if (ch == '\r' || ch == '\n') {
                char line[APP_RINGBUF_SIZE];

                if (ringbuf256_read_line(&rb, line, sizeof(line))) {
                    ESP_LOGI(TAG, "RX line: \"%s\"", line);
                    uart_handle_line(line);
                }
            }
        }
    }
}

esp_err_t uart_service_init(QueueHandle_t app_evt_queue)
{
    const uart_config_t uart_cfg = {
        .baud_rate = APP_UART_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    s_app_evt_queue = app_evt_queue;

    ESP_ERROR_CHECK(uart_driver_install(APP_UART_PORT, 1024, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(APP_UART_PORT, &uart_cfg));
    ESP_ERROR_CHECK(uart_set_pin(
        APP_UART_PORT,
        APP_UART_TX_GPIO,
        APP_UART_RX_GPIO,
        UART_PIN_NO_CHANGE,
        UART_PIN_NO_CHANGE
    ));

    BaseType_t ok = xTaskCreate(
        uart_task,
        "uart_task",
        APP_UART_TASK_STACK,
        NULL,
        APP_UART_TASK_PRIO,
        NULL
    );

    return (ok == pdPASS) ? ESP_OK : ESP_ERR_NO_MEM;
}