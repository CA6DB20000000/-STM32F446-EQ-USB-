/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

/* 10-band parametric EQ - DF2T biquad cascade, float (Cortex-M4F FPU).
 * Coefficients supplied by PC app; MCU runs MAC only.
 * Coefficients, enable state and gain mode persist in Flash (sector 7). */
#include "eq.h"
#include "stm32f4xx_hal.h"
#include "bsp_audio.h"   /* BSP_AUDIO_OUT_PauseStream / ResumeStream */
#include <string.h>

#define EQ_TOTAL_COEFFS (EQ_NUM_BANDS * EQ_COEFF_PER_BAND)

/* ---- Flash storage layout (sector 7 @ 0x08060000, 128KB on 512KB device) ----
 * word 0       : magic 0x46513245U ("FQ2E")
 * word 1       : version 2
 * word 2       : coefficient count (50)
 * word 3..52   : 50 x float32 coefficients (b0,b1,b2,a1,a2 per band)
 * word 53      : eq_enabled (0=bypass, 1=active)
 * word 54      : low 8 bits = eq_gain_mode (0=0dB,1=-3dB,2=+3dB);
 *                bits 8..15 = display mode (0=wave,1=meter,2=spectrum,3=XY).
 *                Packing into the unused upper bits keeps the record layout
 *                (and version) unchanged, so existing saved EQ data stays valid.
 * word 55      : checksum (sum of words 0..54)
 * total 56 words = 224 bytes. */
#define EQ_FLASH_ADDR     0x08060000U
#define EQ_FLASH_SECTOR   FLASH_SECTOR_7
#define EQ_FLASH_MAGIC    0x46513245U
#define EQ_FLASH_VERSION  2U
#define EQ_FLASH_WORDS    56U
#define EQ_DISP_MODE_SHIFT 8U
#define EQ_DISP_MODE_MASK  0x0000FF00U

/* ---- Display-mode persistence: append-only log in sector 4 (0x08010000) ----
 * View switches must not interrupt audio. The EQ path above erases a 128KB
 * sector (~110ms with IRQs off) and pauses the I2S DMA to hide the stutter,
 * which cuts the audio. Instead every view change here just programs ONE word
 * (~50us, no erase, no DMA pause): bits[31..8] = marker, bits[7..0] = mode.
 * On boot the last valid record is restored; the sector is erased only after
 * it fills (16384 switches - practically unreachable). Sector 4 is free: the
 * firmware occupies only sectors 0-2. The EQ word54 packing above is kept as
 * a redundant fallback, but this log takes priority on load. */
#define DISP_FLASH_ADDR    0x08010000U
#define DISP_FLASH_SECTOR  FLASH_SECTOR_4
#define DISP_LOG_MARKER    0xA5D00000U
#define DISP_LOG_WORDS     16384U
static uint32_t disp_log_wr = 0U;   /* next free log slot, set by DISP_LoadMode */

/* Active coefficients (read in audio ISR) and staging buffer (written by USB). */
volatile float eq_coeffs_active[EQ_TOTAL_COEFFS];
static volatile float eq_coeffs_stage[EQ_TOTAL_COEFFS];

/* Per-channel state: z1,z2 for each band. Layout [ch][band][2]. */
static float eq_state[2][EQ_NUM_BANDS][2];

/* Reception tracking: bitmask of reports received in the current transaction. */
static volatile uint32_t eq_rx_mask = 0U;
static volatile uint8_t  eq_seq = 0U;
static volatile uint8_t  eq_applied = 0U;
/* EQ on/off: APPLY -> 1 (active), EQ_CMD_DISABLE -> 0 (bypass). */
volatile uint8_t eq_enabled = 0U;
/* Signal gain mode: 0=0dB, 1=-3dB, 2=+3dB. Applied after the EQ cascade. */
volatile uint8_t eq_gain_mode = EQ_GAIN_NORMAL;
/* OLED display view, persisted in Flash; 0=wave, 1=meter, 2=spectrum, 3=XY. */
volatile uint8_t eq_display_mode = EQ_DISPLAY_WAVEFORM;
/* Display-only counter: bumped whenever eq_enabled / gain mode changes. */
volatile uint8_t eq_state_version = 0U;
/* Sample rate currently negotiated by the USB audio host. */
static volatile uint32_t eq_sample_rate = 96000U;

