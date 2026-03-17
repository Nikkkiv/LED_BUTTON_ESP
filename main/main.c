#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

#include "config.h"
#include "events.h"
#include "button_service.h"
#include "led_service.h"
#include "uart_service.h"

static const char *TAG = "main";

void app_main(void)
{
    QueueHandle_t app_evt_queue = xQueueCreate(APP_EVENT_QUEUE_LEN, sizeof(app_event_t));
    configASSERT(app_evt_queue != NULL);

    ESP_LOGI(TAG, "Application start");

    ESP_ERROR_CHECK(led_service_init(app_evt_queue));
    ESP_ERROR_CHECK(button_service_init(app_evt_queue));
    ESP_ERROR_CHECK(uart_service_init(app_evt_queue));

    ESP_LOGI(TAG, "All services started");

    /* main как отдельная задача больше не нужен */
    vTaskDelete(NULL);
}