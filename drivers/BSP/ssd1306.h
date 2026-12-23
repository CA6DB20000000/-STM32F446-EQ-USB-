/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

#ifndef __SSD1306_H
#define __SSD1306_H

#include "stm32f4xx_hal.h"

/* SSD1306 128x64 I2C OLED display driver (software I2C: PB6=SCL, PB7=SDA) */

void MX_I2C1_Init(void);
uint8_t SSD1306_Init(void);
void SSD1306_Clear(void);
void SSD1306_Print(uint8_t page, uint8_t col, const char *str);
void SSD1306_ShowSampleRate(uint32_t freq);
/* Waveform display: full-width oscilloscope of current playback.
 * Top row shows freq in Hz (0 => "No Stream"). Call every ~25ms from main loop.
 * When no audio is playing, draws a flat line. */
void SSD1306_ShowWaveform(uint32_t freq);
/* Dual-channel LED level meter (dB scale -60..0).
 * Shares the top header with the waveform view. */
void SSD1306_ShowMeter(uint32_t freq);
/* 10-band spectrum analyzer (30Hz..15kHz log-spaced), shares the top header. */
void SSD1306_ShowSpectrum(uint32_t freq);
/* XY vectorscope: left channel on X axis, right channel on Y axis. */
void SSD1306_ShowXY(uint32_t freq);

#endif /* __SSD1306_H */