/* Deferred Flash write: set by EQ_Apply / gain / disable, consumed by main loop. */
static volatile uint8_t eq_save_pending = 0U;

static void EQ_ClearState(void)
{
  uint32_t ch, band;
  for (ch = 0; ch < 2U; ch++)
    for (band = 0; band < EQ_NUM_BANDS; band++) {
      eq_state[ch][band][0] = 0.0f;
      eq_state[ch][band][1] = 0.0f;
    }
}

/* Read persisted settings. Returns 1 when a valid record was loaded. */
static uint8_t EQ_LoadFromFlash(void)
{
  const uint32_t *p = (const uint32_t *)EQ_FLASH_ADDR;
  uint32_t i, sum = 0U;
  uint32_t words[EQ_FLASH_WORDS];

  if (p[0] != EQ_FLASH_MAGIC || p[1] != EQ_FLASH_VERSION ||
      p[2] != EQ_TOTAL_COEFFS) {
    return 0U;
  }
  for (i = 0; i < EQ_FLASH_WORDS; i++) words[i] = p[i];
  for (i = 0; i < EQ_FLASH_WORDS - 1U; i++) sum += words[i];
  if (words[EQ_FLASH_WORDS - 1U] != sum) return 0U;

  for (i = 0; i < EQ_TOTAL_COEFFS; i++) {
    uint32_t bits = words[3U + i];
    float f;
    memcpy(&f, &bits, 4);
    eq_coeffs_active[i] = f;
  }
  eq_enabled = (words[EQ_FLASH_WORDS - 3U] != 0U) ? 1U : 0U;
  eq_gain_mode = (uint8_t)words[EQ_FLASH_WORDS - 2U];
  if (eq_gain_mode > EQ_GAIN_HIGH) eq_gain_mode = EQ_GAIN_NORMAL;
  eq_display_mode = (uint8_t)((words[EQ_FLASH_WORDS - 2U] & EQ_DISP_MODE_MASK)
                              >> EQ_DISP_MODE_SHIFT);
  if (eq_display_mode > EQ_DISPLAY_XY) eq_display_mode = EQ_DISPLAY_WAVEFORM;
  return 1U;
}

/* RAM-resident Flash writer. STM32F4 cannot fetch instructions from the
 * Flash array while it is being erased/programmed, so this entire routine
 * (including register polling) must execute from SRAM. Interrupts are
 * disabled for the whole sequence because their vectors also live in Flash. */
__attribute__((section(".RamFunc"), noinline))
static void EQ_SaveToFlash(const uint32_t *words)
{
  uint32_t i;
  uint32_t primask = __get_PRIMASK();

  __disable_irq();

  while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }

  FLASH->KEYR = 0x45670123U;
  FLASH->KEYR = 0xCDEF89ABU;

  FLASH->CR &= ~(FLASH_CR_SNB | FLASH_CR_PSIZE);
  FLASH->CR |= (EQ_FLASH_SECTOR << FLASH_CR_SNB_Pos) |
               FLASH_CR_SER | (2U << FLASH_CR_PSIZE_Pos) |
               FLASH_VOLTAGE_RANGE_3;
  FLASH->CR |= FLASH_CR_STRT;
  while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }
  FLASH->CR &= ~FLASH_CR_SER;

  FLASH->CR |= FLASH_CR_PG;
  for (i = 0; i < EQ_FLASH_WORDS; i++) {
    *(volatile uint32_t *)(EQ_FLASH_ADDR + i * 4U) = words[i];
    while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }
  }
  FLASH->CR &= ~FLASH_CR_PG;

  FLASH->CR |= FLASH_CR_LOCK;

  if (primask == 0U) __enable_irq();
}

/* ---- Display-mode append-only log helpers (sector 4) ---- */
/* Erase the log sector. Only called when the 16384-slot log fills. Kept in
 * SRAM like EQ_SaveToFlash; IRQs off for the ~100ms sector erase. */
