#pragma once
#include "main.h"
#include <stdint.h>

/* Landscape 160x80 for 0.96"/0.98" IPS ST7735S */
#define ST7735_WIDTH   160
#define ST7735_HEIGHT  80
#define ST7735_FB_PX   (ST7735_WIDTH * ST7735_HEIGHT)

/* Standard RGB565 colors (byte-swapped ready for 8-bit MSB SPI DMA) */
#define RGB565_BE(r, g, b) ((uint16_t)(((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))))
#define ST7735_COLOR(r, g, b) ((uint16_t)((RGB565_BE(r,g,b) >> 8) | (RGB565_BE(r,g,b) << 8)))

#define TFT_BLACK     ST7735_COLOR(0,   0,   0)
#define TFT_BG        ST7735_COLOR(9,   9,  11)
#define TFT_CARD_BG   ST7735_COLOR(18,  14, 12)
#define TFT_NIXIE     ST7735_COLOR(255, 132, 24)
#define TFT_NIXIE_HI  ST7735_COLOR(255, 196, 84)
#define TFT_NIXIE_DIM ST7735_COLOR(110, 44,  6)
#define TFT_GOLD      ST7735_COLOR(212, 160, 52)
#define TFT_GOLD_DIM  ST7735_COLOR(92,  68,  22)
#define TFT_WHITE     ST7735_COLOR(244, 244, 245)

/* Default control pins (configured in gpio.c) */
#define TFT_RES_PORT  GPIOB
#define TFT_RES_PIN   GPIO_PIN_0
#define TFT_DC_PORT   GPIOB
#define TFT_DC_PIN    GPIO_PIN_1
#define TFT_CS_PORT   GPIOA
#define TFT_CS_PIN    GPIO_PIN_6

void st7735_init(SPI_HandleTypeDef *hspi);
void st7735_clear(uint16_t color);
void st7735_set_pixel(int16_t x, int16_t y, uint16_t color);
void st7735_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void st7735_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void st7735_fill_round_rect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color);
uint8_t st7735_flush_dma(void);
uint8_t st7735_is_busy(void);
