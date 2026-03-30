#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"
#include "driver/adc.h"
#include "driver/gpio.h"

#include "lcd_i2c.h"

static const char *TAG = "LAB8";

/* LCD object */
static lcd_i2c_t lcd;

/* Queues */
static QueueHandle_t lcdQueue;
static QueueHandle_t ledQueue;

/* LED settings */
#define LED_PIN        GPIO_NUM_2
#define THRESHOLD      2000

/* Potentiometer ADC input */
#define POT_ADC_CH     ADC1_CHANNEL_6   // GPIO34

/* ---------------- Producer Task ---------------- */

void sensor_task(void *pvParameters) {
    int pot_value;

    while (1) {
        pot_value = adc1_get_raw(POT_ADC_CH);

        xQueueSend(lcdQueue, &pot_value, portMAX_DELAY);
        xQueueSend(ledQueue, &pot_value, portMAX_DELAY);

        ESP_LOGI(TAG, "Potentiometer value sent: %d", pot_value);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* ---------------- Consumer 1: LCD Task ---------------- */

void lcd_task(void *pvParameters) {
    int receivedValue;
    char line[17];

    while (1) {
        xQueueReceive(lcdQueue, &receivedValue, portMAX_DELAY);

        lcd_i2c_clear(&lcd);

        lcd_i2c_set_cursor(&lcd, 0, 0);
        lcd_i2c_write_str(&lcd, "Pot Value:");

        snprintf(line, sizeof(line), "%d", receivedValue);
        lcd_i2c_set_cursor(&lcd, 0, 1);
        lcd_i2c_write_str(&lcd, line);

        ESP_LOGI(TAG, "LCD updated: %d", receivedValue);
    }
}

/* ---------------- Consumer 2: LED Task ---------------- */

void led_task(void *pvParameters) {
    int receivedValue;

    while (1) {
        xQueueReceive(ledQueue, &receivedValue, portMAX_DELAY);

        if (receivedValue > THRESHOLD) {
            gpio_set_level(LED_PIN, 1);
            ESP_LOGI(TAG, "LED ON");
        } else {
            gpio_set_level(LED_PIN, 0);
            ESP_LOGI(TAG, "LED OFF");
        }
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

    /* Configure LED */
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_PIN, 0);

    /* Configure ADC */
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(POT_ADC_CH, ADC_ATTEN_DB_11);

    /* Create queues */
    lcdQueue = xQueueCreate(5, sizeof(int));
    ledQueue = xQueueCreate(5, sizeof(int));

    if (lcdQueue == NULL || ledQueue == NULL) {
        ESP_LOGE(TAG, "Queue creation failed");
        return;
    }

    /* Create tasks */
    xTaskCreate(sensor_task, "SensorTask", 2048, NULL, 2, NULL);
    xTaskCreate(lcd_task, "LCDTask", 4096, NULL, 2, NULL);
    xTaskCreate(led_task, "LEDTask", 2048, NULL, 2, NULL);
    xTaskCreate(heartbeat_task, "Heartbeat", 2048, NULL, 1, NULL);

    ESP_LOGI(TAG, "System Started");
}