__attribute__((section(".RamFunc"), noinline))
static void DISP_EraseLog(void)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }
  FLASH->KEYR = 0x45670123U;
  FLASH->KEYR = 0xCDEF89ABU;
  FLASH->CR &= ~(FLASH_CR_SNB | FLASH_CR_PSIZE);
  FLASH->CR |= (DISP_FLASH_SECTOR << FLASH_CR_SNB_Pos) |
               FLASH_CR_SER | (2U << FLASH_CR_PSIZE_Pos) |
               FLASH_VOLTAGE_RANGE_3;
  FLASH->CR |= FLASH_CR_STRT;
  while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }
  FLASH->CR &= ~FLASH_CR_SER;
  FLASH->CR |= FLASH_CR_LOCK;
  if (primask == 0U) __enable_irq();
}

/* Program a single 32-bit word in the log sector. One x32 program is ~50us
 * with IRQs briefly masked; NO sector erase and NO DMA pause, so the audio
 * stream keeps running. Must run from SRAM (Flash can't be read while
 * programming). */
__attribute__((section(".RamFunc"), noinline))
static void DISP_ProgramWord(uint32_t slot, uint32_t value)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }
  FLASH->KEYR = 0x45670123U;
  FLASH->KEYR = 0xCDEF89ABU;
  FLASH->CR &= ~(FLASH_CR_SNB | FLASH_CR_PSIZE);
  FLASH->CR |= (DISP_FLASH_SECTOR << FLASH_CR_SNB_Pos) |
               (2U << FLASH_CR_PSIZE_Pos) | FLASH_VOLTAGE_RANGE_3;
  FLASH->CR |= FLASH_CR_PG;
  *(volatile uint32_t *)(DISP_FLASH_ADDR + slot * 4U) = value;
  while ((FLASH->SR & FLASH_SR_BSY) != 0U) { }
  FLASH->CR &= ~FLASH_CR_PG;
  FLASH->CR |= FLASH_CR_LOCK;
  if (primask == 0U) __enable_irq();
}

/* Scan the log at boot: find the last valid record and set the next write
 * slot. A valid word has the marker in its upper 24 bits and mode <= 3. */
static uint8_t DISP_LoadMode(void)
{
  const uint32_t *p = (const uint32_t *)DISP_FLASH_ADDR;
  uint32_t i;
  uint8_t mode = EQ_DISPLAY_WAVEFORM;

  disp_log_wr = 0U;
  for (i = 0U; i < DISP_LOG_WORDS; i++) {
    uint32_t v = p[i];
    if ((v & 0xFFFFFF00U) != DISP_LOG_MARKER) break;  /* end of log / erased */
    mode = (uint8_t)(v & 0xFFU);
    if (mode > EQ_DISPLAY_XY) mode = EQ_DISPLAY_WAVEFORM;
    disp_log_wr = i + 1U;
  }
  return mode;
}

void EQ_SavePending(void)
{
  uint32_t words[EQ_FLASH_WORDS];
  uint32_t i;

  if (!eq_save_pending) return;
  eq_save_pending = 0U;

  words[0] = EQ_FLASH_MAGIC;
  words[1] = EQ_FLASH_VERSION;
  words[2] = EQ_TOTAL_COEFFS;
  for (i = 0; i < EQ_TOTAL_COEFFS; i++) {
    uint32_t bits;
    memcpy(&bits, (const void *)&eq_coeffs_active[i], 4);
    words[3U + i] = bits;
  }
  words[EQ_FLASH_WORDS - 3U] = eq_enabled;
  words[EQ_FLASH_WORDS - 2U] = ((uint32_t)eq_gain_mode & 0xFFU) |
                               (((uint32_t)eq_display_mode << EQ_DISP_MODE_SHIFT) & EQ_DISP_MODE_MASK);
  words[EQ_FLASH_WORDS - 1U] = 0U;
  for (i = 0; i < EQ_FLASH_WORDS - 1U; i++)
    words[EQ_FLASH_WORDS - 1U] += words[i];

  /* Stop the I2S DMA before the erase. EQ_SaveToFlash() disables IRQs for the
   * whole ~110ms erase/program sequence; without this the circular DMA keeps
   * replaying the same ~12ms buffer slice and sounds like a stutter. Pausing
   * the stream (no MUTE pin change) makes the DAC stop fetching data, so the
   * glitch becomes a brief silent gap instead of a repeated chunk. Resume
   * right after, while IRQs are back on. */
  BSP_AUDIO_OUT_PauseStream();
  EQ_SaveToFlash(words);
  BSP_AUDIO_OUT_ResumeStream();
}

