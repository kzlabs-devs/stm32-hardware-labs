/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "st7735.h"
#include "tft_nixie_digits.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
typedef struct {
  float r, g, b;
} rgb_f_t;

static const rgb_f_t k_nixie_palettes[5] = {
  { 1.00f, 0.34f, 0.04f }, /* 0: Classic Nixie Orange */
  { 1.00f, 0.72f, 0.22f }, /* 1: ENIG Gold / Warm Amber */
  { 0.16f, 0.96f, 0.54f }, /* 2: VFD Emerald Mint */
  { 0.18f, 0.76f, 1.00f }, /* 3: Electric Cyan */
  { 0.78f, 0.28f, 1.00f }, /* 4: Cyber Violet */
};

static rgb_f_t _current_nixie_tint(uint32_t now) {
  /* Hold each color ~8s, smoothly crossfade over ~2s (10s cycle per color) */
  const uint32_t period = 10000U;
  const uint32_t fade_ms = 2000U;
  uint32_t idx = (now / period) % 5U;
  uint32_t nxt = (idx + 1U) % 5U;
  uint32_t el  = now % period;
  if (el < (period - fade_ms)) return k_nixie_palettes[idx];
  float t = (float)(el - (period - fade_ms)) / (float)fade_ms;
  t = t * t * (3.0f - 2.0f * t); /* smoothstep */
  return (rgb_f_t){
    k_nixie_palettes[idx].r + (k_nixie_palettes[nxt].r - k_nixie_palettes[idx].r) * t,
    k_nixie_palettes[idx].g + (k_nixie_palettes[nxt].g - k_nixie_palettes[idx].g) * t,
    k_nixie_palettes[idx].b + (k_nixie_palettes[nxt].b - k_nixie_palettes[idx].b) * t,
  };
}

/* Subtle organic incandescent shimmer + smooth unified 10s color cycling */
static void _blit_nixie_tube(int16_t x0, int16_t y0, uint8_t d, uint32_t now, uint8_t tube_idx, rgb_f_t tint) {
  const uint16_t *src = tft_nixie_digits[d];
  uint32_t phase = now / 45U + (uint32_t)tube_idx * 37U;
  uint32_t hash = (phase * 1103515245U + 12345U) >> 16;
  int16_t pulse = (int16_t)(10 + (int16_t)(sinf((float)now * 0.0055f + (float)tube_idx * 1.9f) * 12.0f) + (int16_t)(hash & 15U));
  if (pulse < 0) pulse = 0;

  for (int16_t y = 0; y < NIXIE_H; y++) {
    const uint16_t *row = src + (y * NIXIE_W);
    for (int16_t x = 0; x < NIXIE_W; x++) {
      if ((y == 0 && (x < 4 || x >= NIXIE_W - 4)) ||
          (y == 1 && (x < 2 || x >= NIXIE_W - 2)) ||
          (y == 2 && (x < 1 || x >= NIXIE_W - 1)) ||
          (y == NIXIE_H - 1 && (x < 2 || x >= NIXIE_W - 2))) {
        continue;
      }

      uint16_t px = row[x];
      uint16_t raw = (uint16_t)((px >> 8) | (px << 8));
      int16_t r8 = (int16_t)(((raw >> 11) & 0x1F) << 3);
      int16_t g8 = (int16_t)(((raw >> 5)  & 0x3F) << 2);
      int16_t b8 = (int16_t)((raw & 0x1F) << 3);

      /* Keep matte-black posts & bottom walnut base untouched */
      uint8_t is_glass_zone = (x >= 2 && x < NIXIE_W - 2 && y >= 2 && y < NIXIE_H - 6);
      if (is_glass_zone) {
        /* Add organic incandescent rim flicker only on inner side walls & bottom LED shelf */
        uint8_t is_edge = (x == 2 || x == 3 || x == NIXIE_W - 3 || x == NIXIE_W - 4);
        uint8_t is_base = (y >= NIXIE_H - 12 && y <= NIXIE_H - 7);
        int16_t lum = r8;
        if (is_edge || is_base) lum += is_base ? (pulse * 2) : pulse;
        if (lum > 255) lum = 255;

        /* Blend glowing palette tint smoothly with hot white-core at peak brightness */
        float hot = (lum > 185) ? ((float)(lum - 185) / 70.0f) : 0.0f;
        int16_t nr = (int16_t)((float)lum * (tint.r + (1.0f - tint.r) * hot * 0.78f));
        int16_t ng = (int16_t)((float)lum * (tint.g + (1.0f - tint.g) * hot * 0.78f));
        int16_t nb = (int16_t)((float)lum * (tint.b + (1.0f - tint.b) * hot * 0.78f));
        if (nr > 255) nr = 255;
        if (ng > 255) ng = 255;
        if (nb > 255) nb = 255;
        px = ST7735_COLOR(nr, ng, nb);
      }
      st7735_set_pixel(x0 + x, y0 + y, px);
    }
  }
}

