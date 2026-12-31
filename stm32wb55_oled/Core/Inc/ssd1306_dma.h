#pragma once
#include "main.h"
#include <stdint.h>

#define SSD1306_WIDTH  128
#define SSD1306_HEIGHT 64
#define SSD1306_FB_SIZE (SSD1306_WIDTH * SSD1306_HEIGHT / 8)

uint8_t ssd1306_init(I2C_HandleTypeDef *hi2c);
void ssd1306_clear(void);
void ssd1306_set_pixel(int16_t x, int16_t y, uint8_t on);
void ssd1306_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t on);
void ssd1306_fill_round_rect(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t r, uint8_t on);
void ssd1306_fill_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t on);
void ssd1306_fill_ellipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint8_t on);
void ssd1306_glitch_band(int16_t y_start, int16_t height, int8_t shift_x);
uint8_t ssd1306_flush_dma(void);
uint8_t ssd1306_is_busy(void);
