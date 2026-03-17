#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_log.h"

#include "config.h"
#include "events.h"
#include "led_service.h"
#include "pwm_logic.h"

static const char *TAG = "led_service";

static QueueHandle_t s_app_evt_queue = NULL;
static volatile int s_pwm_percent = 0;
static pwm_logic_direction_t s_long_dir = PWM_LOGIC_DIR_UP;
static portMUX_TYPE s_pwm_lock = portMUX_INITIALIZER_UNLOCKED;

static uint32_t led_max_duty(void)
{
    return (1U << APP_LED_PWM_RESOLUTION) - 1U;
}

static uint32_t led_percent_to_duty(int percent)
{
    percent = pwm_logic_apply_set(percent);
    return (uint32_t)((percent * (int)led_max_duty()) / 100);
}

static void led_apply_percent_hw(int percent)
{
    const uint32_t duty = led_percent_to_duty(percent);

    ESP_ERROR_CHECK(ledc_set_duty(APP_LED_PWM_MODE, APP_LED_PWM_CHANNEL, duty));
    ESP_ERROR_CHECK(ledc_update_duty(APP_LED_PWM_MODE, APP_LED_PWM_CHANNEL));
}

static void led_set_percent(int percent)
{
    portENTER_CRITICAL(&s_pwm_lock);
    s_pwm_percent = pwm_logic_apply_set(percent);
    portEXIT_CRITICAL(&s_pwm_lock);

    led_apply_percent_hw(s_pwm_percent);
    ESP_LOGI(TAG, "PWM = %d%%", s_pwm_percent);
}

int led_service_get_percent(void)
{
    int value;

    portENTER_CRITICAL(&s_pwm_lock);
    value = s_pwm_percent;
    portEXIT_CRITICAL(&s_pwm_lock);

    return value;
}

static void led_task(void *arg)
{
    (void)arg;

    app_event_t evt;

    while (1) {
        if (xQueueReceive(s_app_evt_queue, &evt, portMAX_DELAY) != pdPASS) {
            continue;
        }

        int current = led_service_get_percent();
        int next = current;

        switch (evt.type) {
        case APP_EVT_BUTTON_SINGLE:
            next = pwm_logic_apply_single(current);
            led_set_percent(next);
            break;

        case APP_EVT_BUTTON_DOUBLE:
            next = pwm_logic_apply_double(current);
            led_set_percent(next);
            break;

        case APP_EVT_BUTTON_LONG_START:
            /* Состояние long press началось. Менять PWM начнём на LONG_REPEAT */
            break;

        case APP_EVT_BUTTON_LONG_REPEAT:
            next = pwm_logic_apply_long_step(current, &s_long_dir);
            led_set_percent(next);
            break;

        case APP_EVT_BUTTON_LONG_STOP:
            break;

        case APP_EVT_UART_SET_PWM:
            next = pwm_logic_apply_set(evt.value);
            led_set_percent(next);
            break;

        default:
            break;
        }
    }
}

esp_err_t led_service_init(QueueHandle_t app_evt_queue)
{
    const ledc_timer_config_t timer_cfg = {
        .speed_mode = APP_LED_PWM_MODE,
        .timer_num = APP_LED_PWM_TIMER,
        .duty_resolution = APP_LED_PWM_RESOLUTION,
        .freq_hz = APP_LED_PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };

    const ledc_channel_config_t ch_cfg = {
        .gpio_num = APP_LED_GPIO,
        .speed_mode = APP_LED_PWM_MODE,
        .channel = APP_LED_PWM_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = APP_LED_PWM_TIMER,
        .duty = 0,
        .hpoint = 0,
        .sleep_mode = LEDC_SLEEP_MODE_NO_ALIVE_NO_PD,
    };

    s_app_evt_queue = app_evt_queue;

    ESP_ERROR_CHECK(ledc_timer_config(&timer_cfg));
    ESP_ERROR_CHECK(ledc_channel_config(&ch_cfg));

    led_set_percent(0);

    BaseType_t ok = xTaskCreate(
        led_task,
        "led_task",
        APP_LED_TASK_STACK,
        NULL,
        APP_LED_TASK_PRIO,
        NULL
    );

    return (ok == pdPASS) ? ESP_OK : ESP_ERR_NO_MEM;
}