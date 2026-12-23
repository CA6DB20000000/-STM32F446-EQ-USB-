# Copyright (c) 2026 SURA_
# SPDX-License-Identifier: GPL-3.0-or-later
# AI-generated code, reviewed and maintained by SURA_.

"""End-to-end HID send-only test for the F446 EQ."""
import sys
import time
import hid
from eq_common import VID, PID, REPORT_SIZE, SAMPLE_RATE, build_reports, gains_to_coeffs


def main():
    devs = hid.enumerate(VID, PID)
    if not devs:
        print("ERROR: EQ HID device not found")
        sys.exit(1)
    path = next((d['path'] for d in devs if d.get('interface_number') == 2), devs[0]['path'])
    d = hid.device()
    d.open_path(path)
    print("Opened:", d.get_product_string())

    # Build a moderate EQ curve: gentle bass boost + treble boost
    gains = [4.0, 3.0, 2.0, 0.0, 0.0, 0.0, 1.0, 2.0, 3.0, 4.0]
    coeffs = gains_to_coeffs(gains, SAMPLE_RATE)
    reports = build_reports(coeffs, seq=1)

    print("Sending %d reports (%d bytes each) at %d Hz..." % (
        len(reports), REPORT_SIZE, SAMPLE_RATE))
    for i, r in enumerate(reports):
        n = d.write(bytearray(r))
        print("  report %d: cmd=0x%02X wrote=%d" % (i, r[1], n))
        time.sleep(0.02)

    d.close()
    print("Done.")


if __name__ == '__main__':
    main()
