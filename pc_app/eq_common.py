# Copyright (c) 2026 SURA_
# SPDX-License-Identifier: GPL-3.0-or-later
# AI-generated code, reviewed and maintained by SURA_.

"""Shared EQ coefficient math and HID protocol for the F446 USB Sound Card.

Band layout (10 bands, RBJ peaking EQ), center frequencies:
    31, 62, 125, 250, 500, 1k, 2k, 4k, 8k, 16k Hz
Q is fixed at 1.0 (each band ~1 octave wide). Gain is adjustable -12..+12 dB.

One-way HID protocol (host -> device only, 64-byte reports, VID=0x6666 PID=0x1234 interface=2):
  Coefficient report:
    byte 0    : 0x10 + report_index (0..6)
    byte 1    : sequence (any)
    bytes 2.. : 8 x float32 little-endian (global coeff array, 50 floats total)
  APPLY:
    byte 0    : 0x90
    byte 1    : sequence
Coefficients are computed at a fixed 96000 Hz (the device's hardware rate).
"""
import math
import struct

VID = 0x6666
PID = 0x1234
REPORT_SIZE = 64
NUM_BANDS = 10
FLOATS_PER_REPORT = 8
NUM_REPORTS = 7  # ceil(50 / 8)
CMD_BASE = 0x10
CMD_APPLY = 0x90
CMD_DISABLE = 0x91  # bypass EQ on the device (coefficients are kept)
CMD_GAIN = 0x92     # set signal gain: 0=0dB, 1=-3dB, 2=+3dB
REPORT_ID_OUT = 0x02
SAMPLE_RATE = 96000  # device hardware rate (fixed)

BAND_FREQS = [31, 62, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]
BAND_Q = 1.0
GAIN_MIN = -12.0
GAIN_MAX = 12.0


def peaking_coeffs(sample_rate, freq, q, gain_db):
    """RBJ Audio EQ Cookbook peaking EQ -> (b0,b1,b2,a1,a2), a0 normalized to 1."""
    w0 = 2.0 * math.pi * freq / sample_rate
    cos_w0 = math.cos(w0)
    sin_w0 = math.sin(w0)
    alpha = sin_w0 / (2.0 * q)
    A = 10.0 ** (gain_db / 40.0)

    b0 = 1.0 + alpha * A
    b1 = -2.0 * cos_w0
    b2 = 1.0 - alpha * A
    a0 = 1.0 + alpha / A
    a1 = -2.0 * cos_w0
    a2 = 1.0 - alpha / A
    return (b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0)


def gains_to_coeffs(gains_db, sample_rate=96000):
    """Return flat list of 50 floats (10 bands x 5 coeffs)."""
    out = []
    for f, g in zip(BAND_FREQS, gains_db):
        out.extend(peaking_coeffs(sample_rate, f, BAND_Q, g))
    return out


def build_reports(coeffs, seq=0):
    """Build list of 64-byte HID output reports (byte0 = Report ID 0x02)."""
    reports = []
    for r in range(NUM_REPORTS):
        buf = bytearray(REPORT_SIZE)
        buf[0] = REPORT_ID_OUT
        buf[1] = CMD_BASE + r
        buf[2] = seq & 0xFF
        for i in range(FLOATS_PER_REPORT):
            idx = r * FLOATS_PER_REPORT + i
            off = 3 + i * 4
            if idx < len(coeffs):
                struct.pack_into('<f', buf, off, coeffs[idx])
            else:
                struct.pack_into('<f', buf, off, 0.0)
        reports.append(bytes(buf))
    apply_buf = bytearray(REPORT_SIZE)
    apply_buf[0] = REPORT_ID_OUT
    apply_buf[1] = CMD_APPLY
    apply_buf[2] = seq & 0xFF
    reports.append(bytes(apply_buf))
    return reports


def build_disable_report(seq=0):
    """Build the 64-byte HID report that bypasses EQ on the device."""
    buf = bytearray(REPORT_SIZE)
    buf[0] = REPORT_ID_OUT
    buf[1] = CMD_DISABLE
    buf[2] = seq & 0xFF
    return bytes(buf)


def build_gain_report(mode, seq=0):
    """Build the 64-byte HID report that sets signal gain.
    mode: 0 = 0dB (normal), 1 = -3dB (low), 2 = +3dB (high).
    Layout: byte0=ReportID, byte1=CMD_GAIN, byte2=seq, byte3=mode.
    Note: on the device EQ_ReceiveReport shifts past the Report ID, so the
    command lands at data[0] and the mode must be at data[2] -> report byte 3.
    """
    mode = max(0, min(2, int(mode)))
    buf = bytearray(REPORT_SIZE)
    buf[0] = REPORT_ID_OUT
    buf[1] = CMD_GAIN
    buf[2] = seq & 0xFF
    buf[3] = mode & 0xFF
    return bytes(buf)
