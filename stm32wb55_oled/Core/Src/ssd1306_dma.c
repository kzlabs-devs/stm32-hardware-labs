#include "ssd1306_dma.h"
#include <stdlib.h>
#include <string.h>

static I2C_HandleTypeDef *s_hi2c = NULL;
static uint8_t s_addr = 0x3C << 1;
static uint8_t s_fb[SSD1306_FB_SIZE];
static volatile uint8_t s_dma_busy = 0;

static void _cmd(uint8_t c) {
    HAL_I2C_Mem_Write(s_hi2c, s_addr, 0x00, I2C_MEMADD_SIZE_8BIT, &c, 1, 20);
}

uint8_t ssd1306_init(I2C_HandleTypeDef *hi2c) {
    s_hi2c = hi2c;
    HAL_Delay(50);

    if (HAL_I2C_IsDeviceReady(s_hi2c, 0x3C << 1, 3, 20) == HAL_OK) {
        s_addr = 0x3C << 1;
    } else if (HAL_I2C_IsDeviceReady(s_hi2c, 0x3D << 1, 3, 20) == HAL_OK) {
        s_addr = 0x3D << 1;
    } else {
        return 0;
    }

    static const uint8_t init_seq[] = {
        0xAE,       // Display OFF
        0x20, 0x00, // Horizontal Addressing Mode (allows 1024-byte single DMA flush!)
        0xB0,       // Page start 0
        0xC8,       // COM scan dir remapped
        0x00,       // Low col 0
        0x10,       // High col 0
        0x40,       // Start line 0
        0x81, 0xCF, // Contrast
        0xA1,       // Segment remap
        0xA6,       // Normal display
        0xA8, 0x3F, // Multiplex 1/64
        0xA4,       // Resume RAM content
        0xD3, 0x00, // Display offset 0
        0xD5, 0x80, // Clock divide
        0xD9, 0xF1, // Pre-charge
        0xDA, 0x12, // COM pins
        0xDB, 0x40, // VCOMH
        0x8D, 0x14, // Charge pump ON
        0xAF        // Display ON
    };

    for (uint16_t i = 0; i < sizeof(init_seq); i++) {
        _cmd(init_seq[i]);
    }

    ssd1306_clear();
    ssd1306_flush_dma();
    while (ssd1306_is_busy()) {}
    return 1;
}

void ssd1306_clear(void) {
    memset(s_fb, 0, sizeof(s_fb));
}

void ssd1306_set_pixel(int16_t x, int16_t y, uint8_t on) {
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) return;
    uint16_t idx = (uint16_t)x + ((uint16_t)(y >> 3) * SSD1306_WIDTH);
    uint8_t mask = (uint8_t)(1U << (y & 7));
    if (on) s_fb[idx] |= mask;
    else    s_fb[idx] &= (uint8_t)~mask;
}

void ssd1306_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t on) {
    int16_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int16_t dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    for (;;) {
        ssd1306_set_pixel(x0, y0, on);
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void ssd1306_fill_round_rect(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t r, uint8_t on) {
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    int16_t x1 = x0 + w - 1, y1 = y0 + h - 1;
    int32_t r2 = (int32_t)r * r;
    for (int16_t y = y0; y <= y1; y++) {
        for (int16_t x = x0; x <= x1; x++) {
            int16_t cx = (x < x0 + r) ? (x0 + r) : ((x > x1 - r) ? (x1 - r) : x);
            int16_t cy = (y < y0 + r) ? (y0 + r) : ((y > y1 - r) ? (y1 - r) : y);
            int32_t dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy <= r2) ssd1306_set_pixel(x, y, on);
        }
    }
}

void ssd1306_fill_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t on) {
    int16_t minX = x0 < x1 ? (x0 < x2 ? x0 : x2) : (x1 < x2 ? x1 : x2);
    int16_t maxX = x0 > x1 ? (x0 > x2 ? x0 : x2) : (x1 > x2 ? x1 : x2);
    int16_t minY = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
    int16_t maxY = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
    for (int16_t y = minY; y <= maxY; y++) {
        for (int16_t x = minX; x <= maxX; x++) {
            int32_t w0 = (int32_t)(x - x0) * (y1 - y0) - (int32_t)(y - y0) * (x1 - x0);
            int32_t w1 = (int32_t)(x - x1) * (y2 - y1) - (int32_t)(y - y1) * (x2 - x1);
            int32_t w2 = (int32_t)(x - x2) * (y0 - y2) - (int32_t)(y - y2) * (x0 - x2);
            if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                ssd1306_set_pixel(x, y, on);
            }
        }
    }
}

void ssd1306_fill_ellipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint8_t on) {
    if (rx <= 0 || ry <= 0) return;
    int32_t rx2 = (int32_t)rx * rx, ry2 = (int32_t)ry * ry;
    for (int16_t y = -ry; y <= ry; y++) {
        for (int16_t x = -rx; x <= rx; x++) {
            if ((int32_t)x * x * ry2 + (int32_t)y * y * rx2 <= rx2 * ry2) {
                ssd1306_set_pixel(cx + x, cy + y, on);
            }
        }
    }
}

void ssd1306_glitch_band(int16_t y_start, int16_t height, int8_t shift_x) {
    uint8_t row_buf[SSD1306_WIDTH];
    for (int16_t y = y_start; y < y_start + height; y++) {
        if (y < 0 || y >= SSD1306_HEIGHT) continue;
        uint16_t page = (uint16_t)(y >> 3);
        uint8_t mask = (uint8_t)(1U << (y & 7));
        for (int16_t x = 0; x < SSD1306_WIDTH; x++) {
            row_buf[x] = (s_fb[x + page * SSD1306_WIDTH] & mask) ? 1 : 0;
        }
        for (int16_t x = 0; x < SSD1306_WIDTH; x++) {
            int16_t sx = (x - shift_x + SSD1306_WIDTH) % SSD1306_WIDTH;
            ssd1306_set_pixel(x, y, row_buf[sx]);
        }
    }
}

uint8_t ssd1306_flush_dma(void) {
    if (!s_hi2c || s_dma_busy) return 0;

    // Reset column & page window so horizontal DMA always starts at (0,0)
    uint8_t win[6] = { 0x21, 0, 127, 0x22, 0, 7 };
    HAL_I2C_Mem_Write(s_hi2c, s_addr, 0x00, I2C_MEMADD_SIZE_8BIT, win, 6, 20);

    s_dma_busy = 1;
    if (HAL_I2C_Mem_Write_DMA(s_hi2c, s_addr, 0x40, I2C_MEMADD_SIZE_8BIT, s_fb, SSD1306_FB_SIZE) != HAL_OK) {
        s_dma_busy = 0;
        return 0;
    }
    return 1;
}

uint8_t ssd1306_is_busy(void) {
    return s_dma_busy;
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == s_hi2c) {
        s_dma_busy = 0;
    }
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == s_hi2c) {
        s_dma_busy = 0;
    }
}
