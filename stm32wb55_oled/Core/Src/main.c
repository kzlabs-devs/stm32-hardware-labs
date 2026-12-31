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
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ssd1306_dma.h"
#include "kvg.h"
#include "kvg_flip_digits.h"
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
void PeriphCommonClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
typedef struct {
  int16_t y_min;
  int16_t y_max;
} flip_clip_t;

static void _clipped_oled_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, void *ctx) {
  const flip_clip_t *c = (const flip_clip_t *)ctx;
  if (y0 < c->y_min || y0 > c->y_max) return;
  if (y1 < c->y_min || y1 > c->y_max) return;
  ssd1306_draw_line(x0, y0, x1, y1, 1);
}

static void _draw_card_frame(int16_t cx) {
  int16_t x0 = cx - 14, x1 = cx + 13;
  int16_t y0 = 3, y1 = 60;
  ssd1306_draw_line(x0 + 2, y0, x1 - 2, y0, 1);
  ssd1306_draw_line(x0 + 2, y1, x1 - 2, y1, 1);
  ssd1306_draw_line(x0, y0 + 2, x0, y1 - 2, 1);
  ssd1306_draw_line(x1, y0 + 2, x1, y1 - 2, 1);
  ssd1306_draw_line(x0, y0 + 2, x0 + 2, y0, 1);
  ssd1306_draw_line(x1 - 2, y0, x1, y0 + 2, 1);
  ssd1306_draw_line(x0, y1 - 2, x0 + 2, y1, 1);
  ssd1306_draw_line(x1 - 2, y1, x1, y1 - 2, 1);
}

