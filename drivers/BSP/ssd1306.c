/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

/* SSD1306 128x64 I2C OLED driver for STM32F446RET6.
 * PB6 = SCL, PB7 = SDA (software bit-bang I2C, ~1MHz).
 * The STM32F4 hardware I2C peripheral wedges when a high-priority USB
 * interrupt preempts a polling transfer; a software bit-bang avoids this
 * entirely, so the display never freezes after downloading EQ over HID.
 * I2C address: 0x3C (7-bit) -> 0x78 (8-bit write)
 *
 * Display layout (128x64, 6x8 font, 8 pages):
 *   pages 0-1: shared header (sample rate, volume dB, CPU load, L/H, EQ)
 *   pages 2-7: one of 4 views (waveform / level meter / spectrum / XY)
 */
#include "ssd1306.h"
#include "main.h"
#include "eq.h"           /* eq_enabled / eq_state_version: "EQ" indicator */
#include "usbd_audio.h"
#include <math.h>        /* log10f for dB conversion in meter/spectrum */   /* audio_wave_buf / audio_wave_wr / audio_wave_active */

#define SSD1306_I2C_ADDR       0x78   /* 0x3C << 1 */
#define SSD1306_WIDTH         128
#define SSD1306_PAGES         8

/* ---- Software I2C bit-bang on PB6(SCL)/PB7(SDA) ----
 * Direct BSRR register writes instead of HAL_GPIO_WritePin(): the HAL helper
 * does a port/pin lookup on every single call and was the main reason a full
 * frame refresh cost ~20ms. A BSRR store is a single instruction (~6ns@168MHz).
 * SCL/SDA are open-drain, so BSRR lower half = set (release), upper = reset. */
#define SW_I2C_SCL_PORT   GPIOB
#define SW_I2C_SCL_PIN    GPIO_PIN_6
#define SW_I2C_SDA_PORT   GPIOB
#define SW_I2C_SDA_PIN    GPIO_PIN_7
#define SW_I2C_SCL_H()    do { SW_I2C_SCL_PORT->BSRR =  SW_I2C_SCL_PIN; } while (0)
#define SW_I2C_SCL_L()    do { SW_I2C_SCL_PORT->BSRR = (uint32_t)SW_I2C_SCL_PIN << 16U; } while (0)
#define SW_I2C_SDA_H()    do { SW_I2C_SDA_PORT->BSRR =  SW_I2C_SDA_PIN; } while (0)
#define SW_I2C_SDA_L()    do { SW_I2C_SDA_PORT->BSRR = (uint32_t)SW_I2C_SDA_PIN << 16U; } while (0)
#define SW_I2C_SDA_READ() ((SW_I2C_SDA_PORT->IDR & SW_I2C_SDA_PIN) != 0U)

/* ~0.2us per half-clock @168MHz (30 NOPs) -> ~1MHz I2C, well within what
 * SSD1306 modules tolerate. Together with BSRR this cuts a full-frame
 * transfer from ~20ms to ~2-3ms. */
static void SW_I2C_Delay(void) { volatile uint8_t d = 30U; while (d--) { __NOP(); } }

static void SW_I2C_Start(void) {
  SW_I2C_SDA_H(); SW_I2C_SCL_H(); SW_I2C_Delay();
  SW_I2C_SDA_L(); SW_I2C_Delay();
  SW_I2C_SCL_L();
}
static void SW_I2C_Stop(void) {
  SW_I2C_SCL_L(); SW_I2C_SDA_L(); SW_I2C_Delay();
  SW_I2C_SCL_H(); SW_I2C_Delay();
  SW_I2C_SDA_H();
}
/* Write 8 bits MSB-first, return ACK (0) / NACK (1) from slave */
static uint8_t SW_I2C_WriteByte(uint8_t b) {
  uint8_t i, ack;
  for (i = 0; i < 8U; i++) {
    if (b & 0x80U) SW_I2C_SDA_H(); else SW_I2C_SDA_L();
    SW_I2C_Delay();
    SW_I2C_SCL_H(); SW_I2C_Delay();
    SW_I2C_SCL_L();
    b <<= 1;
  }
  /* 9th clock: release SDA, sample ACK */
  SW_I2C_SDA_H(); SW_I2C_Delay();
  SW_I2C_SCL_H(); SW_I2C_Delay();
  ack = SW_I2C_SDA_READ();
  SW_I2C_SCL_L();
  return ack;
}
/* Recover an I2C bus whose SDA is stuck low because the SSD1306 was left
 * mid-byte (e.g. a long USB/HID interrupt stretched a bit past its state
 * machine). 9 SCL pulses clock out the pending byte so the slave releases
 * SDA, then a STOP resets its interface. Cheap: a single IDR read in the
 * normal case. This is what keeps the display alive after an EQ download. */