void EQ_Init(void)
{
  uint32_t i;
  uint8_t loaded = EQ_LoadFromFlash();

  if (!loaded) {
    for (i = 0; i < EQ_NUM_BANDS; i++) {
      eq_coeffs_active[i * EQ_COEFF_PER_BAND + 0] = 1.0f;
      eq_coeffs_active[i * EQ_COEFF_PER_BAND + 1] = 0.0f;
      eq_coeffs_active[i * EQ_COEFF_PER_BAND + 2] = 0.0f;
      eq_coeffs_active[i * EQ_COEFF_PER_BAND + 3] = 0.0f;
      eq_coeffs_active[i * EQ_COEFF_PER_BAND + 4] = 0.0f;
    }
    eq_enabled = 0U;
    eq_gain_mode = EQ_GAIN_NORMAL;
  }

  /* Display view: the append-only log (sector 4) takes priority over the
   * legacy EQ word54 fallback. Empty log -> keep whatever EQ_LoadFromFlash
   * restored (or the default waveform). */
  {
    const uint32_t *p = (const uint32_t *)DISP_FLASH_ADDR;
    if ((p[0] & 0xFFFFFF00U) == DISP_LOG_MARKER) {
      eq_display_mode = DISP_LoadMode();
    } else {
      DISP_LoadMode();   /* still initializes disp_log_wr for a fresh log */
    }
  }

  memcpy((void *)eq_coeffs_stage, (const void *)eq_coeffs_active,
         sizeof(eq_coeffs_active));
  EQ_ClearState();
  eq_rx_mask = 0U;
  eq_applied = loaded;
  eq_state_version = 0U;
  eq_save_pending = 0U;
}

/* 10^(-3/20) = 0.707946, 10^(+3/20) = 1.412538. */
float EQ_GetGainFactor(void)
{
  if (eq_gain_mode == EQ_GAIN_LOW)  return 0.70794578f;
  if (eq_gain_mode == EQ_GAIN_HIGH) return 1.41253754f;
  return 1.0f;
}

/* Set gain mode, clamping invalid values to unity. Clearing the biquad
 * history avoids a transient when the gain changes. */
void EQ_SetGainMode(uint8_t mode)
{
  if (mode > EQ_GAIN_HIGH) mode = EQ_GAIN_NORMAL;
  if (mode == eq_gain_mode) return;
  eq_gain_mode = mode;
  EQ_ClearState();
  eq_state_version++;
  eq_save_pending = 1U;
}

void EQ_CycleGain(void)
{
  EQ_SetGainMode((uint8_t)((eq_gain_mode + 1U) % (EQ_GAIN_HIGH + 1U)));
}

void EQ_SetDisplayMode(uint8_t mode)
{
  if (mode > EQ_DISPLAY_XY) mode = EQ_DISPLAY_WAVEFORM;
  if (mode == eq_display_mode) return;
  eq_display_mode = mode;
  /* Append one word to the log: ~50us single-word program, no sector erase,
   * no I2S DMA pause -> audio output is NOT interrupted on a view switch.
   * Only when the log fills (16384 switches) do we erase, which in practice
   * never happens; even then the brief gap is acceptable. */
  if (disp_log_wr >= DISP_LOG_WORDS) {
    DISP_EraseLog();
    disp_log_wr = 0U;
  }
  DISP_ProgramWord(disp_log_wr, DISP_LOG_MARKER | (uint32_t)mode);
  disp_log_wr++;
}

