#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

#include "lcd_i2c.h"

static const char *TAG = "LAB8";

/* LCD object */
static lcd_i2c_t lcd;

/* Queue handle */
QueueHandle_t initialQueue;

/* ---------------- Producer Tasks ---------------- */

void producer_A(void *pvParameters) {
    char c = 'A';

    while (1) {
        xQueueSend(initialQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Producer A sent: %c", c);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void producer_B(void *pvParameters) {
    char c = 'B';

    while (1) {
        xQueueSend(initialQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Producer B sent: %c", c);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

void producer_C(void *pvParameters) {
    char c = 'C';

    while (1) {
        xQueueSend(initialQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Producer C sent: %c", c);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* ---------------- Consumer Task ---------------- */

void consumer_task(void *pvParameters) {
    char received;

    while (1) {
        xQueueReceive(initialQueue, &received, portMAX_DELAY);

        ESP_LOGI(TAG, "Consumer received: %c", received);

        /* Update LCD */
        lcd_i2c_clear(&lcd);

        lcd_i2c_set_cursor(&lcd, 0, 0);
        lcd_i2c_write_str(&lcd, "Received:");

        lcd_i2c_set_cursor(&lcd, 0, 1);
        lcd_i2c_write_char(&lcd, received);
    }
}

/* ---------------- Heartbeat Task ---------------- */

void heartbeat_task(void *pvParameters) {
    while (1) {
        ESP_LOGI(TAG, "System Alive");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* ---------------- Main ---------------- */

void app_main(void) {

    /* LCD configuration */
    lcd_i2c_config_t lcd_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_gpio = GPIO_NUM_21,
        .scl_gpio = GPIO_NUM_22,
        .address = 0x27,
        .cols = 16,
        .rows = 2,
        .clk_speed_hz = 100000,
        .backlight = true,
    };

    /* Initialize LCD */
    ESP_ERROR_CHECK(lcd_i2c_init(&lcd, &lcd_cfg));
    lcd_i2c_clear(&lcd);

    /* Create queue (10 characters max) */
    initialQueue = xQueueCreate(10, sizeof(char));

    if (initialQueue == NULL) {
        ESP_LOGE(TAG, "Queue creation failed!");
        return;
    }

    /* Create tasks */
    xTaskCreate(producer_A, "ProducerA", 2048, NULL, 2, NULL);
    xTaskCreate(producer_B, "ProducerB", 2048, NULL, 2, NULL);
    xTaskCreate(producer_C, "ProducerC", 2048, NULL, 2, NULL);

    xTaskCreate(consumer_task, "Consumer", 4096, NULL, 2, NULL);
    xTaskCreate(heartbeat_task, "Heartbeat", 2048, NULL, 1, NULL);

    ESP_LOGI(TAG, "System Started");
}