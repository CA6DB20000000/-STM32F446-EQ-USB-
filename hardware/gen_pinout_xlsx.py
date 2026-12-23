# -*- coding: utf-8 -*-
# Copyright (c) 2026 SURA_
# SPDX-License-Identifier: GPL-3.0-or-later
# AI-generated code, reviewed and maintained by SURA_.

"""生成 STM32F446RET6 (LQFP64) 全部引脚功能表 xlsx。
引脚号与功能依据 LCSC C69336 / 嘉立创EDA 器件页交叉核对，与项目 pin_map 一致。
"""
from openpyxl import Workbook
from openpyxl.styles import Font, PatternFill, Alignment, Border, Side
from openpyxl.utils import get_column_letter

OUT = "STM32F446RET6_pinout.xlsx"

# (引脚号, 引脚名, 类别, 主要功能/复用功能, 本工程用途, 备注)
PINS = [
    (1,  "VBAT",          "电源", "备份域电源（RTC/备份寄存器）；无电池时需接 +3V3", "接 +3V3", "不可悬空"),
    (2,  "PC13",          "GPIO", "GPIO / RTC_TAMPER1 / RTC_OUT / WKUP2", "板载 LED（低有效）", "LED_STATUS"),
    (3,  "PC14-OSC32_IN", "时钟", "LSE 晶振输入 / GPIO", "未使用", "本设计用有源 8MHz HSE，LSE 不用"),
    (4,  "PC15-OSC32_OUT","时钟", "LSE 晶振输出 / GPIO", "未使用", "同上"),
    (5,  "PH0-OSC_IN",    "时钟", "HSE 输入 / GPIO", "有源晶振 OUT → 此脚", "8MHz 有源晶振"),
    (6,  "PH1-OSC_OUT",   "时钟", "HSE 输出 / GPIO", "NC（有源晶振方案）", "无源晶振时才接"),
    (7,  "NRST",          "复位", "系统复位（低有效）", "10k 上拉 + 100nF + 按键到 GND", "SW1 复位键"),
    (8,  "PC0",            "GPIO", "GPIO / SAI1_MCLK_B / OTG_HS_ULPI_STP / FMC_SDNWE / ADC123_IN10", "未使用", ""),
    (9,  "PC1",            "GPIO", "GPIO / SPI3_MOSI-I2S3_SD / SAI1_SD_A / SPI2_MOSI-I2S2_SD / ADC123_IN11", "未使用", ""),
    (10, "PC2",            "GPIO", "GPIO / SPI2_MISO / OTG_HS_ULPI_DIR / FMC_SDNE0 / ADC123_IN12", "未使用", ""),
    (11, "PC3",            "GPIO", "GPIO / SPI2_MOSI-I2S2_SD / OTG_HS_ULPI_NXT / FMC_SDCKE0 / ADC123_IN13", "未使用", ""),
    (12, "VSSA/VREF-",    "电源", "模拟地 / ADC 参考负端", "接 GND", "与 VDDA 就近去耦"),
    (13, "VDDA/VREF+",    "电源", "模拟电源 / ADC 参考正端", "接 +3V3", "F446 无独立 VREF+ 脚"),
    (14, "PA0",            "GPIO", "GPIO / TIM2_CH1-ETR / TIM5_CH1 / TIM8_ETR / USART2_CTS / UART4_TX / ADC123_IN0 / WKUP1", "用户按键（内部上拉 / EXTI0 双边沿）", "短按<1s 切增益 0→-3→+3dB"),
    (15, "PA1",            "GPIO", "GPIO / TIM2_CH2 / TIM5_CH2 / USART2_RTS / UART4_RX / QSPI_BK1_IO3 / SAI2_MCLK_B / ADC123_IN1", "未使用", ""),
    (16, "PA2",            "GPIO", "GPIO / TIM2_CH3 / TIM5_CH3 / TIM9_CH1 / USART2_TX / SAI2_SCK_B / ADC123_IN2", "未使用", ""),
    (17, "PA3",            "GPIO", "GPIO / TIM2_CH4 / TIM5_CH4 / TIM9_CH2 / SAI1_FS_A / USART2_RX / OTG_HS_ULPI_D0 / ADC123_IN3", "未使用", ""),
    (18, "VSS",            "电源", "数字地", "接 GND", ""),
    (19, "VDD",            "电源", "数字电源", "接 +3V3", ""),
    (20, "PA4",            "GPIO", "GPIO / SPI1_NSS-I2S1_WS / SPI3_NSS-I2S3_WS / USART2_CK / OTG_HS_SOF / DCMI_HSYNC / DAC_OUT1 / ADC12_IN4", "未使用", ""),
    (21, "PA5",            "GPIO", "GPIO / TIM2_CH1-ETR / TIM8_CH1N / SPI1_SCK-I2S1_CK / OTG_HS_ULPI_CK / DAC_OUT2 / ADC12_IN5", "未使用", ""),
    (22, "PA6",            "GPIO", "GPIO / TIM1_BKIN / TIM3_CH1 / TIM8_BKIN / SPI1_MISO / I2S2_MCK / TIM13_CH1 / DCMI_PIXCLK / ADC12_IN6", "未使用", ""),
    (23, "PA7",            "GPIO", "GPIO / TIM1_CH1N / TIM3_CH2 / TIM8_CH1N / SPI1_MOSI-I2S1_SD / TIM14_CH1 / FMC_SDNWE / ADC12_IN7", "未使用", ""),
    (24, "PC4",            "GPIO", "GPIO / I2S1_MCK / SPDIFRX_IN2 / FMC_SDNE0 / ADC12_IN4", "未使用", ""),
    (25, "PC5",            "GPIO", "GPIO / USART3_RX / SPDIFRX_IN3 / FMC_SDCKE0 / ADC12_IN5", "未使用", ""),
    (26, "PB0",            "GPIO", "GPIO / TIM1_CH2N / TIM3_CH3 / TIM8_CH2N / SPI3_MOSI-I2S3_SD / UART4_CTS / OTG_HS_ULPI_D1 / SDIO_D1 / ADC12_IN8", "未使用", ""),
    (27, "PB1",            "GPIO", "GPIO / TIM1_CH3N / TIM3_CH4 / TIM8_CH3N / OTG_HS_ULPI_D2 / SDIO_D2 / ADC12_IN9", "未使用", ""),
    (28, "PB2",            "GPIO", "GPIO / TIM2_CH4 / SAI1_SD_A / SPI3_MOSI-I2S3_SD / QSPI_CLK / OTG_HS_ULPI_D4 / SDIO_CK / BOOT1", "未使用", ""),
    (29, "PB10",           "GPIO", "GPIO / TIM2_CH3 / I2C2_SCL / SPI2_SCK-I2S2_CK / SAI1_SCK_A / USART3_TX / OTG_HS_ULPI_D3", "未使用", ""),
    (30, "VCAP_1",         "电源", "内置稳压器滤波电容，外接 2.2µF 到 GND", "C5 2.2µF → GND", "漏接芯片不启动"),
    (31, "VSS",            "电源", "数字地", "接 GND", ""),
    (32, "VDD",            "电源", "数字电源", "接 +3V3", ""),
    (33, "PB12",           "GPIO", "GPIO / TIM1_BKIN / I2C2_SMBA / SPI2_NSS-I2S2_WS / SAI1_SCK_B / USART3_CK / CAN2_RX / OTG_HS_ULPI_D5 / OTG_HS_ID", "I2S2_WS（LRCK）", "AF5 / GPIO_AF5_SPI2"),
    (34, "PB13",           "GPIO", "GPIO / TIM1_CH1N / SPI2_SCK-I2S2_CK / USART3_CTS / CAN2_TX / OTG_HS_ULPI_D6", "I2S2_CK（BCLK）", "AF5 / GPIO_AF5_SPI2"),
    (35, "PB14",           "GPIO", "GPIO / TIM1_CH2N / TIM8_CH2N / SPI2_MISO / USART3_RTS / TIM12_CH1 / OTG_HS_DM", "未使用", ""),
    (36, "PB15",           "GPIO", "GPIO / RTC_REFIN / TIM1_CH3N / TIM8_CH3N / SPI2_MOSI-I2S2_SD / TIM12_CH2 / OTG_HS_DP", "I2S2_SD（DATA）", "AF5 / GPIO_AF5_SPI2"),
    (37, "PC6",            "GPIO", "GPIO / TIM3_CH1 / TIM8_CH1 / FMPI2C1_SCL / I2S2_MCK / USART6_TX / SDIO_D6 / DCMI_D0", "I2S2_MCK（256Fs）", "AF5 / GPIO_AF5_SPI2"),
    (38, "PC7",            "GPIO", "GPIO / TIM3_CH2 / TIM8_CH2 / FMPI2C1_SDA / SPI2_SCK-I2S2_CK / I2S3_MCK / SPDIFRX_IN1 / USART6_RX / SDIO_D7 / DCMI_D1", "未使用", "可作 I2S3_MCK 备选"),
    (39, "PC8",            "GPIO", "GPIO / TRACED0 / TIM3_CH3 / TIM8_CH3 / UART5_RTS / USART6_CK / SDIO_D0 / DCMI_D2", "未使用", ""),
    (40, "PC9",            "GPIO", "GPIO / MCO2 / TIM3_CH4 / TIM8_CH4 / I2C3_SDA / I2S_CKIN / UART5_CTS / QSPI_BK1_IO0 / SDIO_D1 / DCMI_D3", "未使用", "外灌时钟备选脚（I2S_CKIN）"),
    (41, "PA8",            "GPIO", "GPIO / MCO1 / TIM1_CH1 / I2C3_SCL / USART1_CK / OTG_FS_SOF", "未使用", ""),
    (42, "PA9",            "GPIO", "GPIO / TIM1_CH2 / I2C3_SMBA / SPI2_SCK-I2S2_CK / SAI1_SD_B / USART1_TX / DCMI_D0", "未使用", ""),
    (43, "PA10",           "GPIO", "GPIO / TIM1_CH3 / USART1_RX / OTG_FS_ID / DCMI_D1", "未使用", ""),
    (44, "PA11",           "GPIO", "GPIO / TIM1_CH4 / USART1_CTS / CAN1_RX / OTG_FS_DM", "USB FS DM（D-）", "AF10 / GPIO_AF10_OTG_FS"),
    (45, "PA12",           "GPIO", "GPIO / TIM1_ETR / USART1_RTS / SAI2_FS_B / CAN1_TX / OTG_FS_DP", "USB FS DP（D+）", "AF10 / GPIO_AF10_OTG_FS"),
    (46, "PA13",           "调试", "JTMS / SWDIO（默认调试脚）", "SWD 调试数据", "SWD 占用，勿作普通 GPIO"),
    (47, "VSS",            "电源", "数字地", "接 GND", ""),
    (48, "VDD",            "电源", "数字电源", "接 +3V3", ""),
    (49, "PA14",           "调试", "JTCK / SWCLK（默认调试脚）", "SWD 调试时钟", "SWD 占用，勿作普通 GPIO"),
    (50, "PA15",           "GPIO", "GPIO / JTDI / TIM2_CH1-ETR / HDMI_CEC / SPI1_NSS-I2S1_WS / SPI3_NSS-I2S3_WS / UART4_RTS", "未使用", "JTAG 关闭后可作 GPIO"),
    (51, "PC10",           "GPIO", "GPIO / SPI3_SCK-I2S3_CK / USART3_TX / UART4_TX / QSPI_BK1_IO1 / SDIO_D2 / DCMI_D8", "未使用", ""),
    (52, "PC11",           "GPIO", "GPIO / SPI3_MISO / USART3_RX / UART4_RX / QSPI_BK2_NCS / SDIO_D3 / DCMI_D4", "未使用", ""),
    (53, "PC12",           "GPIO", "GPIO / I2C2_SDA / SPI3_MOSI-I2S3_SD / USART3_CK / UART5_TX / SDIO_CK / DCMI_D5", "未使用", ""),
    (54, "PD2",            "GPIO", "GPIO / TIM3_ETR / UART5_RX / SDIO_CMD / DCMI_D11", "未使用", ""),
    (55, "PB3",            "GPIO", "GPIO / JTDO / TRACESWO / TIM2_CH2 / I2C2_SDA / SPI1_SCK-I2S1_CK / SPI3_SCK-I2S3_CK", "未使用", "JTAG 关闭后可作 GPIO"),
    (56, "PB4",            "GPIO", "GPIO / NJTRST / TIM3_CH1 / I2C3_SDA / SPI1_MISO / SPI3_MISO / SPI2_NSS-I2S2_WS", "未使用", "JTAG 关闭后可作 GPIO"),
    (57, "PB5",            "GPIO", "GPIO / TIM3_CH2 / I2C1_SMBA / SPI1_MOSI-I2S1_SD / SPI3_MOSI-I2S3_SD / CAN2_RX / OTG_HS_ULPI_D7 / FMC_SDCKE1 / DCMI_D10", "未使用", ""),
    (58, "PB6",            "GPIO", "GPIO / TIM4_CH1 / HDMI_CEC / I2C1_SCL / USART1_TX / CAN2_TX / QSPI_BK1_NCS / FMC_SDNE1 / DCMI_D5", "OLED SCL（软件 I2C）", "GPIO 推挽 + BSRR 翻转，4.7k 上拉"),
    (59, "PB7",            "GPIO", "GPIO / TIM4_CH2 / I2C1_SDA / USART1_RX / SPDIFRX_IN0 / FMC_NL / DCMI_VSYNC", "OLED SDA（软件 I2C）", "GPIO 推挽 + BSRR 翻转，4.7k 上拉"),
    (60, "BOOT0",          "复位", "启动模式选择（高=系统存储器/SRAM，低=Flash）", "10k 下拉到 GND", "从 Flash 启动"),
    (61, "PB8",            "GPIO", "GPIO / TIM2_CH1-ETR / TIM4_CH3 / TIM10_CH1 / I2C1_SCL / CAN1_RX / SDIO_D4 / DCMI_D6", "DAC MUTE（AUDIO_MUTE）", "低电平静音（PCM5102A）"),
    (62, "PB9",            "GPIO", "GPIO / TIM2_CH2 / TIM4_CH4 / TIM11_CH1 / I2C1_SDA / SPI2_NSS-I2S2_WS / SAI1_FS_B / CAN1_TX / SDIO_D5 / DCMI_D7", "未使用", ""),
    (63, "VSS",            "电源", "数字地", "接 GND", ""),
    (64, "VDD",            "电源", "数字电源", "接 +3V3", ""),
]

