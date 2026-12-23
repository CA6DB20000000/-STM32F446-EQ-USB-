# -*- coding: utf-8 -*-
# Copyright (c) 2026 SURA_
# SPDX-License-Identifier: GPL-3.0-or-later
# AI-generated code, reviewed and maintained by SURA_.

"""生成 STM32F446RET6 USB 声卡传统样式原理图 SVG。
要求：除 MCU 退耦电容外，所有 R/C/SW 画出导线连接；标出 MCU 全部电源/地引脚号；有源晶振。
"""
import io

W, H = 760, 1160
o = []


def A(s):
    o.append(s)


def E(s):
    return s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')


def L(x1, y1, x2, y2, c='#111827', w=0.8):
    A('<line x1="%s" y1="%s" x2="%s" y2="%s" stroke="%s" stroke-width="%s"/>' % (x1, y1, x2, y2, c, w))


def T(x, y, s, a='start', sz=11, c='#111827', wt='normal'):
    A('<text x="%s" y="%s" text-anchor="%s" font-size="%s" fill="%s" font-weight="%s">%s</text>'
      % (x, y, a, sz, c, wt, E(s)))


def B(x, y, w, h, r=3, fill='#f7f8fa', stroke='#111827', sw=0.8):
    A('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s" stroke="%s" stroke-width="%s"/>'
      % (x, y, w, h, r, fill, stroke, sw))


def D(x, y, c='#111827', r=1.5):
    A('<circle cx="%s" cy="%s" r="%s" fill="%s"/>' % (x, y, r, c))


def PWR(x, y):
    """+3V3 电源符号，连接点在 (x,y)，符号向上"""
    L(x, y, x, y - 12, '#b91c1c', 0.9)
    L(x - 5, y - 12, x + 5, y - 12, '#b91c1c', 0.9)
    L(x - 3, y - 15, x + 3, y - 15, '#b91c1c', 0.9)
    L(x - 1.5, y - 18, x + 1.5, y - 18, '#b91c1c', 0.9)


def GND(x, y):
    """GND 符号，连接点在 (x,y)，符号向下"""
    L(x, y, x, y + 10, '#374151', 0.9)
    L(x - 6, y + 10, x + 6, y + 10, '#374151', 0.9)
    L(x - 4, y + 13, x + 4, y + 13, '#374151', 0.9)
    L(x - 2, y + 16, x + 2, y + 16, '#374151', 0.9)


def RES_V(x, y, label='', tx=None, ty=None, anchor='middle'):
    """垂直电阻：体中心 y；tx,ty 处标注名称"""
    B(x - 5, y - 12, 10, 24, 1)
    if tx and ty and label:
        T(tx, ty, label, a=anchor, sz=9)


def CAP_V(x, y, label='', tx=None, ty=None):
    """垂直电容：上极板 y，下极板 y+4；标注名称"""
    L(x - 7, y, x + 7, y)
    L(x - 7, y + 4, x + 7, y + 4)
    if tx and ty and label:
        T(tx, ty, label, sz=9)


# ---------------- 画布与标题 ----------------
A('<svg width="100%%" viewBox="0 0 %d %d" xmlns="http://www.w3.org/2000/svg" '
  'font-family="Microsoft YaHei, SimHei, sans-serif">' % (W, H))
A('<rect x="0" y="0" width="%d" height="%d" fill="#ffffff"/>' % (W, H))
T(20, 28, 'STM32F446RET6 USB 声卡 · 电路原理图', sz=16, wt='500')
T(20, 47, '有源晶振 8MHz · 除 MCU 退耦电容外全部画出导线 · I2S 仅引出接口（不指定 DAC） · 含用户按键与板载 LED · 代码未迁移',
  sz=10, c='#6b7280')

# 分区虚线框
for x, y, w, h in [(15, 60, 175, 410), (15, 485, 175, 530),
                   (215, 60, 305, 955), (545, 60, 205, 310), (545, 375, 205, 250),
                   (545, 650, 205, 250)]:
    A('<rect x="%s" y="%s" width="%s" height="%s" rx="6" fill="none" stroke="#b8bec9" '
      'stroke-width="0.5" stroke-dasharray="4 3"/>' % (x, y, w, h))