static void _draw_flip_card(int16_t cx, uint8_t old_d, uint8_t new_d, float p) {
  const float cy = 32.0f;
  const float half_h = 25.0f;
  const flip_clip_t top_clip = { 5, 31 };
  const flip_clip_t bot_clip = { 33, 59 };
  _draw_card_frame(cx);

  if (old_d == new_d || p >= 1.0f) {
    kvg_draw_ex(kvg_flip_digits[new_d], kvg_flip_digit_lens[new_d], (float)cx, cy, 1.0f, 1.0f, 0.0f, 1.0f, _clipped_oled_line, (void *)&top_clip);
    kvg_draw_ex(kvg_flip_digits[new_d], kvg_flip_digit_lens[new_d], (float)cx, cy, 1.0f, 1.0f, 0.0f, 1.0f, _clipped_oled_line, (void *)&bot_clip);
  } else {
    float c = cosf(p * 3.14159265f);
    if (p < 0.5f) {
      float sy = c;
      int16_t flap_h = (int16_t)lroundf(sy * half_h);
      flip_clip_t new_top = { 5, (int16_t)(31 - flap_h) };
      flip_clip_t old_flap = { (int16_t)(32 - flap_h), 31 };
      kvg_draw_ex(kvg_flip_digits[old_d], kvg_flip_digit_lens[old_d], (float)cx, cy, 1.0f, 1.0f, 0.0f, 1.0f, _clipped_oled_line, (void *)&bot_clip);
      if (new_top.y_max >= new_top.y_min)
        kvg_draw_ex(kvg_flip_digits[new_d], kvg_flip_digit_lens[new_d], (float)cx, cy, 1.0f, 1.0f, 0.0f, 1.0f, _clipped_oled_line, (void *)&new_top);
      if (sy > 0.04f && old_flap.y_max >= old_flap.y_min)
        kvg_draw_ex(kvg_flip_digits[old_d], kvg_flip_digit_lens[old_d], (float)cx, cy, 1.0f, sy, 0.0f, 1.0f, _clipped_oled_line, (void *)&old_flap);
    } else {
      float sy = -c;
      int16_t flap_h = (int16_t)lroundf(sy * half_h);
      flip_clip_t old_bot = { (int16_t)(32 + flap_h), 59 };
      flip_clip_t new_flap = { 33, (int16_t)(32 + flap_h) };
      kvg_draw_ex(kvg_flip_digits[new_d], kvg_flip_digit_lens[new_d], (float)cx, cy, 1.0f, 1.0f, 0.0f, 1.0f, _clipped_oled_line, (void *)&top_clip);
      if (old_bot.y_max >= old_bot.y_min)
        kvg_draw_ex(kvg_flip_digits[old_d], kvg_flip_digit_lens[old_d], (float)cx, cy, 1.0f, 1.0f, 0.0f, 1.0f, _clipped_oled_line, (void *)&old_bot);
      if (sy > 0.04f && new_flap.y_max >= new_flap.y_min)
        kvg_draw_ex(kvg_flip_digits[new_d], kvg_flip_digit_lens[new_d], (float)cx, cy, 1.0f, sy, 0.0f, 1.0f, _clipped_oled_line, (void *)&new_flap);
    }
  }
  ssd1306_draw_line(cx - 13, 32, cx + 12, 32, 0);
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

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  uint8_t oled_ok = ssd1306_init(&hi2c1);
  char logbuf[96];
  if (oled_ok) {
    _uart_log("[WB55] SSD1306 OLED OK (I2C1 400kHz + DMA)\r\n");
  } else {
    _uart_log("[WB55] SSD1306 OLED NOT FOUND!\r\n");
  }

  uint32_t fps_t0 = HAL_GetTick();
  uint32_t frames = 0;
  uint32_t led_t0 = fps_t0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();

    /* Heartbeat LED (PE4) every 500 ms */
    if ((now - led_t0) >= 500U) {
      led_t0 = now;
      HAL_GPIO_TogglePin(GPIOE, GPIO_PIN_4);
    }

    if (oled_ok && !ssd1306_is_busy()) {
      ssd1306_clear();

      uint32_t tick = now / 2500U;
      uint32_t el   = now % 2500U;
      float p = (el < 550U) ? ((float)el / 550.0f) : 1.0f;

      uint32_t cur_min = 30U + (tick % 30U);
      uint32_t prv_min = (tick == 0U) ? cur_min : (30U + ((tick - 1U) % 30U));
      uint8_t nh1 = 1, nh0 = 5, nm1 = (uint8_t)(cur_min / 10U), nm0 = (uint8_t)(cur_min % 10U);
      uint8_t oh1 = 1, oh0 = 5, om1 = (uint8_t)(prv_min / 10U), om0 = (uint8_t)(prv_min % 10U);

      _draw_flip_card(15,  oh1, nh1, p);
      _draw_flip_card(45,  oh0, nh0, p);
      _draw_flip_card(83,  om1, nm1, p);
      _draw_flip_card(113, om0, nm0, p);

      if (((now / 500U) & 1U) == 0U) {
        for (int16_t dy = -2; dy <= 2; dy++) {
          ssd1306_draw_line(62, 22 + dy, 66, 22 + dy, 1);
          ssd1306_draw_line(62, 42 + dy, 66, 42 + dy, 1);
        }
      }

      ssd1306_flush_dma();
      frames++;
    }

    /* Report FPS over USART1 every 2000 ms */
    if ((now - fps_t0) >= 2000U) {
      uint32_t dt = now - fps_t0;
      uint32_t fps_x10 = (frames * 10000U) / (dt ? dt : 1U);
      snprintf(logbuf, sizeof(logbuf), "[WB55 @64MHz] KVG FlipClock: %lu.%lu FPS (%lu frames / %lums)\r\n",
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE
                              |RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 32;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK4|RCC_CLOCKTYPE_HCLK2
                              |RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK2Divider = RCC_SYSCLK_DIV2;
  RCC_ClkInitStruct.AHBCLK4Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SMPS;
  PeriphClkInitStruct.SmpsClockSelection = RCC_SMPSCLKSOURCE_HSI;
  PeriphClkInitStruct.SmpsDivSelection = RCC_SMPSCLKDIV_RANGE1;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN Smps */

  /* USER CODE END Smps */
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