HEADERS = ["引脚号", "引脚名称", "类别", "主要功能 / 复用功能", "本工程用途", "备注"]

wb = Workbook()
ws = wb.active
ws.title = "全部引脚"

thin = Side(style="thin", color="D0D7DE")
border = Border(left=thin, right=thin, top=thin, bottom=thin)
head_fill = PatternFill("solid", fgColor="1F4E79")
head_font = Font(bold=True, color="FFFFFF", size=11)
cat_fill = {
    "电源": PatternFill("solid", fgColor="FCE4E4"),
    "时钟": PatternFill("solid", fgColor="FFF2CC"),
    "复位": PatternFill("solid", fgColor="FBE5D6"),
    "调试": PatternFill("solid", fgColor="E4DFEC"),
    "GPIO": PatternFill("solid", fgColor="FFFFFF"),
}
use_fill = PatternFill("solid", fgColor="E2EFDA")

ws.append(HEADERS)
for c in ws[1]:
    c.fill = head_fill
    c.font = head_font
    c.alignment = Alignment(horizontal="center", vertical="center")
    c.border = border

for row in PINS:
    pin, name, cat, func, use, note = row
    ws.append(list(row))
    r = ws.max_row
    ws.cell(r, 3).fill = cat_fill.get(cat, cat_fill["GPIO"])
    if use and use != "未使用":
        ws.cell(r, 5).fill = use_fill
        ws.cell(r, 5).font = Font(bold=True, color="375623")
    for c in ws[r]:
        c.border = border
        c.alignment = Alignment(vertical="center", wrap_text=True)
    ws.cell(r, 1).alignment = Alignment(horizontal="center", vertical="center")
    ws.cell(r, 2).alignment = Alignment(horizontal="center", vertical="center")
    ws.cell(r, 3).alignment = Alignment(horizontal="center", vertical="center")

