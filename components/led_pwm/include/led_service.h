#pragma once

#include "freertos/queue.h"
#include "esp_err.h"

esp_err_t led_service_init(QueueHandle_t app_evt_queue);
int led_service_get_percent(void);