T(102, 80, '① USB / 3V3 电源', a='middle', sz=11, c='#6b7280')
T(102, 505, '④ 时钟 / 复位 / SWD', a='middle', sz=11, c='#6b7280')
T(367, 80, '② 主控 STM32F446RET6', a='middle', sz=11, c='#6b7280')
T(647, 80, '③ I2S 接口（MCK=256Fs，不接 DAC）', a='middle', sz=10, c='#6b7280')
T(647, 395, '⑤ OLED SSD1306（4 线 I2C）', a='middle', sz=11, c='#6b7280')
T(647, 670, '⑥ 用户按键 / 板载 LED', a='middle', sz=11, c='#6b7280')

# ---------------- ① USB / 3V3 ----------------
B(25, 95, 90, 135, 3)
T(70, 91, 'J1 USB Type-C', a='middle', sz=10)
usb_pins = [(112, '1 VBUS', 'VBUS_5V', 'net'), (134, '2 D-', 'USB_DM', 'net'),
            (156, '3 D+', 'USB_DP', 'net'), (178, '4 GND', 'GND', 'gnd'),
            (200, '5 CC1', 'CC1', 'net'), (222, '6 CC2', 'CC2', 'net')]
for y, name, net, kind in usb_pins:
    D(115, y)
    L(115, y, 150, y)
    T(30, y + 3, name, sz=10)
    if kind == 'gnd':
        GND(150, y)
    else:
        D(150, y)
        T(154, y + 3, net, sz=10)

# R1 / R2：CC 下拉 5.1k
for x, lab, net in [(70, 'R1 5.1k', 'CC1'), (115, 'R2 5.1k', 'CC2')]:
    T(x, 248, lab, a='middle', sz=9)
    T(x, 231, net, a='middle', sz=9, c='#b91c1c')
    L(x, 233, x, 246, '#b91c1c')
    RES_V(x, 258, '')
    L(x, 270, x, 280)
    GND(x, 280)

# U2 LDO：IN / OUT / GND 全部画出
B(25, 305, 90, 75, 3)
T(70, 301, 'U2 LDO 3.3V', a='middle', sz=10)
for y, name, net in [(322, '1 IN', 'VBUS_5V'), (348, '2 OUT', '+3V3'), (370, '3 GND', 'GND')]:
    D(115, y)
    L(115, y, 150, y)
    T(30, y + 3, name, sz=10)
    if net == 'GND':
        GND(150, y)
    else:
        D(150, y)
        T(154, y + 3, net, sz=10)

# C1 / C2：LDO 输入输出电容
for x, lab, note, net in [(70, 'C1 10µF', 'LDO IN', 'VBUS_5V'), (115, 'C2 10µF', 'LDO OUT', '+3V3')]:
    D(x, 402)
    T(x - 5, 405, net, a='end', sz=9, c='#b91c1c')
    L(x, 402, x, 415, '#b91c1c')
    CAP_V(x, 415, lab, x + 12, 414)
    L(x, 419, x, 430)
    GND(x, 430)
    T(x + 12, 426, '(%s)' % note, sz=8, c='#6b7280')

# ---------------- ② MCU ----------------
B(240, 105, 250, 880, 5)
T(365, 130, 'STM32F446RET6', a='middle', sz=15, wt='500')
T(365, 148, 'LQFP64 · M4F 168MHz · 512KB Flash / 128KB SRAM', a='middle', sz=9, c='#6b7280')

