# F446 USB Sound Card with 10-Band EQ

基于 STM32F446RET6 的 USB 声卡（24-bit / 44.1–96 kHz，I2S DAC），板载 10 段参数均衡器、OLED 实时显示与 Windows 上位机控制面板。

A USB Audio Class 1.0 sound card built on STM32F446RET6 with a 10-band parametric EQ, OLED display, and a Windows control panel.


##立创开源地址：
https://oshwhub.com/e2a499816dd489/project_ntqviivg?jspm=hub.cg.nr.gc&jlc_vid=RVAMVAZeEgNcAQVTQwULAVFfE1VfXlZXRFdYUAYCFQcxVlNfQFhXUVxQQFBWVjsOAxUeFF5JWA4dDxMOAgNABAsLWARcBlBfTllfUQACQ1lXSBQUGAsLBBA5GRUfEQ0PAQZBAgAPAz4GExAWBFtBSAsVHxYGEgZIFA4DWA4LSgkbBUoEEAI%3D

包含旧版工程，原理图，PCB制版文件。

## 功能 / Features

- **USB Audio**：Audio Class 1.0 异步传输，44.1 / 48 / 96 kHz，24-bit 立体声；VID/PID `0x6666 / 0x1234`
- **10 段 EQ**：RBJ peaking，中心频率 31 / 62 / 125 / 250 / 500 / 1k / 2k / 4k / 8k / 16k Hz，Q=1.0，±12 dB；系数在 PC 端计算，MCU 端仅做 DF2T 乘加，参数掉电保存于 Flash sector 7
- **OLED**：SSD1306 128×64，软件 bit-bang I2C（PB6=SCL, PB7=SDA），四种视图（波形 / 电平计 / 10 段频谱 / XY 矢量），显示模式掉电记忆
- **按键**：PA0 短按切换信号增益（无 / −3 dB / +3 dB），双击循环显示视图；板载 PC13 LED 作缓冲欠载预警
- **上位机（v1.1）**：Edge 独立应用窗口 + 本地 HTTP 服务（`127.0.0.1:8765`），内置/自定义预设仅载入预览，点击「应用到设备」才通过 USB HID 下发

## 目录结构 / Layout

```
src/                      应用入口与 ST 模板衍生文件
drivers/BSP/              自研板级驱动：EQ、I2S、按键/LED、SSD1306
drivers/CMSIS/            Arm CMSIS 与 ST 设备头文件
drivers/STM32F4xx_HAL_Driver/  ST HAL 驱动
drivers/usb/              ST USB Device Core / Audio Class
hardware/                 原理图（SVG/PNG）、引脚表与生成脚本
pc_app/                   Windows 上位机 v1.1 源码与打包配置
third_party_licenses/     第三方许可原文
LICENSE / COPYING         本项目许可声明与 GNU GPL-3.0 全文
THIRD_PARTY_NOTICES.md    第三方许可名称清单
```

## 固件编译与烧录 / Firmware Build

依赖 GNU Arm Embedded Toolchain（`arm-none-eabi-gcc`）、`make` 与 [stlink](https://github.com/stlink-org/stlink)（`st-flash`）。

```bash
make all          # 生成 build/usb_audio_i2s.{elf,hex,bin}
make flash        # 通过 ST-Link 烧录
make clean
```

默认从 `PATH` 查找工具链；如需指定 STM32CubeIDE 内置工具链：

```bash
make TOOLCHAIN=/path/to/stm32cubeide/.../tools/bin all
```

默认 DAC 目标为 `DAC_UDA1334ATS`，可在 `Makefile` 中切换为 `DAC_PCM5102A`。

## 上位机 / Control Panel

- **源码运行**：安装 Python 3 与 `hidapi`（`pip install hidapi`），在 `pc_app/` 下执行 `python eq_app.py`；或用 `启动均衡器.bat`（需配套 `python/` 运行时目录）
- **打包 exe**：在 `pc_app/` 下执行 `pyinstaller packaging/F446_EQ_Control_Panel_v1.1.0.0.spec`（依赖 PyInstaller，使用系统 Edge 打开独立应用窗口）
- **HID 协议**：见 `pc_app/eq_common.py`（Report ID 2，7 包系数 + APPLY `0x90` / DISABLE / GAIN）

## 已知限制 / Known Limitations

- HID IN 状态回传已禁用，PC 端无法读回 EQ/增益/显示状态（为避免未轮询 IN 端点导致 OLED 卡屏）
- 每次 EQ 下发或增益切换会立即擦写 128 KB Flash sector 7，瞬间 OLED 刷新顿挫约 110 ms
- 暂停播放时板载 LED 可能出现高频闪烁

## 许可 / License

本项目自研代码采用 **GPL-3.0-or-later**，版权 `Copyright (c) 2026 SURA_`，代码为 AI 生成（详见 `LICENSE`；GNU GPL-3.0 官方全文见 `COPYING`）。

第三方组件（ST HAL/USB/CMSIS、Arm CMSIS、Python、PyInstaller、hidapi 等）不受本项目许可约束，许可名称见 `THIRD_PARTY_NOTICES.md`，原文见 `third_party_licenses/`。其中 ST SLA0044 含「仅限在 ST 微控制器上使用」的限制条款，因此第三方文件保持原版权头与独立许可，不对其施加 GPL 义务。
