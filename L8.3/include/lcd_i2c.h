#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "driver/i2c.h"
#include <stdbool.h>

// LCD structure
typedef struct {
    i2c_port_t i2c_port;
    uint8_t address;
    uint8_t cols;
    uint8_t rows;
    bool backlight;
} lcd_i2c_t;

// Config structure
typedef struct {
    i2c_port_t i2c_port;
    gpio_num_t sda_gpio;
    gpio_num_t scl_gpio;
    uint8_t address;
    uint8_t cols;
    uint8_t rows;
    uint32_t clk_speed_hz;
    bool backlight;
} lcd_i2c_config_t;

// Functions
esp_err_t lcd_i2c_init(lcd_i2c_t *lcd, lcd_i2c_config_t *config);
void lcd_i2c_clear(lcd_i2c_t *lcd);
void lcd_i2c_set_cursor(lcd_i2c_t *lcd, uint8_t col, uint8_t row);
void lcd_i2c_write_str(lcd_i2c_t *lcd, const char *str);
void lcd_i2c_write_char(lcd_i2c_t *lcd, char c);

#endif