left_pins = [
    ('44', 'PA11', 'USB_DM', 'net'),
    ('45', 'PA12', 'USB_DP', 'net'),
    ('5', 'PH0', 'OSC_IN', 'net'),
    ('6', 'PH1', 'NC', 'net'),
    ('7', 'NRST', 'NRST', 'net'),
    ('60', 'BOOT0', 'BOOT0', 'net'),
    ('46', 'PA13', 'SWDIO', 'net'),
    ('49', 'PA14', 'SWCLK', 'net'),
    ('1', 'VBAT', '+3V3', 'pwr'),
    ('12', 'VSSA', 'GND', 'gnd'),
    ('13', 'VDDA', '+3V3', 'pwr'),
    ('18', 'VSS', 'GND', 'gnd'),
    ('19', 'VDD', '+3V3', 'pwr'),
    ('31', 'VSS', 'GND', 'gnd'),
    ('32', 'VDD', '+3V3', 'pwr'),
    ('30', 'VCAP_1', 'C5', 'vcap'),
    ('14', 'PA0', 'PA0_KEY', 'net'),
]
for i, (num, name, net, kind) in enumerate(left_pins):
    y = 165 + i * 50
    D(240, y)
    T(246, y + 3, '%s %s' % (num, name), sz=10)
    if kind == 'pwr':
        L(240, y, 225, y, '#b91c1c')
        PWR(225, y)
    elif kind == 'gnd':
        L(240, y, 225, y, '#374151')
        GND(225, y)
    elif kind == 'vcap':
        L(240, y, 225, y, '#374151')
        L(225, y, 225, y + 10, '#374151')
        L(218, y + 10, 232, y + 10, '#374151')
        L(218, y + 14, 232, y + 14, '#374151')
        L(225, y + 14, 225, y + 23, '#374151')
        GND(225, y + 23)
        T(246, y + 20, 'C5 2.2µF → GND', sz=9, c='#6b7280')
    else:
        L(240, y, 222, y)
        D(222, y)
        T(218, y + 3, net, a='end', sz=10)

right_pins = [
    ('37', 'PC6', 'I2S_MCK', 'wire'),
    ('34', 'PB13', 'I2S_CK', 'wire'),
    ('33', 'PB12', 'I2S_WS', 'wire'),
    ('36', 'PB15', 'I2S_SD', 'wire'),
    ('58', 'PB6', 'I2C_SCL', 'net'),
    ('59', 'PB7', 'I2C_SDA', 'net'),
    ('61', 'PB8', 'AUDIO_MUTE', 'net'),
    ('47', 'VSS', 'GND', 'gnd'),
    ('48', 'VDD', '+3V3', 'pwr'),
    ('63', 'VSS', 'GND', 'gnd'),
    ('64', 'VDD', '+3V3', 'pwr'),
    ('2', 'PC13', 'LED_STATUS', 'net'),
]
for i, (num, name, net, kind) in enumerate(right_pins):
    y = 165 + i * 50
    D(490, y)
    T(484, y + 3, '%s %s' % (num, name), a='end', sz=10)
    if kind == 'wire':
        L(490, y, 600, y)  # 直连 J3
    elif kind == 'net':
        L(490, y, 515, y)
        D(515, y)
        T(519, y + 3, net, sz=10)
    elif kind == 'pwr':
        L(490, y, 505, y, '#b91c1c')
        PWR(505, y)
    else:
        L(490, y, 505, y, '#374151')
        GND(505, y)

T(367, 1000, 'VDD×4: 19/32/48/64 · VSS×4: 18/31/47/63 · VDDA: 13 · VSSA: 12 · VBAT: 1 · VCAP_1: 30',
  a='middle', sz=9, c='#6b7280')

# ---------------- ③ I2S 接口 ----------------
B(600, 145, 140, 220, 3)
T(670, 141, 'J3 I2S 接口', a='middle', sz=10)
# 前 4 脚由 MCU 直连（y 必须对齐 wire 的 165/215/265/315）
for y, name in [(165, '1 I2S_MCK'), (215, '2 I2S_CK'), (265, '3 I2S_WS'),
                (315, '4 I2S_SD')]:
    D(600, y)
    T(607, y + 3, name, sz=10)
# 5 MUTE：网络标号，与 MCU PB8(pin61) 同名相连
D(600, 338)
T(607, 341, '5 MUTE', sz=10)
L(600, 338, 575, 338)
D(575, 338)
T(571, 341, 'AUDIO_MUTE', a='end', sz=9, c='#b91c1c')
# 6 GND
D(600, 358)
T(607, 361, '6 GND', sz=10)
L(600, 358, 580, 358, '#374151')
GND(580, 358)