static void SW_I2C_Recover(void) {
  uint8_t i;
  SW_I2C_SCL_H(); SW_I2C_Delay();
  if (!SW_I2C_SDA_READ()) {
    for (i = 0; i < 9U; i++) {
      SW_I2C_SCL_L(); SW_I2C_Delay();
      SW_I2C_SCL_H(); SW_I2C_Delay();
    }
    SW_I2C_Stop();
  }
}

/* Write a buffer: bus recovery, START, device address (write), data, STOP */
static void SW_I2C_Write(const uint8_t *buf, uint32_t len) {
  uint32_t i;
  SW_I2C_Recover();
  SW_I2C_Start();
  SW_I2C_WriteByte(SSD1306_I2C_ADDR);
  for (i = 0; i < len; i++) SW_I2C_WriteByte(buf[i]);
  SW_I2C_Stop();
}

/* 6x8 ASCII font, indices 0x20..0x7B (space through 'z'), 92 chars */
static const uint8_t Font6x8[][6] = {
  {0x00,0x00,0x00,0x00,0x00,0x00}, /* space */
  {0x00,0x00,0x00,0x2f,0x00,0x00}, /* ! */
  {0x00,0x00,0x07,0x00,0x07,0x00}, /* " */
  {0x00,0x14,0x7f,0x14,0x7f,0x14}, /* # */
  {0x00,0x24,0x2a,0x7f,0x2a,0x12}, /* $ */
  {0x00,0x62,0x64,0x08,0x13,0x23}, /* % */
  {0x00,0x36,0x49,0x55,0x22,0x50}, /* & */
  {0x00,0x00,0x05,0x03,0x00,0x00}, /* ' */
  {0x00,0x00,0x1c,0x22,0x41,0x00}, /* ( */
  {0x00,0x00,0x41,0x22,0x1c,0x00}, /* ) */
  {0x00,0x14,0x08,0x3E,0x08,0x14}, /* * */
  {0x00,0x08,0x08,0x3E,0x08,0x08}, /* + */
  {0x00,0x00,0x00,0xA0,0x60,0x00}, /* , */
  {0x00,0x08,0x08,0x08,0x08,0x08}, /* - */
  {0x00,0x00,0x60,0x60,0x00,0x00}, /* . */
  {0x00,0x20,0x10,0x08,0x04,0x02}, /* / */
  {0x00,0x3E,0x51,0x49,0x45,0x3E}, /* 0 */
  {0x00,0x00,0x42,0x7F,0x40,0x00}, /* 1 */
  {0x00,0x42,0x61,0x51,0x49,0x46}, /* 2 */
  {0x00,0x21,0x41,0x45,0x4B,0x31}, /* 3 */
  {0x00,0x18,0x14,0x12,0x7F,0x10}, /* 4 */
  {0x00,0x27,0x45,0x45,0x45,0x39}, /* 5 */
  {0x00,0x3C,0x4A,0x49,0x49,0x30}, /* 6 */
  {0x00,0x01,0x71,0x09,0x05,0x03}, /* 7 */
  {0x00,0x36,0x49,0x49,0x49,0x36}, /* 8 */
  {0x00,0x06,0x49,0x49,0x29,0x1E}, /* 9 */
  {0x00,0x00,0x36,0x36,0x00,0x00}, /* : */
  {0x00,0x00,0x56,0x36,0x00,0x00}, /* ; */
  {0x00,0x08,0x14,0x22,0x41,0x00}, /* < */
  {0x00,0x14,0x14,0x14,0x14,0x14}, /* = */
  {0x00,0x00,0x41,0x22,0x14,0x08}, /* > */
  {0x00,0x02,0x01,0x51,0x09,0x06}, /* ? */
  {0x00,0x32,0x49,0x59,0x51,0x3E}, /* @ */
  {0x00,0x7C,0x12,0x11,0x12,0x7C}, /* A */
  {0x00,0x7F,0x49,0x49,0x49,0x36}, /* B */
  {0x00,0x3E,0x41,0x41,0x41,0x22}, /* C */
  {0x00,0x7F,0x41,0x41,0x22,0x1C}, /* D */
  {0x00,0x7F,0x49,0x49,0x49,0x41}, /* E */
  {0x00,0x7F,0x09,0x09,0x09,0x01}, /* F */
  {0x00,0x3E,0x41,0x49,0x49,0x7A}, /* G */
  {0x00,0x7F,0x08,0x08,0x08,0x7F}, /* H */
  {0x00,0x00,0x41,0x7F,0x41,0x00}, /* I */
  {0x00,0x20,0x40,0x41,0x3F,0x01}, /* J */
  {0x00,0x7F,0x08,0x14,0x22,0x41}, /* K */
  {0x00,0x7F,0x40,0x40,0x40,0x40}, /* L */
  {0x00,0x7F,0x02,0x0C,0x02,0x7F}, /* M */
  {0x00,0x7F,0x04,0x08,0x10,0x7F}, /* N */
  {0x00,0x3E,0x41,0x41,0x41,0x3E}, /* O */
  {0x00,0x7F,0x09,0x09,0x09,0x06}, /* P */
  {0x00,0x3E,0x41,0x51,0x21,0x5E}, /* Q */
  {0x00,0x7F,0x09,0x19,0x29,0x46}, /* R */
  {0x00,0x46,0x49,0x49,0x49,0x31}, /* S */
  {0x00,0x01,0x01,0x7F,0x01,0x01}, /* T */
  {0x00,0x3F,0x40,0x40,0x40,0x3F}, /* U */
  {0x00,0x1F,0x20,0x40,0x20,0x1F}, /* V */
  {0x00,0x3F,0x40,0x38,0x40,0x3F}, /* W */
  {0x00,0x63,0x14,0x08,0x14,0x63}, /* X */
  {0x00,0x07,0x08,0x70,0x08,0x07}, /* Y */
  {0x00,0x61,0x51,0x49,0x45,0x43}, /* Z */
  {0x00,0x00,0x7F,0x41,0x41,0x00}, /* [ */
  {0x00,0x55,0x2A,0x55,0x2A,0x55}, /* \ */
  {0x00,0x00,0x41,0x41,0x7F,0x00}, /* ] */
  {0x00,0x04,0x02,0x01,0x02,0x04}, /* ^ */
  {0x00,0x40,0x40,0x40,0x40,0x40}, /* _ */
  {0x00,0x00,0x01,0x02,0x04,0x00}, /* ` */
  {0x00,0x20,0x54,0x54,0x54,0x78}, /* a */
  {0x00,0x7F,0x48,0x44,0x44,0x38}, /* b */
  {0x00,0x38,0x44,0x44,0x44,0x20}, /* c */
  {0x00,0x38,0x44,0x44,0x48,0x7F}, /* d */
  {0x00,0x38,0x54,0x54,0x54,0x18}, /* e */
  {0x00,0x08,0x7E,0x09,0x01,0x02}, /* f */
  {0x00,0x18,0xA4,0xA4,0xA4,0x7C}, /* g */
  {0x00,0x7F,0x08,0x04,0x04,0x78}, /* h */
  {0x00,0x00,0x44,0x7D,0x40,0x00}, /* i */
  {0x00,0x40,0x80,0x84,0x7D,0x00}, /* j */
  {0x00,0x7F,0x10,0x28,0x44,0x00}, /* k */
  {0x00,0x00,0x41,0x7F,0x40,0x00}, /* l */
  {0x00,0x7C,0x04,0x18,0x04,0x78}, /* m */
  {0x00,0x7C,0x08,0x04,0x04,0x78}, /* n */
  {0x00,0x38,0x44,0x44,0x44,0x38}, /* o */
  {0x00,0xFC,0x24,0x24,0x24,0x18}, /* p */
  {0x00,0x18,0x24,0x24,0x18,0xFC}, /* q */
  {0x00,0x7C,0x08,0x04,0x04,0x08}, /* r */
  {0x00,0x48,0x54,0x54,0x54,0x20}, /* s */
  {0x00,0x04,0x3F,0x44,0x40,0x20}, /* t */
  {0x00,0x3C,0x40,0x40,0x20,0x7C}, /* u */
  {0x00,0x1C,0x20,0x40,0x20,0x1C}, /* v */
  {0x00,0x3C,0x40,0x30,0x40,0x3C}, /* w */
  {0x00,0x44,0x28,0x10,0x28,0x44}, /* x */
  {0x00,0x1C,0xA0,0xA0,0xA0,0x7C}, /* y */
  {0x00,0x44,0x64,0x54,0x4C,0x44}, /* z */
};

