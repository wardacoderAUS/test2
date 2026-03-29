#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

static const char *TAG = "LAB8";
QueueHandle_t numberQueue;
/* Producer Task */
void producer_task(void *pvParameters) {
    int count = 0;
    while (1) {
        xQueueSend(numberQueue, &count, portMAX_DELAY);
        ESP_LOGI(TAG, "Produced: %d", count);
        ESP_LOGI(TAG, "Producer: %d at %lu ms", count, (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
        count++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
/* Consumer Task */
void consumer_task(void *pvParameters) {
    int value;
    while (1) {
        xQueueReceive(numberQueue, &value, portMAX_DELAY);
        ESP_LOGI(TAG, "Consumed: %d", value);
        ESP_LOGI(TAG, "Consumer: %d at %lu ms", value, (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
    }
}
/* Heartbeat Task */
void heartbeat_task(void *pvParameters) {
    while (1) {
        ESP_LOGI(TAG, "System Alive");
        ESP_LOGI(TAG, "Heartbeat at %lu ms", (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
        //vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
void app_main(void) {
    numberQueue = xQueueCreate(5, sizeof(int));
    if (numberQueue == NULL) {
        ESP_LOGE(TAG, "Queue creation failed!");
        return;
    }
    xTaskCreate(producer_task, "Producer", 2048, NULL, 2, NULL);
    xTaskCreate(consumer_task, "Consumer", 2048, NULL, 2, NULL);
    xTaskCreate(heartbeat_task, "Heartbeat", 2048, NULL, 1, NULL);
    ESP_LOGI(TAG, "System Started");
}
