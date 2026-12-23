# Third-Party License Texts

Full texts of the third-party licenses referenced by `../THIRD_PARTY_NOTICES.md`.

| File | License | Components |
| --- | --- | --- |
| `SLA0044.txt` | ST Ultimate Liberty License SLA0044 (Rev5) | `drivers/usb/`, parts of `drivers/STM32F4xx_HAL_Driver/`, `drivers/CMSIS/Device/`, ST template-derived `src/` files |
| `BSD-3-Clause.txt` | BSD 3-Clause | Parts of `drivers/STM32F4xx_HAL_Driver/`, `src/` ST template files, `hidapi` (BSD-3-Clause option) |
| `Apache-2.0.txt` | Apache License 2.0 | `drivers/CMSIS/Include/` (Arm CMSIS) |
| `PSF-LICENSE.txt` | Python Software Foundation License | Python 3 runtime bundled in Windows builds |
| `PyInstaller-COPYING.txt` | GPL-2.0-or-later with Bootloader Exception | PyInstaller bootloader in Windows builds (exe packaging only) |

Notes:
- Some ST HAL/CMSIS device files state that they are licensed under the `LICENSE` file
  in the root directory of their software component and are provided "AS-IS" if no
  LICENSE file accompanies them; their original file headers are preserved verbatim.
- `hidapi` is tri-licensed (BSD-3-Clause OR GPL-3.0 OR MIT); this repository relies on
  the BSD-3-Clause option.
- Microsoft Win32 API / Windows SDK is a system component provided by Windows.
