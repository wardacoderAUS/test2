#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "lcd_i2c.h"
static lcd_i2c_t lcd;

QueueHandle_t charQueue;

static const char *TAG = "LAB8_2";

/* Producer 1 Task */
void producer_1(void *pvParameters) {
    char c = 'A';
    while (1) {
        xQueueSend(charQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Produced: %c", c);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* Producer 2 Task */
void producer_2(void *pvParameters) {
    char c = 'B';
    while (1) {
        xQueueSend(charQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Produced: %c", c);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

/* Producer 3 Task */
void producer_3(void *pvParameters) {
    char c = 'C';
    while (1) {
        xQueueSend(charQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Produced: %c", c);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* Consumer Task */
void consumer_task(void *pvParameters) {
    char c;
    while (1) {
        xQueueReceive(charQueue, &c, portMAX_DELAY);
        ESP_LOGI(TAG, "Consumed: %c", c);
        lcd_i2c_clear(&lcd);
        lcd_i2c_set_cursor(&lcd, 0, 0);
        lcd_i2c_write_str(&lcd, "Recieved:");
        lcd_i2c_set_cursor(&lcd, 0, 1);
        lcd_i2c_write_char(&lcd, c);

    }
}

void app_main(void)
{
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
    ESP_ERROR_CHECK(lcd_i2c_init(&lcd, &lcd_cfg));

    charQueue = xQueueCreate(5, sizeof(char));
    if (charQueue == NULL) {
        ESP_LOGE(TAG, "Queue creation failed!");
        return;
    }
    xTaskCreate(producer_1, "Producer1", 2048, NULL, 2, NULL);
    xTaskCreate(producer_2, "Producer2", 2048, NULL, 2, NULL);
    xTaskCreate(producer_3, "Producer3", 2048, NULL, 2, NULL);
    xTaskCreate(consumer_task, "Consumer", 2048, NULL, 2, NULL);
    ESP_LOGI(TAG, "System Started");
    
}