/* Software I2C init: PB6=SCL, PB7=SDA as open-drain GPIO */
void MX_I2C1_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();

  GPIO_InitStruct.Pin   = GPIO_PIN_6 | GPIO_PIN_7;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  SW_I2C_SCL_H();
  SW_I2C_SDA_H();
}

/* Write a single command byte (control 0x00) */
static void SSD1306_WriteCmd(uint8_t cmd) {
  uint8_t buf[2] = {0x00, cmd};
  SW_I2C_Write(buf, 2);
}

/* Write a data byte (control 0x40) */
static void SSD1306_WriteData(uint8_t data) {
  uint8_t buf[2] = {0x40, data};
  SW_I2C_Write(buf, 2);
}

uint8_t SSD1306_Init(void) {
  MX_I2C1_Init();
  HAL_Delay(100);  /* wait for SSD1306 power-up */

  /* SSD1306 128x64 initialization sequence (software I2C, no ACK probe) */
  SSD1306_WriteCmd(0xAE); /* display off */
  SSD1306_WriteCmd(0xD5); SSD1306_WriteCmd(0x80); /* clock divide 0, 8-bit */
  SSD1306_WriteCmd(0xA8); SSD1306_WriteCmd(0x3F); /* multiplex 1/64 */
  SSD1306_WriteCmd(0xD3); SSD1306_WriteCmd(0x00); /* no offset */
  SSD1306_WriteCmd(0x40); /* start line 0 */
  SSD1306_WriteCmd(0x8D); SSD1306_WriteCmd(0x14); /* charge pump on */
  SSD1306_WriteCmd(0x20); SSD1306_WriteCmd(0x02); /* page addressing mode */
  SSD1306_WriteCmd(0xA1); /* segment remap 127->0 */
  SSD1306_WriteCmd(0xC8); /* COM scan direction remapped */
  SSD1306_WriteCmd(0xDA); SSD1306_WriteCmd(0x12); /* COM pins alt config */
  SSD1306_WriteCmd(0x81); SSD1306_WriteCmd(0xCF); /* contrast */
  SSD1306_WriteCmd(0xD9); SSD1306_WriteCmd(0xF1); /* precharge */
  SSD1306_WriteCmd(0xDB); SSD1306_WriteCmd(0x40); /* VCOMH */
  SSD1306_WriteCmd(0xA4); /* output follows RAM */
  SSD1306_WriteCmd(0xA6); /* normal display */
  SSD1306_Clear();
  SSD1306_WriteCmd(0xAF); /* display on */
  return 0;
}