widths = [8, 16, 8, 88, 34, 30]
for i, w in enumerate(widths, 1):
    ws.column_dimensions[get_column_letter(i)].width = w
ws.freeze_panes = "A2"
ws.auto_filter.ref = f"A1:F{ws.max_row}"
ws.row_dimensions[1].height = 24

# ---- 第二个 sheet：本工程已用引脚速查 ----
ws2 = wb.create_sheet("本工程已用引脚")
ws2.append(["引脚号", "引脚名称", "信号/功能", "复用模式", "说明"])
for c in ws2[1]:
    c.fill = head_fill
    c.font = head_font
    c.alignment = Alignment(horizontal="center", vertical="center")
    c.border = border

used = [p for p in PINS if p[4] and p[4] != "未使用"]
for pin, name, cat, func, use, note in used:
    mode = ""
    if "USB FS" in use:
        mode = "AF10 OTG_FS"
    elif "I2S2" in use:
        mode = "AF5 SPI2"
    elif "OLED" in use:
        mode = "GPIO 推挽"
    elif "SWD" in use:
        mode = "默认调试"
    elif "按键" in use:
        mode = "EXTI0 双边沿"
    elif "MUTE" in use:
        mode = "GPIO 输出"
    elif "LED" in use:
        mode = "GPIO 输出"
    elif "晶振" in use:
        mode = "RCC OSC_IN"
    elif "复位" in use:
        mode = "NRST"
    elif "启动" in use:
        mode = "BOOT0"
    elif "电容" in use or "接 +3V3" in use or "接 GND" in use:
        mode = "电源"
    ws2.append([pin, name, use, mode, note])
    r = ws2.max_row
    for c in ws2[r]:
        c.border = border
        c.alignment = Alignment(vertical="center", wrap_text=True)

