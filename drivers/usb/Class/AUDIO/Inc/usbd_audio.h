/**
  ******************************************************************************
  * @file    usbd_audio.h
  * @author  MCD Application Team
  * @brief   header file for the usbd_audio.c file.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2015 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                      http://www.st.com/SLA0044
  *
  ******************************************************************************
  */

#ifndef __USB_AUDIO_H
#define __USB_AUDIO_H

#ifdef __cplusplus
 extern "C" {
#endif

#include  "usbd_ioreq.h"


#ifndef USBD_AUDIO_FREQ_DEFAULT
#define USBD_AUDIO_FREQ_DEFAULT                       96000U
#endif

#ifndef USBD_AUDIO_FREQ_MAX
#define USBD_AUDIO_FREQ_MAX                           96000U
#endif

// See USB Device Class Definition for Audio Devices v1.0 p.77
 // max volume is 0dB, this is to avoid clipping
 #ifndef USBD_AUDIO_VOL_MAX
 #define USBD_AUDIO_VOL_MAX                            0x0000U
 #endif

 // 1dB <=> 0x100, -96dB = 0xA000
 #ifndef USBD_AUDIO_VOL_MIN
 #define USBD_AUDIO_VOL_MIN                            0xA000U
 #endif

 #ifndef USBD_AUDIO_VOL_DEFAULT
 #define USBD_AUDIO_VOL_DEFAULT                        0xA000U
 #endif

 // 3dB step resolution
 #ifndef USBD_AUDIO_VOL_STEP
 #define USBD_AUDIO_VOL_STEP                           0x0300U
 #endif

 // default mute state is off (unmuted)
#ifndef USBD_AUDIO_MUTE_DEFAULT
#define USBD_AUDIO_MUTE_DEFAULT                     	0x00U
#endif

/* Interface */
#ifndef USBD_MAX_NUM_INTERFACES
#define USBD_MAX_NUM_INTERFACES                       1U
#endif

/* bEndpointAddress, see UAC 1.0 spec, p.61 */
#define AUDIO_OUT_EP                                  0x01U
#define AUDIO_IN_EP                                   0x81U

/* HID control interface (EQ parameter channel) */
#define HID_OUT_EP                                    0x02U   /* interrupt OUT, host -> MCU */
#define HID_IN_EP                                     0x82U   /* interrupt IN, MCU -> host (status) */
#define HID_INTERFACE_NUM                             0x02U

#define SOF_RATE                                      0x02U

/* 124 (audio) + 9 (HID iface) + 9 (HID desc) + 7 (EP2 OUT) + 7 (EP2 IN) = 156 */
#define USB_AUDIO_CONFIG_DESC_SIZ                     156
#define HID_REPORT_DESC_SIZ                           (uint8_t)0x26U   /* 38 bytes */

#define AUDIO_INTERFACE_DESC_SIZE                     0x09U
#define USB_AUDIO_DESC_SIZ                            0x09U
#define AUDIO_STANDARD_ENDPOINT_DESC_SIZE             0x09U
#define AUDIO_STREAMING_ENDPOINT_DESC_SIZE            0x07U

#define AUDIO_DESCRIPTOR_TYPE                         0x21U
#define USB_DEVICE_CLASS_AUDIO                        0x01U
#define AUDIO_SUBCLASS_AUDIOCONTROL                   0x01U
#define AUDIO_SUBCLASS_AUDIOSTREAMING                 0x02U
#define AUDIO_PROTOCOL_UNDEFINED                      0x00U
#define AUDIO_STREAMING_GENERAL                       0x01U
#define AUDIO_STREAMING_FORMAT_TYPE                   0x02U

/* Audio Descriptor Types */
#define AUDIO_INTERFACE_DESCRIPTOR_TYPE               0x24U
#define AUDIO_ENDPOINT_DESCRIPTOR_TYPE                0x25U

/* Audio Control Interface Descriptor Subtypes */
#define AUDIO_CONTROL_HEADER                          0x01U
#define AUDIO_CONTROL_INPUT_TERMINAL                  0x02U
#define AUDIO_CONTROL_OUTPUT_TERMINAL                 0x03U
#define AUDIO_CONTROL_FEATURE_UNIT                    0x06U

#define AUDIO_INPUT_TERMINAL_DESC_SIZE                0x0CU
#define AUDIO_OUTPUT_TERMINAL_DESC_SIZE               0x09U
#define AUDIO_STREAMING_INTERFACE_DESC_SIZE           0x07U

#define AUDIO_CONTROL_MUTE                            0x0001U
#define AUDIO_CONTROL_VOL                             0x0002U

#define AUDIO_FORMAT_TYPE_I                           0x01U
#define AUDIO_FORMAT_TYPE_III                         0x03U

#define AUDIO_ENDPOINT_GENERAL                        0x01U

/* Audio Requests */
#define AUDIO_REQ_GET_CUR                             0x81U
#define AUDIO_REQ_GET_MIN                             0x82U
#define AUDIO_REQ_GET_MAX                             0x83U
#define AUDIO_REQ_GET_RES                             0x84U
#define AUDIO_REQ_SET_CUR                             0x01U
#define AUDIO_REQ_SET_MIN                             0x02U
#define AUDIO_REQ_SET_MAX                             0x03U
#define AUDIO_REQ_SET_RES                             0x04U

#define AUDIO_OUT_STREAMING_CTRL                      0x02U

/* Audio Control Requests */
#define AUDIO_CONTROL_REQ                             0x01U
/* Feature Unit, UAC Spec 1.0 p.102 */
#define AUDIO_CONTROL_REQ_FU_MUTE                     0x01U
#define AUDIO_CONTROL_REQ_FU_VOL                      0x02U

/* Audio Streaming Requests */
#define AUDIO_STREAMING_REQ                           0x02U
#define AUDIO_STREAMING_REQ_FREQ_CTRL                 0x01U
#define AUDIO_STREAMING_REQ_PITCH_CTRL                0x02U


// Max packet size: (freq / 1000 + extra_samples) * channels * bytes_per_sample
// e.g. 96kHz, 24bit : (96000 / 1000 + 1) * 2(stereo) * 3(24bit) = 582 bytes

#define AUDIO_OUT_PACKET_24B                          ((uint16_t)((USBD_AUDIO_FREQ_MAX / 1000U + 1) * 2U * 3U))

/* Input endpoint is for feedback. See USB 1.1 Spec, 5.10.4.2 Feedback. */
#define AUDIO_IN_PACKET                               3U

// Number of sub-packets in the audio transfer buffer.
// You can modify this value but always make sure that it is an even number higher than 3.
// Larger values will increase latency since we start playing only when the buffer is half-full
#define AUDIO_OUT_PACKET_NUM                          8U

// Total size of the audio transfer buffer
#define AUDIO_TOTAL_BUF_SIZE                          ((uint16_t)((USBD_AUDIO_FREQ_MAX / 1000U + 1) * 2U * 3U * AUDIO_OUT_PACKET_NUM))


// The minimum distance between rd_ptr and wr_ptr to prevent overwriting unplayed buffer

#define AUDIO_BUF_SAFEZONE_SAMPLES                    ((USBD_AUDIO_FREQ_MAX / 1000U) + 1)

    /* Audio Commands enumeration */
typedef enum
{
  AUDIO_CMD_START = 1,
  AUDIO_CMD_PLAY,
  AUDIO_CMD_STOP,
} AUDIO_CMD_TypeDef;


typedef enum
{
  AUDIO_OFFSET_NONE = 0,
  AUDIO_OFFSET_HALF,
  AUDIO_OFFSET_FULL,
  AUDIO_OFFSET_UNKNOWN,
} AUDIO_OffsetTypeDef;



 typedef struct
{
   uint8_t cmd;                    /* bRequest */
   uint8_t req_type;               /* bmRequest */
   uint8_t cs;                     /* wValue (high byte): Control Selector */
   uint8_t cn;                     /* wValue (low byte): Control Number */
   uint8_t unit;                   /* wIndex: Feature Unit ID, Extension Unit ID, or Interface, Endpoint */
   uint8_t len;                    /* wLength */
   uint8_t data[USB_MAX_EP0_SIZE]; /* Data */
}
USBD_AUDIO_ControlTypeDef;



typedef struct
{
  uint32_t                  alt_setting;
  uint16_t                  buffer[AUDIO_TOTAL_BUF_SIZE];
  AUDIO_OffsetTypeDef       offset;
  uint8_t                   rd_enable;
  uint16_t                  rd_ptr;
  uint16_t                  wr_ptr;
  uint32_t                  freq;
  uint32_t                  bit_depth;
  int16_t                   volume;
  int32_t                   vol_3dB_shift; // 3dB attenuation steps equivalent to volume setting
  uint8_t                   mute; // 0 = unmuted, 1 = muted
  USBD_AUDIO_ControlTypeDef control;
} USBD_AUDIO_HandleTypeDef;


typedef struct
{
    int8_t  (*Init)         (uint32_t  audioFreq, int16_t volume, uint8_t options);
    int8_t  (*DeInit)       (uint8_t options);
    int8_t  (*AudioCmd)     (uint16_t* pbuf, uint32_t size, uint8_t cmd);
    int8_t  (*VolumeCtl)    (int16_t vol);
    int8_t  (*MuteCtl)      (uint8_t cmd);
    int8_t  (*PeriodicTC)   (uint8_t cmd);
    int8_t  (*GetState)     (void);
} USBD_AUDIO_ItfTypeDef;

extern USBD_ClassTypeDef  USBD_AUDIO;
#define USBD_AUDIO_CLASS    &USBD_AUDIO

/* Real-time waveform samples for OLED display (16-bit mono, decimated by 8) */
#define AUDIO_WAVE_LEN        128U
extern volatile int16_t   audio_wave_buf[AUDIO_WAVE_LEN];
extern volatile uint32_t  audio_wave_wr;
extern volatile uint32_t  audio_wave_active;

/* Dual-channel peak level for the OLED meter. Each is the max |sample|
 * (16-bit magnitude, 0..32768) since the last read. Atomically read+clear. */
void USBD_AUDIO_GetLevels(uint16_t *left, uint16_t *right);

/* Paired L/R instantaneous samples for the OLED XY (vectorscope) view.
 * 16-bit post-EQ samples, decimated by 8 (one L/R pair per 8 audio samples).
 * Ring buffer written in the ISR; main loop reads the latest N points. */
#define AUDIO_XY_LEN          256U
extern volatile int16_t   audio_xy_l[AUDIO_XY_LEN];
extern volatile int16_t   audio_xy_r[AUDIO_XY_LEN];
extern volatile uint32_t  audio_xy_wr;
extern volatile uint32_t  audio_xy_active;

/* 10-band spectrum for the OLED analyzer. bands[0..9] are smoothed envelope
 * magnitudes (0..32768-ish) for 30Hz..15kHz log-spaced bands (edges
 * 30/56/104/194/360/671/1249/2325/4328/8057/15000 Hz; centers are the
 * geometric means of adjacent edges). Atomically copied out by the main loop. */
#define AUDIO_SPECTRUM_BANDS  10U
void USBD_AUDIO_SpectrumSnapshot(void);
void USBD_AUDIO_GetSpectrum(uint16_t *bands);

/* Current playback volume in whole dB (0 .. -96), mirrored from haudio->volume
 * so the OLED header can display it without touching the dynamic class data. */
extern volatile int16_t audio_volume_db;

/* HID EQ status: set by USB ISR on APPLY, handled in main loop */
extern volatile uint8_t eq_status_pending;
void USBD_AUDIO_SendEQStatus(USBD_HandleTypeDef *pdev);

/* ---- Audio ISR CPU load measurement (DWT->CYCCNT) ----------------------- */
/* Call once at startup to enable the DWT cycle counter. */
void CPULOAD_Init(void);
/* ISR entry/exit bookkeeping: adds (CYCCNT - c0) to the busy tally.
 * c0 must be captured with CPULOAD_Enter() at ISR entry. */
#define CPULOAD_ENTER()  uint32_t _cpuload_c0 = DWT->CYCCNT
#define CPULOAD_EXIT()   do { g_cpuload_busy += (DWT->CYCCNT - _cpuload_c0); } while (0)
extern volatile uint32_t g_cpuload_busy;   /* accumulated busy cycles (ISR writes) */
extern volatile uint8_t  g_cpuload_pct;    /* load percentage 0..100 (main loop) */
/* 1-second window: atomically read+clear busy, update pct. Call from main loop. */
void CPULOAD_Update(void);


uint8_t  USBD_AUDIO_RegisterInterface  (USBD_HandleTypeDef   *pdev,
                                        USBD_AUDIO_ItfTypeDef *fops);
void  USBD_AUDIO_Sync (USBD_HandleTypeDef *pdev, AUDIO_OffsetTypeDef offset);

#ifdef __cplusplus
}
#endif

#endif  /* __USB_AUDIO_H */
