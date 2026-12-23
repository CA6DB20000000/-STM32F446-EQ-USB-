/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

#include "main.h"
#include "bsp_misc.h"
#include "eq.h"

void Error_Handler(void);

volatile uint32_t BtnPressed = 0;
volatile uint32_t BtnDoublePressed = 0;
/* PA0 press detection: falling edge stamps the tick, rising edge decides
 * whether the hold time qualifies as a short press. A completed short press
 * opens a resolution window: a second short press inside it is a double
 * click; otherwise the main loop resolves it as a single click on timeout.
 * Single-click is therefore delayed by PB_DOUBLE_GAP_MS -- unavoidable when
 * one physical button must distinguish single from double. */
static volatile uint32_t s_press_tick = 0U;
static volatile uint32_t s_last_edge_tick = 0U;
static volatile uint32_t s_click_tick = 0U;
static volatile uint8_t  s_click_pending = 0U;
#define PB_DEBOUNCE_MS   20U
#define PB_SHORT_MAX_MS  1000U
#define PB_DOUBLE_GAP_MS 320U

void bsp_init(void) {
	BSP_PB_Init();
	BSP_LED_Init();
	EQ_Init();
	}

void BSP_LED_Init(void) {
	GPIO_InitTypeDef  gpio_init_structure = {0};

	// 板载灯 PC13（低电平点亮）：缓冲欠载预警 / 启动错误指示
	gpio_init_structure.Pin   = ONBOARD_LED_PIN;
	gpio_init_structure.Mode  = GPIO_MODE_OUTPUT_PP;
	gpio_init_structure.Pull  = GPIO_NOPULL;
	gpio_init_structure.Speed = GPIO_SPEED_LOW;
	ONBOARD_LED_GPIO_CLK_ENABLE();
	HAL_GPIO_Init(ONBOARD_LED_PORT, &gpio_init_structure);
	HAL_GPIO_WritePin(ONBOARD_LED_PORT, ONBOARD_LED_PIN, GPIO_PIN_SET);
}


void BSP_OnboardLED_On(void) {
    HAL_GPIO_WritePin(ONBOARD_LED_PORT, ONBOARD_LED_PIN, GPIO_PIN_RESET);
	}

void BSP_OnboardLED_Off(void) {
    HAL_GPIO_WritePin(ONBOARD_LED_PORT, ONBOARD_LED_PIN, GPIO_PIN_SET);
	}

void BSP_OnboardLED_Toggle(void) {
    HAL_GPIO_TogglePin(ONBOARD_LED_PORT, ONBOARD_LED_PIN);
	}

void BSP_PB_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* PA0 = on-board KEY. Both edges sampled to measure press duration. */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI0 must not preempt USB (5,0) or I2S DMA (5,0) audio paths. */
  HAL_NVIC_SetPriority(EXTI0_IRQn, 6, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}



uint32_t BSP_PB_GetState(void) {
  return HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
}


void HAL_GPIO_EXTI_Callback(uint16_t gpioPin) {
  if (gpioPin != GPIO_PIN_0) return;

  uint32_t now = HAL_GetTick();

  if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) {
    /* falling edge: key down. Debounce only here; a rejected bounce must
     * not leave s_press_tick stale for the next press. */
    if ((now - s_last_edge_tick) < PB_DEBOUNCE_MS) return;
    s_last_edge_tick = now;
    s_press_tick = now;
  } else {
    /* rising edge: always close the pending press, even if very short. */
    if (s_press_tick != 0U) {
      uint32_t held = now - s_press_tick;
      s_press_tick = 0U;
      if (held <= PB_SHORT_MAX_MS) {
        /* Completed short press. If one is already pending and we are
         * inside the double-click window, it's a double -> emit double and
         * cancel the pending single. Otherwise start/restart the window. */
        if (s_click_pending && ((now - s_click_tick) <= PB_DOUBLE_GAP_MS)) {
          s_click_pending = 0U;
          BtnDoublePressed = 1U;
        } else {
          s_click_tick = now;
          s_click_pending = 1U;
        }
      }
    }
    s_last_edge_tick = now;
  }
}

void BSP_PB_Process(void) {
  /* Resolve a lone short press into a single click once the double-click
   * window has elapsed without a second press. Called from the main loop. */
  if (s_click_pending && ((HAL_GetTick() - s_click_tick) > PB_DOUBLE_GAP_MS)) {
    __disable_irq();
    if (s_click_pending) {
      s_click_pending = 0U;
      BtnPressed = 1U;
    }
    __enable_irq();
  }
}