for i, w in enumerate([8, 16, 38, 18, 40], 1):
    ws2.column_dimensions[get_column_letter(i)].width = w
ws2.freeze_panes = "A2"
ws2.auto_filter.ref = f"A1:E{ws2.max_row}"
ws2.row_dimensions[1].height = 24

# ---- 第三个 sheet：说明 ----
ws3 = wb.create_sheet("说明")
notes = [
    ["项目", "内容"],
    ["芯片", "STM32F446RET6（LQFP64，512KB Flash，128KB RAM）"],
    ["数据来源", "LCSC C69336 / 嘉立创EDA 器件页引脚定义，两处交叉核对一致"],
    ["核对记录", "与 hardware/pin_map_f407_to_f446.csv 的 F446 脚号逐项一致"],
    ["类别配色", "红=电源地，黄=时钟，橙=复位启动，紫=调试，白=普通GPIO"],
    ["绿色高亮", "「本工程用途」列绿色底色 = 当前工程实际使用的引脚"],
    ["关键提醒 1", "VCAP_1(pin30) 必须外接 2.2µF 到 GND，漏接芯片不启动（F407 无此脚）"],
    ["关键提醒 2", "F446 无独立 VREF+ 脚，VDDA/VREF+ 合并为 pin13"],
    ["关键提醒 3", "PA13/PA14 默认被 SWD 占用，PA15/PB3/PB4 需关闭 JTAG 才能作 GPIO"],
    ["关键提醒 4", "512KB Flash 无 sector 11，参数保存地址应从 0x080E0000 改为 0x08060000 / sector 7"],
]
for row in notes:
    ws3.append(row)
