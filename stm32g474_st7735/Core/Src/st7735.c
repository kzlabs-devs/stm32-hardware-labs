#include "st7735.h"
#include <stdlib.h>

static SPI_HandleTypeDef *s_hspi = NULL;
static uint16_t s_fb[ST7735_FB_PX];
static volatile uint8_t s_dma_busy = 0;

/* IPS 0.96"/0.98" ST7735S 80x160 panel offsets in landscape (MADCTL=0x68) */
#define X_OFFSET 0
#define Y_OFFSET 24

static inline void _cs_low(void)  { HAL_GPIO_WritePin(TFT_CS_PORT,  TFT_CS_PIN,  GPIO_PIN_RESET); }
static inline void _cs_high(void) { HAL_GPIO_WritePin(TFT_CS_PORT,  TFT_CS_PIN,  GPIO_PIN_SET);   }
static inline void _dc_cmd(void)  { HAL_GPIO_WritePin(TFT_DC_PORT,  TFT_DC_PIN,  GPIO_PIN_RESET); }
static inline void _dc_data(void) { HAL_GPIO_WritePin(TFT_DC_PORT,  TFT_DC_PIN,  GPIO_PIN_SET);   }

static void _cmd(uint8_t c) {
    _dc_cmd();
    _cs_low();
    HAL_SPI_Transmit(s_hspi, &c, 1, 20);
    _cs_high();
}

static void _data(const uint8_t *d, uint16_t len) {
    _dc_data();
    _cs_low();
    HAL_SPI_Transmit(s_hspi, (uint8_t *)d, len, 50);
    _cs_high();
}

static void _data1(uint8_t v) {
    _data(&v, 1);
}

static void _set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t buf[4];
    _cmd(0x2A); /* CASET */
    buf[0] = (uint8_t)((x0 + X_OFFSET) >> 8);
    buf[1] = (uint8_t)((x0 + X_OFFSET) & 0xFF);
    buf[2] = (uint8_t)((x1 + X_OFFSET) >> 8);
    buf[3] = (uint8_t)((x1 + X_OFFSET) & 0xFF);
    _data(buf, 4);

    _cmd(0x2B); /* RASET */
    buf[0] = (uint8_t)((y0 + Y_OFFSET) >> 8);
    buf[1] = (uint8_t)((y0 + Y_OFFSET) & 0xFF);
    buf[2] = (uint8_t)((y1 + Y_OFFSET) >> 8);
    buf[3] = (uint8_t)((y1 + Y_OFFSET) & 0xFF);
    _data(buf, 4);

    _cmd(0x2C); /* RAMWR */
}

void st7735_init(SPI_HandleTypeDef *hspi) {
    s_hspi = hspi;

    /* Hardware reset */
    _cs_high();
    HAL_GPIO_WritePin(TFT_RES_PORT, TFT_RES_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(TFT_RES_PORT, TFT_RES_PIN, GPIO_PIN_SET);
    HAL_Delay(120);

    _cmd(0x01); /* SWRESET */
    HAL_Delay(120);
    _cmd(0x11); /* SLPOUT */
    HAL_Delay(120);

    _cmd(0x3A); /* COLMOD: 16-bit RGB565 */
    _data1(0x05);

    _cmd(0x36); /* MADCTL: landscape 180deg flip, BGR */
    _data1(0x68);

    _cmd(0x20); /* INVOFF (this panel variant has normal polarity) */
    _cmd(0x13); /* NORON */
    HAL_Delay(10);
    _cmd(0x29); /* DISPON */
    HAL_Delay(20);

    st7735_clear(TFT_BG);
    st7735_flush_dma();
    while (st7735_is_busy()) {}
}

void st7735_clear(uint16_t color) {
    for (uint32_t i = 0; i < ST7735_FB_PX; i++) {
        s_fb[i] = color;
    }
}

void st7735_set_pixel(int16_t x, int16_t y, uint16_t color) {
    if (x < 0 || x >= ST7735_WIDTH || y < 0 || y >= ST7735_HEIGHT) return;
    s_fb[(uint32_t)y * ST7735_WIDTH + (uint32_t)x] = color;
}

void st7735_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    for (int16_t yy = y; yy < y + h; yy++) {
        if (yy < 0 || yy >= ST7735_HEIGHT) continue;
        for (int16_t xx = x; xx < x + w; xx++) {
            if (xx < 0 || xx >= ST7735_WIDTH) continue;
            s_fb[(uint32_t)yy * ST7735_WIDTH + (uint32_t)xx] = color;
        }
    }
}

void st7735_fill_round_rect(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t r, uint16_t color) {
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
            if (dx * dx + dy * dy <= r2) {
                st7735_set_pixel(x, y, color);
            }
        }
    }
}

void st7735_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    int16_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int16_t dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    for (;;) {
        st7735_set_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

uint8_t st7735_flush_dma(void) {
    if (!s_hspi || s_dma_busy) return 0;
    _set_window(0, 0, ST7735_WIDTH - 1, ST7735_HEIGHT - 1);
    _dc_data();
    _cs_low();
    s_dma_busy = 1;
    if (HAL_SPI_Transmit_DMA(s_hspi, (uint8_t *)s_fb, (uint16_t)(ST7735_FB_PX * 2)) != HAL_OK) {
        s_dma_busy = 0;
        _cs_high();
        return 0;
    }
    return 1;
}

uint8_t st7735_is_busy(void) {
    return s_dma_busy;
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == s_hspi) {
        _cs_high();
        s_dma_busy = 0;
    }
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == s_hspi) {
        _cs_high();
        s_dma_busy = 0;
    }
}
