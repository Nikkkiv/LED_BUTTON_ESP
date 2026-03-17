#include <stdint.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"

#include "config.h"
#include "events.h"
#include "button_service.h"
#include "button_fsm.h"

typedef struct {
    uint32_t time_ms;
    uint8_t level;
} button_edge_t;

static const char *TAG = "button_service";

static QueueHandle_t s_button_isr_queue = NULL;
static QueueHandle_t s_app_evt_queue = NULL;

static uint32_t button_now_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

static void button_send_app_event(app_event_type_t type)
{
    app_event_t evt = {
        .type = type,
        .value = 0
    };

    if (xQueueSend(s_app_evt_queue, &evt, 0) != pdPASS) {
        ESP_LOGW(TAG, "app event queue full, drop evt=%d", (int)type);
    }
}

static void button_handle_fsm_event(button_fsm_event_t evt)
{
    switch (evt) {
    case BUTTON_FSM_EVENT_SINGLE:
        button_send_app_event(APP_EVT_BUTTON_SINGLE);
        break;

    case BUTTON_FSM_EVENT_DOUBLE:
        button_send_app_event(APP_EVT_BUTTON_DOUBLE);
        break;

    case BUTTON_FSM_EVENT_LONG_START:
        button_send_app_event(APP_EVT_BUTTON_LONG_START);
        break;

    case BUTTON_FSM_EVENT_LONG_REPEAT:
        button_send_app_event(APP_EVT_BUTTON_LONG_REPEAT);
        break;

    case BUTTON_FSM_EVENT_LONG_STOP:
        button_send_app_event(APP_EVT_BUTTON_LONG_STOP);
        break;

    case BUTTON_FSM_EVENT_NONE:
    default:
        break;
    }
}

static void IRAM_ATTR button_gpio_isr_handler(void *arg)
{
    (void)arg;

    BaseType_t hp_task_woken = pdFALSE;

    button_edge_t edge = {
        .time_ms = (uint32_t)(xTaskGetTickCountFromISR() * portTICK_PERIOD_MS),
        .level = (uint8_t)gpio_get_level(APP_BUTTON_GPIO),
    };

    if (s_button_isr_queue != NULL) {
        xQueueSendFromISR(s_button_isr_queue, &edge, &hp_task_woken);
    }

    if (hp_task_woken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

static void button_task(void *arg)
{
    (void)arg;

    button_fsm_t fsm;
    button_fsm_config_t cfg = {
        .double_click_gap_ms = APP_DOUBLE_CLICK_GAP_MS,
        .long_press_ms = APP_LONG_PRESS_MS,
        .long_repeat_ms = APP_LONG_REPEAT_MS,
    };
    button_fsm_init(&fsm, &cfg);

    uint8_t stable_level = (uint8_t)gpio_get_level(APP_BUTTON_GPIO);
    uint32_t last_accepted_edge_ms = 0;

    ESP_LOGI(TAG, "button task started, initial level=%u", stable_level);

    while (1) {
        button_edge_t edge;
        button_fsm_event_t evt;

        if (xQueueReceive(s_button_isr_queue, &edge, pdMS_TO_TICKS(10)) == pdPASS) {
            /* Сначала даём FSM шанс выдать timeout-based события до текущего времени */
            evt = button_fsm_process_time(&fsm, edge.time_ms);
            button_handle_fsm_event(evt);

            if (edge.level == stable_level) {
                continue;
            }

            if ((edge.time_ms - last_accepted_edge_ms) < APP_DEBOUNCE_MS) {
                continue;
            }

            stable_level = edge.level;
            last_accepted_edge_ms = edge.time_ms;

            if (stable_level == APP_BUTTON_ACTIVE_LEVEL) {
                evt = button_fsm_on_press(&fsm, edge.time_ms);
            } else {
                evt = button_fsm_on_release(&fsm, edge.time_ms);
            }

            button_handle_fsm_event(evt);
        } else {
            evt = button_fsm_process_time(&fsm, button_now_ms());
            button_handle_fsm_event(evt);
        }
    }
}

esp_err_t button_service_init(QueueHandle_t app_evt_queue)
{
    gpio_config_t io_cfg = {
        .pin_bit_mask = (1ULL << APP_BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = (APP_BUTTON_ACTIVE_LEVEL == 0) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = (APP_BUTTON_ACTIVE_LEVEL == 0) ? GPIO_PULLDOWN_DISABLE : GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };

    s_app_evt_queue = app_evt_queue;
    s_button_isr_queue = xQueueCreate(APP_BUTTON_ISR_QUEUE_LEN, sizeof(button_edge_t));

    if (s_button_isr_queue == NULL) {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(gpio_config(&io_cfg));

    esp_err_t err = gpio_install_isr_service(0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }

    ESP_ERROR_CHECK(gpio_isr_handler_add(APP_BUTTON_GPIO, button_gpio_isr_handler, NULL));

    BaseType_t ok = xTaskCreate(
        button_task,
        "button_task",
        APP_BUTTON_TASK_STACK,
        NULL,
        APP_BUTTON_TASK_PRIO,
        NULL
    );

    return (ok == pdPASS) ? ESP_OK : ESP_ERR_NO_MEM;
}