for c in ws3[1]:
    c.fill = head_fill
    c.font = head_font
    c.alignment = Alignment(horizontal="center")
    c.border = border
for r in range(2, ws3.max_row + 1):
    for c in ws3[r]:
        c.border = border
        c.alignment = Alignment(vertical="center", wrap_text=True)
ws3.column_dimensions["A"].width = 16
ws3.column_dimensions["B"].width = 92

assert len(PINS) == 64, "引脚数不是 64"
assert [p[0] for p in PINS] == list(range(1, 65)), "引脚号不连续"

# ==================== 功能拆分表 ====================
import re
import colorsys

CAT_ORDER = [
    "电源地", "复位启动", "时钟", "调试", "GPIO", "TIM", "SPI", "I2S", "I2C",
    "USART/UART", "USB", "CAN", "SDIO", "FMC/QSPI", "DCMI", "SAI", "SPDIF",
    "ADC/DAC", "RTC", "其他",
]
CAT_RULES = [
    ("电源地", ["VBAT", "VDD", "VSS", "VDDA", "VSSA", "VCAP", "VREF", "备份域电源", "内置稳压器", "数字电源", "数字地", "模拟电源", "模拟地"]),
    ("复位启动", ["NRST", "BOOT0", "BOOT1", "复位", "启动模式"]),
    ("时钟", ["OSC_IN", "OSC_OUT", "OSC32", "LSE", "HSE", "MCO", "晶振"]),
    ("调试", ["SWDIO", "SWCLK", "JTMS", "JTCK", "JTDI", "JTDO", "TRACESWO", "NJTRST", "TRACED", "TRACE"]),
    ("USB", ["USB", "OTG_FS", "OTG_HS"]),
    ("I2S", ["I2S"]),
    ("I2C", ["I2C"]),
    ("SPI", ["SPI"]),
    ("SAI", ["SAI"]),
    ("SPDIF", ["SPDIF"]),
    ("CAN", ["CAN"]),
    ("SDIO", ["SDIO", "SDMMC"]),
    ("FMC/QSPI", ["FMC", "QSPI", "QUADSPI"]),
    ("DCMI", ["DCMI"]),
    ("ADC/DAC", ["ADC", "DAC"]),
    ("TIM", ["TIM"]),
    ("USART/UART", ["USART", "UART"]),
    ("RTC", ["RTC", "WKUP", "TAMPER"]),
    ("GPIO", ["GPIO"]),
]