void SSD1306_Clear(void) {
  uint8_t page, col;
  for (page = 0; page < SSD1306_PAGES; page++) {
    SSD1306_WriteCmd(0xB0 | page);
    SSD1306_WriteCmd(0x00); /* lower column = 0 */
    SSD1306_WriteCmd(0x10); /* higher column = 0 */
    for (col = 0; col < SSD1306_WIDTH; col++) {
      SSD1306_WriteData(0x00);
    }
  }
}

/* Print a string at a given page (0..7) and column (0..127) using 6x8 font */
void SSD1306_Print(uint8_t page, uint8_t col, const char *str) {
  const char *p = str;

  if (page >= SSD1306_PAGES) return;
  SSD1306_WriteCmd(0xB0 | page);
  SSD1306_WriteCmd(0x00 | (col & 0x0F));
  SSD1306_WriteCmd(0x10 | ((col >> 4) & 0x0F));

  while (*p) {
    uint8_t c = (uint8_t)*p++;
    uint8_t idx;
    if (c < 0x20 || c > 0x7A) c = ' ';
    idx = c - 0x20;

    /* Write one character: 6 columns. Each column writes one byte (8 rows) */
    SSD1306_WriteData(Font6x8[idx][0]);
    SSD1306_WriteData(Font6x8[idx][1]);
    SSD1306_WriteData(Font6x8[idx][2]);
    SSD1306_WriteData(Font6x8[idx][3]);
    SSD1306_WriteData(Font6x8[idx][4]);
    SSD1306_WriteData(Font6x8[idx][5]);
  }
}

/* 128x8 frame buffer for graphics: frame[page] holds 128 columns of 8 rows */
static uint8_t g_frame[SSD1306_PAGES][SSD1306_WIDTH];

static void Frame_ClearPages(uint8_t p0, uint8_t p1) {
  uint8_t p, x;
  for (p = p0; p <= p1; p++)
    for (x = 0; x < SSD1306_WIDTH; x++)
      g_frame[p][x] = 0x00;
}
static void Frame_Clear(void) { Frame_ClearPages(0, SSD1306_PAGES - 1U); }

/* Draw a text row into the frame buffer using the 6x8 font */
static void Frame_Print(uint8_t page, uint8_t col, const char *str) {
  const char *p = str;
  uint8_t x = col;
  while (*p && x <= SSD1306_WIDTH - 6U) {
    uint8_t c = (uint8_t)*p++;
    if (c < 0x20 || c > 0x7A) c = ' ';
    uint8_t idx = c - 0x20;
    uint8_t i;
    for (i = 0; i < 6 && x < SSD1306_WIDTH; i++, x++)
      g_frame[page][x] = Font6x8[idx][i];
  }
}

/* Set a single pixel (x: 0..127, y: 0..63) in the frame buffer */
static void Frame_Pixel(uint8_t x, uint8_t y) {
  if (x >= SSD1306_WIDTH || y >= 64) return;
  g_frame[y >> 3][x] |= (uint8_t)(1U << (y & 7));
}

/* Draw a vertical line segment between two rows at column x */
static void Frame_VLine(uint8_t x, uint8_t y0, uint8_t y1) {
  if (y0 > y1) { uint8_t t = y0; y0 = y1; y1 = t; }
  while (y0 <= y1) {
    Frame_Pixel(x, y0++);
  }
}

/* Push pages [p0..p1] to SSD1306 using page addressing.
 * Waveform-only refresh passes p0=2,p1=7 -> 6 transfers instead of 8.
 * buf[0]=0x40 is the "data stream" control byte; the following 128 bytes
 * are written in one START..STOP burst (no per-byte START/STOP overhead). */
