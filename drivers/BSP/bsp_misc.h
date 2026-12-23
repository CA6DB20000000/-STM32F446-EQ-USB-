/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

#ifndef __BSP_MISC_H
#define __BSP_MISC_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "stm32f4xx_hal.h"

extern volatile uint32_t BtnPressed;        // PA0 single short-press -> cycle gain
extern volatile uint32_t BtnDoublePressed;  // PA0 double-press -> toggle display view

#define ONBOARD_LED_PORT				GPIOC
#define ONBOARD_LED_PIN					GPIO_PIN_13
#define ONBOARD_LED_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOC_CLK_ENABLE()


void bsp_init(void);

void BSP_LED_Init(void);
void BSP_PB_Init(void);
void BSP_OnboardLED_On(void);
void BSP_OnboardLED_Off(void);
void BSP_OnboardLED_Toggle(void);
uint32_t BSP_PB_GetState(void);
void BSP_PB_Process(void);   // resolve pending single/double click, call from main loop

#ifdef __cplusplus
}
#endif

#endif 