int32_t EQ_Process(int32_t in, uint8_t ch)
{
  float x;
  uint32_t b;
  uint32_t c = (ch > 1U) ? 0U : (uint32_t)ch;
  float g;

  if (!eq_enabled && eq_gain_mode == EQ_GAIN_NORMAL) return in;

  x = (float)in * (1.0f / 2147483648.0f);

  if (eq_enabled) {
    for (b = 0; b < EQ_NUM_BANDS; b++) {
      volatile float *co = (volatile float *)&eq_coeffs_active[b * EQ_COEFF_PER_BAND];
      float b0 = co[0], b1 = co[1], b2 = co[2], a1 = co[3], a2 = co[4];
      float z1 = eq_state[c][b][0], z2 = eq_state[c][b][1];
      float y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      eq_state[c][b][0] = z1;
      eq_state[c][b][1] = z2;
      x = y;
    }
  }

  g = EQ_GetGainFactor();
  if (g != 1.0f) x *= g;

  float out = x * 2147483648.0f;
  if (out >= 2147483520.0f) return 0x7FFFFFC0;
  if (out <= -2147483648.0f) return 0x80000000;
  return (int32_t)out;
}

uint8_t EQ_ReceiveReport(const uint8_t *data, uint32_t len)
{
  if (len < EQ_HID_REPORT_SIZE) return 0U;

  uint32_t off = 0U;
  uint8_t c1 = data[1];
  if ((c1 >= EQ_CMD_HEADER && c1 < (EQ_CMD_HEADER + EQ_HID_NUM_REPORTS)) ||
      c1 == EQ_CMD_APPLY || c1 == EQ_CMD_DISABLE || c1 == EQ_CMD_GAIN ||
      c1 == EQ_CMD_STATUS) {
    off = 1U;
  }
  data += off;

  uint8_t cmd = data[0];
  if (cmd >= EQ_CMD_HEADER && cmd < (EQ_CMD_HEADER + EQ_HID_NUM_REPORTS)) {
    uint32_t rpt = (uint32_t)(cmd - EQ_CMD_HEADER);
    uint32_t base = rpt * EQ_HID_FLOATS_PER_RPT;
    uint32_t i;
    if (base >= EQ_TOTAL_COEFFS) return 0U;
    for (i = 0; i < EQ_HID_FLOATS_PER_RPT && (base + i) < EQ_TOTAL_COEFFS; i++) {
      uint32_t off = 2U + i * 4U;
      uint32_t bits = (uint32_t)data[off] |
                      ((uint32_t)data[off + 1] << 8) |
                      ((uint32_t)data[off + 2] << 16) |
                      ((uint32_t)data[off + 3] << 24);
      float f;
      memcpy(&f, &bits, 4);
      eq_coeffs_stage[base + i] = f;
    }
    eq_rx_mask |= (1UL << rpt);
    eq_seq = data[1];
  } else if (cmd == EQ_CMD_APPLY) {
    if (eq_rx_mask == ((1UL << EQ_HID_NUM_REPORTS) - 1UL)) {
      EQ_Apply();
      eq_rx_mask = 0U;
      return EQ_EVT_APPLIED;
    }
  } else if (cmd == EQ_CMD_DISABLE) {
    eq_enabled = 0U;
    EQ_ClearState();
    eq_state_version++;
    eq_save_pending = 1U;
    return EQ_EVT_NONE;
  } else if (cmd == EQ_CMD_GAIN) {
    EQ_SetGainMode(data[2]);
    return EQ_EVT_NONE;
  } else if (cmd == EQ_CMD_STATUS) {
    return EQ_EVT_STATUS_REQ;
  }
  return EQ_EVT_NONE;
}

void EQ_SetSampleRate(uint32_t sr)
{
  if (sr >= 8000U && sr <= 192000U)
    eq_sample_rate = sr;
}

void EQ_Apply(void)
{
  uint32_t i;
  for (i = 0; i < EQ_TOTAL_COEFFS; i++)
    eq_coeffs_active[i] = eq_coeffs_stage[i];
  EQ_ClearState();
  eq_applied = 1U;
  eq_enabled = 1U;
  eq_state_version++;
  eq_save_pending = 1U;
}

void EQ_GetStatus(uint8_t *buf)
{
  uint32_t sr = eq_sample_rate;

  memset(buf, 0, EQ_HID_STATUS_SIZE);
  buf[0] = 1U;
  buf[1] = EQ_CMD_STATUS;
  buf[2] = 1U;
  buf[3] = eq_applied;
  buf[4] = (uint8_t)EQ_NUM_BANDS;
  memcpy(&buf[EQ_STATUS_SR_OFFSET], &sr, 4U);
}