static void Frame_FlushPages(uint8_t p0, uint8_t p1) {
  uint8_t page;
  uint8_t buf[SSD1306_WIDTH + 1];
  buf[0] = 0x40;
  for (page = p0; page <= p1; page++) {
    SSD1306_WriteCmd(0xB0 | page);
    SSD1306_WriteCmd(0x00);
    SSD1306_WriteCmd(0x10);
    uint8_t x;
    for (x = 0; x < SSD1306_WIDTH; x++) buf[x + 1] = g_frame[page][x];
    SW_I2C_Write(buf, SSD1306_WIDTH + 1);
  }
}
static void Frame_Flush(void) { Frame_FlushPages(0, SSD1306_PAGES - 1U); }

/* Show sampling rate on the OLED (kept for compatibility; not used by main loop). */
void SSD1306_ShowSampleRate(uint32_t freq) {
  char buf[24];
  Frame_Clear();
  Frame_Print(2, 18, "USB Sound Card");
  if (freq == 0) {
    Frame_Print(4, 32, "No Stream");
  } else {
    uint8_t n = 0;
    uint32_t f = freq;
    uint8_t tmp[8];
    if (f == 0) tmp[n++] = '0';
    while (f && n < 7) { tmp[n++] = (uint8_t)('0' + f % 10); f /= 10; }
    uint8_t i;
    for (i = 0; i < n; i++) buf[i] = (char)tmp[n - 1 - i];
    buf[n++] = ' '; buf[n++] = 'H'; buf[n++] = 'z'; buf[n] = '\0';
    Frame_Print(4, 48, buf);
  }
  Frame_Flush();
}

/* Waveform display uses a linear auto-range against a tracked peak so zero
 * crossings stay continuous at any level; fast attack / slow release avoids
 * the "breathing" of a naive AGC, and a floor stops near-silence from being
 * amplified into full-screen noise. Capture side boxcar-averages 8 samples
 * (anti-alias). */

/* Shared header (pages 0-1): sample rate, volume dB, gain/EQ indicators.
 * Redraws only when rate, volume, or EQ/gain state changes.
 * Returns 1 if the header frame buffer was modified (caller must flush). */
static uint8_t DrawHeader(uint32_t freq) {
  static uint32_t s_last_freq = 0xFFFFFFFFU;
  static uint8_t  s_last_state = 0xFFU;
  static int16_t  s_last_vol = 0x7FFF;
  static uint8_t  s_last_cpu = 0xFFU;
  char buf[24];
  uint8_t rate_chars = 9U;   /* "No Stream" default; updated for numeric rates */

  uint8_t header_dirty = (freq != s_last_freq) ||
                         (audio_volume_db != s_last_vol) ||
                         (eq_state_version != s_last_state) ||
                         (g_cpuload_pct != s_last_cpu);

  if (header_dirty) {
    Frame_ClearPages(0, 1);

    /* Top-left: sample rate in kHz (e.g. 48KHz / 44.1KHz / 96KHz) */
    if (freq == 0) {
      Frame_Print(0, 0, "No Stream");
    } else {
      uint8_t n = 0, i;
      uint32_t khz = freq / 1000U;
      uint32_t frac = (freq % 1000U) / 100U;   /* tenths of kHz */
      uint8_t tmp[8];
      if (khz == 0U) tmp[n++] = '0';
      while (khz && n < 7U) { tmp[n++] = (uint8_t)('0' + khz % 10U); khz /= 10U; }
      for (i = 0; i < n; i++) buf[i] = (char)tmp[n - 1U - i];
      if (frac) {
        buf[n++] = '.';
        buf[n++] = (char)('0' + frac);
      }
      buf[n++] = 'K'; buf[n++] = 'H'; buf[n++] = 'z'; buf[n] = '\0';
      Frame_Print(0, 0, buf);
      rate_chars = n;
    }

    /* Signed dB value, e.g. "-12dB"/"0dB", placed two characters after the
     * sample-rate text (col = rate width + 12px). Clamped to col 46 so the
     * longest "44.1KHz" rate cannot push the value past col 75. Hidden when
     * no stream (the wide "No Stream" text would otherwise collide). */
    if (freq != 0U) {
      uint8_t col = (uint8_t)(rate_chars * 6U + 12U);
      if (col > 46U) col = 46U;
      int16_t v = audio_volume_db;
      char vbuf[12];
      uint8_t p = 0;
      if (v > 0) v = 0;
      if (v < -99) v = -99;
      if (v < 0) { vbuf[p++] = '-'; v = (int16_t)-v; }
      if (v >= 10) { vbuf[p++] = (char)('0' + v / 10); }
      vbuf[p++] = (char)('0' + v % 10);
      vbuf[p++] = 'd'; vbuf[p++] = 'B'; vbuf[p] = '\0';
      Frame_Print(0, col, vbuf);
    }

    /* Top-right: signal gain L/H one blank char left of "EQ".
     * EQ text starts at col 116 (width-12); L/H sits at col 104 (EQ-12),
     * leaving col 110..115 blank = one 6px character gap. */
    if (eq_gain_mode == EQ_GAIN_LOW) {
      Frame_Print(0, SSD1306_WIDTH - 24U, "L");
    } else if (eq_gain_mode == EQ_GAIN_HIGH) {
      Frame_Print(0, SSD1306_WIDTH - 24U, "H");
    }
    /* "EQ" text only when EQ is active. No EQ curve is drawn. */
    if (eq_enabled) {
      Frame_Print(0, SSD1306_WIDTH - 12U, "EQ");
    }

    /* Audio ISR CPU load: bare number only (no "C" / "%"), at fixed col 84.
     * Two chars occupy col 84..95, clear of the dB value (<=col 75) and L/H (104). */
    {
      char cbuf[4];
      uint8_t p = 0;
      uint8_t v = g_cpuload_pct;
      if (v > 99U) v = 99U;
      if (v >= 10U) cbuf[p++] = (char)('0' + v / 10U);
      cbuf[p++] = (char)('0' + v % 10U);
      cbuf[p] = '\0';
      Frame_Print(0, 84U, cbuf);
    }

    s_last_freq = freq;
    s_last_state = eq_state_version;
    s_last_vol = audio_volume_db;
    s_last_cpu = g_cpuload_pct;
  }
  return header_dirty;
}