def classify(fn):
    f = fn.upper()
    for cat, kws in CAT_RULES:
        if any(kw in f for kw in kws):
            return cat
    return "其他"


def split_funcs(s):
    return [p.strip() for p in re.split(r"\s+/\s+", s) if p.strip()]


expanded = []
for pin, name, cat, funcstr, use, note in PINS:
    for fn in split_funcs(funcstr):
        expanded.append((pin, name, cat, fn, classify(fn), use, note))

func_names = sorted(set(e[3] for e in expanded),
                    key=lambda fn: (CAT_ORDER.index(classify(fn)), fn))
cat_hue = {c: (i / len(CAT_ORDER)) for i, c in enumerate(CAT_ORDER)}
color_of = {}
cat_color = {}
for i, fn in enumerate(func_names):
    c = classify(fn)
    idx_in_cat = sum(1 for x in func_names[:i + 1] if classify(x) == c) - 1
    # 大类定色相；类内用线性编号映射 10亮度 × 4饱和度 × 3色相微调 = 120 唯一组合
    hue = (cat_hue[c] + ((idx_in_cat // 40 % 3) - 1) * 0.018) % 1.0
    light = 0.92 - (idx_in_cat % 10) * 0.018
    sat = 0.35 + (idx_in_cat // 10 % 4) * 0.06
    r, g, b = colorsys.hls_to_rgb(hue, light, sat)
    color_of[fn] = "%02X%02X%02X" % (int(r * 255 + 0.5), int(g * 255 + 0.5), int(b * 255 + 0.5))
    cat_color.setdefault(c, color_of[fn])

MAX_FUNCS = max(len(split_funcs(p[3])) for p in PINS)

ws4 = wb.create_sheet("功能对照", 0)
header4 = ["引脚号", "引脚名称", "引脚类别"] + [f"复用功能 {i}" for i in range(1, MAX_FUNCS + 1)] + ["本工程用途", "备注"]
ws4.append(header4)
for c in ws4[1]:
    c.fill = head_fill
    c.font = head_font
    c.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
    c.border = border

use_col = 3 + MAX_FUNCS + 1
note_col = use_col + 1
for pin, name, cat, funcstr, use, note in PINS:
    funcs = split_funcs(funcstr)
    row = [pin, name, cat] + funcs + [""] * (MAX_FUNCS - len(funcs)) + [use, note]
    ws4.append(row)
    r = ws4.max_row
    for i, fn in enumerate(funcs):
        cell = ws4.cell(r, 4 + i)
        cell.fill = PatternFill("solid", fgColor=color_of[fn])
        cell.font = Font(bold=True)
    ws4.cell(r, 3).fill = PatternFill("solid", fgColor=cat_color[classify(funcs[0])]) if funcs else PatternFill()
    if use and use != "未使用":
        ws4.cell(r, use_col).fill = use_fill
        ws4.cell(r, use_col).font = Font(bold=True, color="375623")
    for c in ws4[r]:
        c.border = border
        c.alignment = Alignment(vertical="center", wrap_text=True, horizontal="center")
    ws4.cell(r, use_col).alignment = Alignment(vertical="center", wrap_text=True)
    ws4.cell(r, note_col).alignment = Alignment(vertical="center", wrap_text=True)

widths4 = [8, 16, 10] + [22] * MAX_FUNCS + [32, 26]
for i, w in enumerate(widths4, 1):
    ws4.column_dimensions[get_column_letter(i)].width = w
ws4.freeze_panes = "D2"
ws4.auto_filter.ref = f"A1:{get_column_letter(note_col)}{ws4.max_row}"
ws4.row_dimensions[1].height = 30

ws5 = wb.create_sheet("功能配色图例")
ws5.append(["复用功能", "功能大类", "背景色块"])
for c in ws5[1]:
    c.fill = head_fill
    c.font = head_font
    c.alignment = Alignment(horizontal="center")
    c.border = border
for fn in func_names:
    ws5.append([fn, classify(fn), ""])
    r = ws5.max_row
    ws5.cell(r, 3).fill = PatternFill("solid", fgColor=color_of[fn])
    for c in ws5[r]:
        c.border = border
for i, w in enumerate([36, 16, 14], 1):
    ws5.column_dimensions[get_column_letter(i)].width = w
ws5.freeze_panes = "A2"
ws5.auto_filter.ref = f"A1:C{ws5.max_row}"

ws3.append([])
ws3.append(["功能对照表", "首个 sheet：一个引脚一行，复用功能横向排列（最多 10 列）；相同功能固定相同背景色，同类功能色相相近，便于横向对比同一引脚的全部复用能力与按颜色定位。"])
for c in ws3[ws3.max_row]:
    c.border = border
    c.alignment = Alignment(vertical="center", wrap_text=True)

wb.save(OUT)
print("saved:", OUT)
print("全部引脚:", len(PINS), "本工程已用:", len(used))
print("功能拆分行数:", len(expanded), "唯一功能数:", len(func_names))
print("sheets:", wb.sheetnames)