# ---------------- ④ 时钟 / 复位 / SWD ----------------
T(70, 521, 'Y1 有源晶振 8MHz', a='middle', sz=10)
B(25, 525, 90, 120, 3)
osc_pins = [(542, '4 VCC', 'pwr'), (572, '3 OUT', 'OSC_IN'),
            (602, '2 GND', 'gnd'), (632, '1 EN', 'nc')]
for y, name, kind in osc_pins:
    D(115, y)
    T(30, y + 3, name, sz=10)
    if kind == 'pwr':
        L(115, y, 150, y, '#b91c1c')
        PWR(150, y)
    elif kind == 'gnd':
        L(115, y, 150, y, '#374151')
        GND(150, y)
    elif kind == 'nc':
        L(115, y, 150, y)
        T(154, y + 3, 'NC（悬空）', sz=9, c='#6b7280')
    else:
        L(115, y, 150, y)
        D(150, y)
        T(154, y + 3, kind, sz=10)

# C3：有源晶振电源旁路
T(70, 662, 'C3 100nF', a='middle', sz=9)
T(70, 676, '+3V3', a='middle', sz=9, c='#b91c1c')
PWR(70, 682)
L(70, 682, 70, 690, '#b91c1c')
CAP_V(70, 690, '', 0, 0)
L(70, 694, 70, 703)
GND(70, 703)
T(88, 698, 'Y1 旁路', sz=8, c='#6b7280')

# R3 / C4 / SW1：NRST 上拉 + 对地电容 + 复位键
T(55, 730, 'R3 10k', a='middle', sz=9)
PWR(55, 737)
L(55, 737, 55, 745, '#b91c1c')
RES_V(55, 757, '')
L(55, 769, 55, 778)
D(55, 778)
T(51, 781, 'NRST', a='end', sz=9)

T(105, 730, 'C4 100nF', a='middle', sz=9)
D(105, 745)
T(101, 748, 'NRST', a='end', sz=9)
L(105, 745, 105, 755, '#374151')
CAP_V(105, 755, '', 0, 0)
L(105, 759, 105, 770, '#374151')
GND(105, 770)

T(155, 730, 'SW1 复位键', a='middle', sz=9)
D(155, 745)
T(151, 748, 'NRST', a='end', sz=9)
L(155, 745, 155, 752)
D(155, 752)
D(155, 768)
L(155, 768, 155, 775, '#374151')
GND(155, 775)
L(147, 766, 163, 754)

# R4：BOOT0 下拉
T(55, 812, 'R4 10k', a='middle', sz=9)
D(55, 824)
T(51, 827, 'BOOT0', a='end', sz=9)
L(55, 824, 55, 832)
RES_V(55, 844, '')
L(55, 856, 55, 864, '#374151')
GND(55, 864)

# J2 SWD
T(70, 883, 'J2 SWD', a='middle', sz=10)
B(25, 887, 90, 100, 3)
for y, name, kind, netname in [(904, '1 +3V3', 'pwr', '+3V3'), (930, '2 SWDIO', 'net', 'SWDIO'),
                               (956, '3 SWCLK', 'net', 'SWCLK'), (978, '4 GND', 'gnd', 'GND')]:
    D(115, y)
    L(115, y, 150, y)
    T(30, y + 3, name, sz=10)
    if kind == 'pwr':
        L(150, y, 150, y - 8, '#b91c1c')
        PWR(150, y - 8)
    elif kind == 'gnd':
        GND(150, y)
    else:
        D(150, y)
        T(154, y + 3, netname, sz=10)