/* Full-width oscilloscope of the current playback waveform.
 * Waveform occupies rows 16..63, baseline at y=40. */
void SSD1306_ShowWaveform(uint32_t freq) {
  static uint32_t s_wave_peak = 4096U;   /* auto-range tracked peak */
  uint8_t header_dirty = DrawHeader(freq);

  /* Waveform area = pages 2..7 (rows 16..63) */
  Frame_ClearPages(2, 7);
  {
    const uint8_t BASE = 40;   /* baseline row */

    if (audio_wave_active) {
      /* Read the 128 most recent boxcar-averaged left-channel points.
       * Auto-range: scale linearly so the frame peak maps to +/-AMP pixels.
       * Peak rises fast (attack) and decays slowly (release) to avoid the
       * visible pumping of a symmetric AGC; the floor keeps near-silence
       * from being blown up into full-screen noise. */
      uint32_t wr = audio_wave_wr;
      int16_t prev_y = (int16_t)BASE;
      uint8_t x;
      uint32_t peak = 0U;

      for (x = 0; x < SSD1306_WIDTH; x++) {
        uint32_t idx = (wr - SSD1306_WIDTH + x) & (AUDIO_WAVE_LEN - 1U);
        int16_t sv = audio_wave_buf[idx];
        uint32_t mag = (uint32_t)(sv >= 0 ? sv : -sv);
        if (mag > peak) peak = mag;
      }
      if (peak > s_wave_peak) {
        s_wave_peak += (peak - s_wave_peak) >> 1U;   /* fast attack */
      } else {
        s_wave_peak -= (s_wave_peak - peak) >> 5U;   /* slow release */
      }
      if (s_wave_peak < 2048U) s_wave_peak = 2048U;  /* floor: -24 dBFS */
      if (s_wave_peak > 32768U) s_wave_peak = 32768U;

      for (x = 0; x < SSD1306_WIDTH; x++) {
        uint32_t idx = (wr - SSD1306_WIDTH + x) & (AUDIO_WAVE_LEN - 1U);
        int16_t s = audio_wave_buf[idx];
        /* Linear map: s / peak * 22 -> pixels, Q15 to stay in int32. */
        int32_t y = (int32_t)BASE - (int32_t)(((int32_t)s * 22) / (int32_t)s_wave_peak);
        if (y < 16) y = 16;
        if (y > 63) y = 63;
        Frame_VLine(x, (uint8_t)prev_y, (uint8_t)y);
        prev_y = (int16_t)y;
      }
    } else {
      /* No stream: a single flat line spanning the full screen width */
      uint8_t x;
      for (x = 0; x < SSD1306_WIDTH; x++) {
        Frame_Pixel(x, BASE);
        Frame_Pixel(x, BASE + 1);
      }
    }
  }

  Frame_FlushPages(2, 7);
  if (header_dirty) Frame_FlushPages(0, 1);
}


/* ---- Dual-channel LED-style level meter -------------------------------- */
/* Horizontal 20-segment bars for L/R, dB scale -60..0, symmetric attack /
 * release smoothing. Shares the header with the other views; double-press
 * PA0 cycles between them. */
#define METER_SEGS      20U
#define METER_MIN_DB    (-60)

