/* Copyright (c) 2026 SURA_
 * SPDX-License-Identifier: GPL-3.0-or-later
 * AI-generated code, reviewed and maintained by SURA_.
 */

#ifndef __EQ_H
#define __EQ_H

#include <stdint.h>

/* 10-band parametric EQ for STM32F446 (Cortex-M4F FPU).
 * Each band is a peaking/shelf biquad (DF2T). Coefficients are float and
 * computed on the PC (RBJ cookbook), then sent over USB HID.
 * The MCU only runs multiply-accumulate -> very cheap.
 * Default state is all-pass (b0=1, others=0), so enabling EQ does not
 * change the sound until the PC sends coefficients.
 */

#define EQ_NUM_BANDS      10U
#define EQ_COEFF_PER_BAND 5U    /* b0, b1, b2, a1, a2 */

/* HID vendor report payload (64 bytes max for full-speed HID):
 * 50 float32 coefficients (10 bands x 5) are split into 7 reports of
 * 8 floats each (last partially used), followed by EQ_CMD_APPLY to swap
 * atomically. Each report (40 bytes):
 *   byte 0      : command = 0x10 + report_index (0..6)
 *   byte 1      : sequence number
 *   bytes 2..33 : 8 x float32 coefficients (little endian)
 *   bytes 34..39: reserved
 */
#define EQ_HID_REPORT_SIZE   40U
/* HID Input reports must match the 64-byte size declared in the report
 * descriptor (1 Report ID + 63 data bytes), otherwise Windows HID drops them. */
#define EQ_HID_STATUS_SIZE   64U
#define EQ_HID_FLOATS_PER_RPT 8U
#define EQ_HID_NUM_REPORTS   7U     /* ceil(50 / 8) */
#define EQ_CMD_HEADER        0x10U  /* command base for coefficient reports */
#define EQ_CMD_APPLY         0x90U  /* sent after all reports to atomically swap */
#define EQ_CMD_DISABLE       0x91U  /* host -> device: bypass EQ (keep coefficients) */
#define EQ_CMD_GAIN          0x92U  /* host -> device: set signal gain (data[2] = mode) */
#define EQ_CMD_STATUS       0xA0U  /* legacy status request (HID IN disabled) */

/* EQ_ReceiveReport() return bits (HID IN status is currently disabled). */
#define EQ_EVT_NONE          0x00U
#define EQ_EVT_APPLIED       0x01U
#define EQ_EVT_STATUS_REQ    0x02U

/* Legacy status report layout (HID IN transmission is disabled):
 *   [0] = 0x01 (Report ID IN), [1] = 0xA0 (status marker),
 *   [2] = version, [3] = applied flag, [4] = band count,
 *   [5..8] = sample rate in Hz (uint32 LE), [9..] = reserved.
 */
#define EQ_STATUS_SR_OFFSET  5U

void EQ_Init(void);

/* Feed one mono sample through the 10-band cascade.
 * ch: 0 = left, 1 = right. Input/output are int32 with 24-bit audio
 * left-aligned (effective range -2^31 .. 2^31). */
int32_t EQ_Process(int32_t in, uint8_t ch);

/* HID report handler: copies incoming coefficient floats into the staging
 * buffer. Returns EQ_EVT_APPLIED on APPLY, EQ_EVT_STATUS_REQ on 0xA0, or
 * EQ_EVT_NONE. */
uint8_t EQ_ReceiveReport(const uint8_t *data, uint32_t len);

/* Atomically switch to staged coefficients (called on EQ_CMD_APPLY). */
void EQ_Apply(void);

/* Update the sample rate that is reported to the PC. Called from the audio
 * interface whenever the USB host sets/negotiates the stream frequency. */
void EQ_SetSampleRate(uint32_t sr);

/* Fill the legacy status report; HID IN transmission is disabled. */
void EQ_GetStatus(uint8_t *buf);

/* Commit any pending EQ setting change to Flash. Call from the main loop. */
void EQ_SavePending(void);

/* EQ enable state: 0 = bypassed, 1 = active. APPLY sets 1; EQ_CMD_DISABLE
 * sets 0 (coefficients are kept). OLED shows "EQ" top-right only when on. */
extern volatile uint8_t eq_enabled;
/* Display-only: bumped whenever eq_enabled or gain mode changes so the OLED
 * header redraws. */
extern volatile uint8_t eq_state_version;

/* Signal gain mode (applied AFTER the EQ cascade):
 *   0 = 0 dB  (disabled, unity)
 *   1 = -3 dB (low gain,  factor 0.7079)
 *   2 = +3 dB (high gain, factor 1.4125)
 * Set by EQ_CMD_GAIN (data[2] = mode). OLED shows L/H left of "EQ". */
#define EQ_GAIN_NORMAL       0U
#define EQ_GAIN_LOW          1U
#define EQ_GAIN_HIGH         2U
extern volatile uint8_t eq_gain_mode;
/* Convert the current gain mode to a linear factor (called in audio ISR). */
float EQ_GetGainFactor(void);

/* Set signal gain mode with bounds check. Clears biquad state, bumps the
 * display version and marks persistence pending. Shared by HID EQ_CMD_GAIN
 * and the PA0 short-press handler so both paths behave identically. */
void EQ_SetGainMode(uint8_t mode);

/* Cycle gain 0 -> 1 -> 2 -> 0 (called on PA0 short press from main loop). */
void EQ_CycleGain(void);

/* OLED display view mode, persisted in Flash alongside the EQ settings.
 *   0 = waveform, 1 = stereo level meter, 2 = 10-band spectrum, 3 = XY scope.
 * Restored by EQ_Init() on power-up; main loop reads it to pick the view.
 * EQ_SetDisplayMode() marks the change for deferred Flash save. */
#define EQ_DISPLAY_WAVEFORM   0U
#define EQ_DISPLAY_METER      1U
#define EQ_DISPLAY_SPECTRUM   2U
#define EQ_DISPLAY_XY         3U
extern volatile uint8_t eq_display_mode;
void EQ_SetDisplayMode(uint8_t mode);

/* Read-only access for potential display/debug use. */
extern volatile float eq_coeffs_active[EQ_NUM_BANDS * EQ_COEFF_PER_BAND];

#endif /* __EQ_H */