# ---------------- ⑤ OLED ----------------
B(600, 415, 140, 110, 3)
T(670, 411, 'J4 OLED（4 线）', a='middle', sz=10)
for y, name, kind in [(435, '1 VCC (+3V3)', 'pwr'), (465, '2 GND', 'gnd'),
                      (495, '3 SCL', 'I2C_SCL'), (520, '4 SDA', 'I2C_SDA')]:
    D(600, y)
    L(600, y, 575, y)
    T(607, y + 3, name, sz=10)
    if kind == 'pwr':
        PWR(575, y)
    elif kind == 'gnd':
        GND(575, y)
    else:
        D(575, y)
        T(571, y + 3, kind, a='end', sz=9)

# R5 / R6：I2C 上拉
for x, lab, net in [(645, 'R5 4.7k', 'I2C_SCL'), (705, 'R6 4.7k', 'I2C_SDA')]:
    T(x, 553, lab, a='middle', sz=9)
    T(x, 567, '+3V3', a='middle', sz=9, c='#b91c1c')
    PWR(x, 574)
    L(x, 574, x, 582, '#b91c1c')
    RES_V(x, 594, '')
    L(x, 606, x, 614)
    D(x, 614)
    T(x - 4, 617, net, a='end', sz=9)

# ---------------- ⑥ 用户按键 / 板载 LED ----------------
# SW2：PA0 按键到 GND（MCU 内部上拉，EXTI0 下降沿）
T(575, 705, 'SW2 用户按键', a='middle', sz=10)
T(575, 720, 'PA0_KEY', a='middle', sz=9, c='#b91c1c')
L(575, 722, 575, 732)
D(575, 732)
D(575, 748)
L(567, 740, 583, 728)
L(575, 748, 575, 758, '#374151')
GND(575, 758)
T(590, 742, '内部上拉', sz=8, c='#6b7280')
T(590, 754, 'EXTI0', sz=8, c='#6b7280')
T(575, 772, '短按切增益', a='middle', sz=8, c='#b91c1c')

# LED1：+3V3 → R7 → LED → PC13（低有效）
T(680, 705, 'LED1 板载', a='middle', sz=10)
T(680, 720, '+3V3', a='middle', sz=9, c='#b91c1c')
PWR(680, 726)
L(680, 726, 680, 735, '#b91c1c')
RES_V(680, 747, 'R7 1k', 697, 746)
L(680, 759, 680, 770)
A('<path d="M 673 770 L 687 770 L 680 782 Z" fill="none" stroke="#111827" stroke-width="0.8"/>')
L(673, 784, 687, 784)
L(689, 769, 695, 763, '#6b7280')
L(689, 779, 697, 779, '#6b7280')
L(680, 784, 680, 794)
D(680, 794)
T(684, 797, 'LED_STATUS', sz=9)
T(700, 775, '低有效', sz=8, c='#6b7280')

# ---------------- 注释 ----------------
T(20, 1042, '注 1：除 MCU 电源退耦（C6~C9 100nF，未画导线）外，所有电阻/电容/开关均画出完整导线连接。', sz=10, c='#6b7280')
T(20, 1059, '注 2：有源晶振 OUT → PH0/OSC_IN(pin5)，PH1/OSC_OUT(pin6) 悬空；Y1 脚序 1=EN 2=GND 3=OUT 4=VCC，以实际器件为准。', sz=10, c='#6b7280')
T(20, 1076, '注 3：引脚号依据 STM32F446RET6 LQFP64；I2S 引 MCK/CK/WS/SD/MUTE+GND；VCAP_1(pin30) 必须外接 2.2µF 到 GND。', sz=10, c='#6b7280')
T(20, 1093, '注 4：MUTE = PB8(pin61)，低电平静音（PCM5102A），经 I2S 排针 pin5 引出；24bit/96kHz，MCK=256Fs=24.576MHz。', sz=10, c='#6b7280')
T(20, 1110, '注 5：PA0(pin14)=用户按键(内部上拉 / EXTI0 双边沿，短按<1s 切增益 0→-3→+3dB)；PC13(pin2)=板载 LED(低有效，+3V3→R7→LED→PC13)。', sz=10, c='#6b7280')

A('</svg>')

with io.open('f446_sch_raw.svg', 'w', encoding='utf-8') as f:
    f.write('\n'.join(o))
print('SVG written, lines =', len(o))