static uint8_t MeterSegsFromDb(int16_t db) {
  int32_t s;
  if (db <= METER_MIN_DB) return 0U;
  if (db >= 0) return METER_SEGS;
  s = (int32_t)(((int32_t)db - METER_MIN_DB) * (int32_t)METER_SEGS) / (0 - METER_MIN_DB);
  if (s < 0) s = 0;
  if (s > (int32_t)METER_SEGS) s = (int32_t)METER_SEGS;
  return (uint8_t)s;
}

static int16_t MeterDbFromMag(uint16_t mag) {
  float db;
  if (mag == 0U) return METER_MIN_DB;
  db = 20.0f * log10f((float)mag / 32768.0f);   /* dBFS, NOT ln! */
  /* We capture instantaneous peaks, which for dense music sit near 0 dBFS
   * and would pin the bar. Subtract a crest-factor offset so typical music
   * lands mid-scale and the movement is visible. */
  db -= 12.0f;
  if (db < (float)METER_MIN_DB) db = (float)METER_MIN_DB;
  if (db > 0.0f) db = 0.0f;
  return (int16_t)db;
}

/* One horizontal bar: lit segments are 5px-wide solid columns filled y0..y1,
 * unlit segments are left blank (no baseline dots / bottom line). */
static void MeterBar(uint8_t y0, uint8_t y1, uint8_t lit) {
  uint8_t s, x, y;
  for (s = 0; s < METER_SEGS; s++) {
    x = s * 6U;                       /* 5px segment + 1px gap */
    if (s < lit) {
      for (y = y0; y <= y1; y++) {
        Frame_Pixel(x, y);     Frame_Pixel(x + 1U, y);
        Frame_Pixel(x + 2U, y); Frame_Pixel(x + 3U, y);
        Frame_Pixel(x + 4U, y);
      }
    }
  }
}

void SSD1306_ShowMeter(uint32_t freq) {
  static int16_t s_l_db = METER_MIN_DB, s_r_db = METER_MIN_DB;
  uint8_t header_dirty = DrawHeader(freq);
  uint16_t ml = 0U, mr = 0U;
  int16_t dl, dr;

  USBD_AUDIO_GetLevels(&ml, &mr);
  dl = MeterDbFromMag(ml);
  dr = MeterDbFromMag(mr);

  /* symmetric attack / release: rise and fall at the same rate */
  if (dl > s_l_db) s_l_db += (int16_t)((dl - s_l_db) >> 1U);
  else             s_l_db -= (int16_t)(((s_l_db - dl) >> 1U) + 1U);
  if (s_l_db < METER_MIN_DB) s_l_db = METER_MIN_DB;
  if (dr > s_r_db) s_r_db += (int16_t)((dr - s_r_db) >> 1U);
  else             s_r_db -= (int16_t)(((s_r_db - dr) >> 1U) + 1U);
  if (s_r_db < METER_MIN_DB) s_r_db = METER_MIN_DB;

  Frame_ClearPages(2, 7);
  Frame_Print(2, 0, "L");
  MeterBar(26U, 37U, MeterSegsFromDb(s_l_db));
  Frame_Print(5, 0, "R");
  MeterBar(50U, 61U, MeterSegsFromDb(s_r_db));

  Frame_FlushPages(2, 7);
  if (header_dirty) Frame_FlushPages(0, 1);
}


/* ---- 10-band spectrum analyzer view ------------------------------------ */
/* Ten vertical bars (rows 16..63) for log-spaced bands over 30Hz..15kHz.
 * Magnitude comes from the ISR bandpass+envelope bank; mapped dB -> bar
 * height with symmetric attack / release. Shares the top header. */
#define SPEC_VIEW_BANDS  10U
#define SPEC_TOP         16U
#define SPEC_BOT         63U
#define SPEC_BAR_W       10U          /* 10px bar + 2px gap = 12px pitch */
#define SPEC_BAR_PITCH   12U
#define SPEC_DB_FLOOR    (-54)        /* -54dB -> 0 rows */

static uint8_t SpecBarFromMag(uint16_t mag) {
  /* mag is 16-bit-ish envelope (0..32768+, already display-gained in ISR).
   * Convert to dBFS then map SPEC_DB_FLOOR..0 -> 0..bar-height px. */
  float db, rows;
  if (mag == 0U) return 0U;
  db = 20.0f * log10f((float)mag / 32768.0f);
  if (db < (float)SPEC_DB_FLOOR) return 0U;
  if (db > 0.0f) db = 0.0f;
  rows = (db - (float)SPEC_DB_FLOOR) * (float)(SPEC_BOT - SPEC_TOP + 1U)
         / (float)(0 - SPEC_DB_FLOOR);
  if (rows > (float)(SPEC_BOT - SPEC_TOP + 1U)) rows = (float)(SPEC_BOT - SPEC_TOP + 1U);
  return (uint8_t)rows;
}

