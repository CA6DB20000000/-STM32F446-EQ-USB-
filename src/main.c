/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

#include "main.h"
#include "usbd_audio.h"
#include "ssd1306.h"
#include "bsp_misc.h"
#include "eq.h"

USBD_HandleTypeDef USBD_Device;
AUDIO_STATUS_TypeDef audio_status;
/* PA0 display view (cycled by double-press, persisted across power cycles).
 * Initialized from the Flash-restored value in EQ_Init(). */
static uint8_t s_display_mode = EQ_DISPLAY_WAVEFORM;


void SystemClock_Config(void);

int main(void) {
  HAL_Init();
  SystemClock_Config();
  CPULOAD_Init();   /* enable DWT cycle counter for audio ISR load display */

  bsp_init();

  /* Restore the last display view saved in Flash (EQ_Init already loaded it). */
  s_display_mode = eq_display_mode;

  uint8_t oled_ok = 0U;
  if (SSD1306_Init() != 0U) {
    oled_ok = 0U;
  } else {
    oled_ok = 1U;
    switch (s_display_mode) {
      case 1U: SSD1306_ShowMeter(audio_status.frequency);    break;
      case 2U: SSD1306_ShowSpectrum(audio_status.frequency); break;
      case 3U: SSD1306_ShowXY(audio_status.frequency);       break;
      default: SSD1306_ShowWaveform(audio_status.frequency); break;
    }
  }

  USBD_Init(&USBD_Device, &AUDIO_Desc, 0);
  USBD_RegisterClass(&USBD_Device, USBD_AUDIO_CLASS);
  USBD_AUDIO_RegisterInterface(&USBD_Device, &USBD_AUDIO_fops);
  USBD_Start(&USBD_Device);
  
  while (1) {
    CPULOAD_Update();   /* 1s window: audio ISR load -> g_cpuload_pct */
    EQ_SavePending();
    BSP_PB_Process();   /* resolve lone short press -> single click */
    /* PA0: single short press cycles gain (0/-3/+3 dB);
     * double press cycles waveform -> level meter -> spectrum -> XY -> waveform.
     * Read-and-clear with IRQs masked so a press arriving in between is
     * never lost; all actions run outside the ISR. */
    __disable_irq();
    uint32_t key_evt = BtnPressed;
    uint32_t dbl_evt = BtnDoublePressed;
    BtnPressed = 0U;
    BtnDoublePressed = 0U;
    __enable_irq();
    if (key_evt) EQ_CycleGain();
    if (dbl_evt) {
      s_display_mode = (uint8_t)((s_display_mode + 1U) % 4U);
      EQ_SetDisplayMode(s_display_mode);   /* persist for next power-up */
    }
    if (oled_ok) {
      switch (s_display_mode) {
        case 1U: SSD1306_ShowMeter(audio_status.frequency);    break;
        case 2U: SSD1306_ShowSpectrum(audio_status.frequency); break;
        case 3U: SSD1306_ShowXY(audio_status.frequency);       break;
        default: SSD1306_ShowWaveform(audio_status.frequency); break;
      }
    }
    HAL_Delay(25);
  }
}


/* Legacy board clock configs (F411 / F407); active target is F446. */

#ifdef STM32F411xE

// 96MHz system clock (max 100MHz)
/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 384;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 8;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_I2S;
  PeriphClkInitStruct.PLLI2S.PLLI2SN = 271;
  PeriphClkInitStruct.PLLI2S.PLLI2SM = 25;
  PeriphClkInitStruct.PLLI2S.PLLI2SR = 6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}
#endif

#ifdef STM32F401xC
// 84MHz system clock (max = 84MHz)
/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_I2S;
  PeriphClkInitStruct.PLLI2S.PLLI2SN = 271;
  PeriphClkInitStruct.PLLI2S.PLLI2SR = 6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}
#endif



#ifdef STM32F407xG
// 立创天空星 STM32F407VGT6: HSE=8MHz -> SYSCLK=168MHz, USB=48MHz, I2S PLL 输入=1MHz
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;          // 8MHz / 8 = 1MHz
  RCC_OscInitStruct.PLL.PLLN = 336;        // 1MHz * 336 = 336MHz VCO
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2; // 336 / 2 = 168MHz SYSCLK
  RCC_OscInitStruct.PLL.PLLQ = 7;          // 336 / 7 = 48MHz USB
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;      // HCLK 168MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;       // PCLK1 42MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;       // PCLK2 84MHz
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }

  // PLLI2S: 8MHz/8 = 1MHz 输入, 与 F411(25/25=1MHz)一致, I2S 分频表可直接复用
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_I2S;
  PeriphClkInitStruct.PLLI2S.PLLI2SN = 271;
  PeriphClkInitStruct.PLLI2S.PLLI2SR = 6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}
#endif

#ifdef STM32F446xE
// STM32F446RET6: HSE=8MHz active oscillator (BYPASS) -> SYSCLK=168MHz, USB=48MHz
// I2S2 (APB1) clock from PLLI2S: 8MHz/8=1MHz -> x271=271MHz VCO -> /6=45.167MHz
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;   // active 3.3V oscillator into PH0
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;                // 8MHz / 8 = 1MHz
  RCC_OscInitStruct.PLL.PLLN = 336;              // 1MHz * 336 = 336MHz VCO
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;    // /2 = 168MHz SYSCLK
  RCC_OscInitStruct.PLL.PLLQ = 7;                // /7 = 48MHz USB
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;   // HCLK 168MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;    // PCLK1 42MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;    // PCLK2 84MHz
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }

  // F446: PLLI2S has its own M divider (unlike F407). Set I2S2 source explicitly.
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_I2S_APB1;
  PeriphClkInitStruct.PLLI2S.PLLI2SM = 8;     // 8MHz / 8 = 1MHz
  PeriphClkInitStruct.PLLI2S.PLLI2SN = 271;   // 1MHz * 271 = 271MHz VCO
  PeriphClkInitStruct.PLLI2S.PLLI2SR = 6;     // /6 = 45.167MHz I2S clock
  PeriphClkInitStruct.I2sApb1ClockSelection = RCC_I2SAPB1CLKSOURCE_PLLI2S;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}
#endif

void Error_Handler(void){
	uint32_t counter;
	while(1){
		BSP_OnboardLED_Toggle();
		counter = 0xFFFF;
		while (counter--) ;
	}

}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif /* USE_FULL_ASSERT */

