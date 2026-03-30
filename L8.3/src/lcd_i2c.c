#include "lcd_i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"

#define LCD_BACKLIGHT 0x08
#define ENABLE 0x04

static void lcd_send_byte(lcd_i2c_t *lcd, uint8_t data) {
    i2c_master_write_to_device(
        lcd->i2c_port,
        lcd->address,
        &data,
        1,
        1000 / portTICK_PERIOD_MS
    );
}

static void lcd_toggle_enable(lcd_i2c_t *lcd, uint8_t data) {
    lcd_send_byte(lcd, data | ENABLE);
    vTaskDelay(pdMS_TO_TICKS(1));
    lcd_send_byte(lcd, data & ~ENABLE);
    vTaskDelay(pdMS_TO_TICKS(1));
}

static void lcd_send(lcd_i2c_t *lcd, uint8_t data, uint8_t mode) {
    uint8_t high = data & 0xF0;
    uint8_t low = (data << 4) & 0xF0;

    lcd_send_byte(lcd, high | mode | LCD_BACKLIGHT);
    lcd_toggle_enable(lcd, high | mode | LCD_BACKLIGHT);

    lcd_send_byte(lcd, low | mode | LCD_BACKLIGHT);
    lcd_toggle_enable(lcd, low | mode | LCD_BACKLIGHT);
}

static void lcd_cmd(lcd_i2c_t *lcd, uint8_t cmd) {
    lcd_send(lcd, cmd, 0);
}

static void lcd_data(lcd_i2c_t *lcd, uint8_t data) {
    lcd_send(lcd, data, 1);
}

esp_err_t lcd_i2c_init(lcd_i2c_t *lcd, lcd_i2c_config_t *config) {

    lcd->i2c_port = config->i2c_port;
    lcd->address = config->address;
    lcd->cols = config->cols;
    lcd->rows = config->rows;
    lcd->backlight = config->backlight;

    // I2C config
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = config->sda_gpio,
        .scl_io_num = config->scl_gpio,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = config->clk_speed_hz
    };

    i2c_param_config(config->i2c_port, &i2c_conf);
    i2c_driver_install(config->i2c_port, I2C_MODE_MASTER, 0, 0, 0);

    vTaskDelay(pdMS_TO_TICKS(50));

    lcd_cmd(lcd, 0x33);
    lcd_cmd(lcd, 0x32);
    lcd_cmd(lcd, 0x28);
    lcd_cmd(lcd, 0x0C);
    lcd_cmd(lcd, 0x06);
    lcd_cmd(lcd, 0x01);

    return ESP_OK;
}

void lcd_i2c_clear(lcd_i2c_t *lcd) {
    lcd_cmd(lcd, 0x01);
}

void lcd_i2c_set_cursor(lcd_i2c_t *lcd, uint8_t col, uint8_t row) {
    uint8_t addr = (row == 0) ? 0x80 : 0xC0;
    lcd_cmd(lcd, addr + col);
}

void lcd_i2c_write_char(lcd_i2c_t *lcd, char c) {
    lcd_data(lcd, c);
}

void lcd_i2c_write_str(lcd_i2c_t *lcd, const char *str) {
    while (*str) {
        lcd_data(lcd, *str++);
    }
}