void SSD1306_ShowSpectrum(uint32_t freq) {
  static uint8_t s_h[SPEC_VIEW_BANDS] = {0};
  uint8_t header_dirty = DrawHeader(freq);
  uint16_t m[SPEC_VIEW_BANDS];
  uint8_t i, x, y;

  USBD_AUDIO_SpectrumSnapshot();
  USBD_AUDIO_GetSpectrum(m);

  Frame_ClearPages(2, 7);
  for (i = 0; i < SPEC_VIEW_BANDS; i++) {
    uint8_t target = SpecBarFromMag(m[i]);
    /* symmetric attack / release, slower: step = diff/4 (+1 minimum) */
    if (target > s_h[i]) s_h[i] += (uint8_t)(((target - s_h[i]) >> 2U) + 1U);
    else                 s_h[i] -= (uint8_t)(((s_h[i] - target) >> 2U) + 1U);
    if (s_h[i] > (SPEC_BOT - SPEC_TOP + 1U)) s_h[i] = SPEC_BOT - SPEC_TOP + 1U;

    x = i * SPEC_BAR_PITCH;
    if (s_h[i]) {
      for (y = 0; y < s_h[i]; y++) {
        uint8_t row = SPEC_BOT - y;
        uint8_t k;
        for (k = 0; k < SPEC_BAR_W; k++) Frame_Pixel((uint8_t)(x + k), row);
      }
    }
  }
  /* Baseline under the bars */
  for (x = 0; x < (SPEC_VIEW_BANDS * SPEC_BAR_PITCH - 2U); x++) Frame_Pixel(x, SPEC_BOT);

  Frame_FlushPages(2, 7);
  if (header_dirty) Frame_FlushPages(0, 1);
}


/* ---- XY vectorscope view ------------------------------------------------ */
/* Left channel drives X, right channel drives Y. Correlated stereo draws a
 * diagonal line; phase/level differences open it into an ellipse or circle.
 * 256 paired (L,R) samples are plotted as dots over a faint center crosshair.
 * Auto-range: the frame's peak |L/R| is tracked (fast attack, slow release)
 * so even quiet material fills the plot area. Floor stops near-silence from
 * being amplified into full-screen noise. Shares the top header. */
void SSD1306_ShowXY(uint32_t freq) {
  static uint32_t s_xy_peak = 4096U;   /* auto-range tracked peak */
  uint8_t header_dirty = DrawHeader(freq);

  Frame_ClearPages(2, 7);

  /* Faint center crosshair as a reference (dotted, every 4 px) */
  {
    uint8_t x, y;
    for (x = 3; x < SSD1306_WIDTH - 2U; x += 4U) Frame_Pixel(x, 40U);
    for (y = 17U; y < 64U; y += 4U) Frame_Pixel(64U, y);
  }

  if (audio_xy_active) {
    uint32_t wr = audio_xy_wr;
    uint16_t i;
    uint32_t peak = 0U;

    /* Pass 1: frame peak across both channels */
    for (i = 0U; i < AUDIO_XY_LEN; i++) {
      uint32_t idx = (wr - AUDIO_XY_LEN + i) & (AUDIO_XY_LEN - 1U);
      int16_t l = audio_xy_l[idx];
      int16_t r = audio_xy_r[idx];
      uint32_t ml = (uint32_t)(l >= 0 ? l : -l);
      uint32_t mr = (uint32_t)(r >= 0 ? r : -r);
      if (ml > peak) peak = ml;
      if (mr > peak) peak = mr;
    }
    if (peak > s_xy_peak)      s_xy_peak += (peak - s_xy_peak) >> 2U;  /* moderate attack */
    else if (s_xy_peak > peak) s_xy_peak -= (s_xy_peak - peak) >> 4U;  /* slow release */
    if (s_xy_peak < 512U) s_xy_peak = 512U;      /* floor: -36 dBFS */
    if (s_xy_peak > 32768U) s_xy_peak = 32768U;

    /* Pass 2: plot with auto-range scaling (equal X/Y gain: half-span 48px
     * each) so phase geometry stays undistorted (a circle draws as a circle). */
    for (i = 0U; i < AUDIO_XY_LEN; i++) {
      uint32_t idx = (wr - AUDIO_XY_LEN + i) & (AUDIO_XY_LEN - 1U);
      int16_t l = audio_xy_l[idx];
      int16_t r = audio_xy_r[idx];
      int32_t px = 64 + ((int32_t)l * 48) / (int32_t)s_xy_peak;
      int32_t py = 40 - ((int32_t)r * 48) / (int32_t)s_xy_peak;
      if (px < 0) px = 0; else if (px > 127) px = 127;
      if (py < 16) py = 16; else if (py > 63) py = 63;
      Frame_Pixel((uint8_t)px, (uint8_t)py);
    }
  } else {
    /* No stream: center dot */
    Frame_Pixel(64U, 40U);
  }

  Frame_FlushPages(2, 7);
  if (header_dirty) Frame_FlushPages(0, 1);
}
