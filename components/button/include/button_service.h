#pragma once

#include "freertos/queue.h"
#include "esp_err.h"

esp_err_t button_service_init(QueueHandle_t app_evt_queue);