static void _draw_neon_bulb(int16_t cx, int16_t cy, uint8_t on, rgb_f_t tint) {
  if (on) {
    st7735_fill_round_rect(cx - 4, cy - 4, 9, 9, 4, ST7735_COLOR((int)(110 * tint.r), (int)(110 * tint.g), (int)(110 * tint.b)));
    st7735_fill_round_rect(cx - 2, cy - 2, 5, 5, 2, ST7735_COLOR((int)(255 * tint.r), (int)(255 * tint.g), (int)(255 * tint.b)));
    st7735_fill_rect(cx - 1, cy - 1, 3, 3, ST7735_COLOR(
        (int)(200 + 55 * tint.r), (int)(200 + 55 * tint.g), (int)(200 + 55 * tint.b)));
  } else {
    st7735_fill_round_rect(cx - 2, cy - 2, 5, 5, 2, ST7735_COLOR((int)(28 * tint.r), (int)(28 * tint.g), (int)(28 * tint.b)));
  }
}

static void _uart_log(const char *s) {
  HAL_UART_Transmit(&huart1, (const uint8_t *)s, (uint16_t)strlen(s), 100);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  st7735_init(&hspi1);
  _uart_log("[G474] ST7735S 160x80 IPS OK (SPI1 21.25MHz + DMA)\r\n");

  char logbuf[96];
  uint32_t fps_t0 = HAL_GetTick();
  uint32_t frames = 0;
  uint32_t led_t0 = fps_t0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();

    if ((now - led_t0) >= 500U) {
      led_t0 = now;
      HAL_GPIO_TogglePin(LED_AZUL_GPIO_Port, LED_AZUL_Pin);
    }

    if (!st7735_is_busy()) {
      st7735_clear(TFT_BLACK);

      uint32_t sec = now / 1000U;
      uint32_t cur_min = 30U + (sec % 30U);
      uint8_t h1 = 1, h0 = 5, m1 = (uint8_t)(cur_min / 10U), m0 = (uint8_t)(cur_min % 10U);

      /* Subtle walnut/dark chassis shelf bar along the very bottom */
      st7735_fill_rect(0, 74, 160, 6, ST7735_COLOR(32, 18, 10));
      st7735_draw_line(0, 74, 159, 74, ST7735_COLOR(88, 52, 26));

      /* Smooth unified color transition every 10s across all 4 tubes + bulbs */
      rgb_f_t tint = _current_nixie_tint(now);

      /* 4 glowing IN-18 glass Nixie tubes (30x68 each) with subtle incandescent rim flicker */
      _blit_nixie_tube(8,   6, h1, now, 0, tint);
      _blit_nixie_tube(41,  6, h0, now, 1, tint);
      _blit_nixie_tube(89,  6, m1, now, 2, tint);
      _blit_nixie_tube(122, 6, m0, now, 3, tint);

      /* Two glowing neon plasma colon bulbs */
      uint8_t blink = ((now / 500U) & 1U) == 0U;
      _draw_neon_bulb(80, 29, blink, tint);
      _draw_neon_bulb(80, 50, blink, tint);

      st7735_flush_dma();
      frames++;
    }

    if ((now - fps_t0) >= 2000U) {
      uint32_t dt = now - fps_t0;
      uint32_t fps_x10 = (frames * 10000U) / (dt ? dt : 1U);
      snprintf(logbuf, sizeof(logbuf), "[G474 @170MHz] ST7735S Nixie KVG: %lu.%lu FPS (%lu frames / %lums)\r\n",
               (unsigned long)(fps_x10 / 10U), (unsigned long)(fps_x10 % 10U),
               (unsigned long)frames, (unsigned long)dt);
      _uart_log(logbuf);
      fps_t0 = now;
      frames = 0;
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
