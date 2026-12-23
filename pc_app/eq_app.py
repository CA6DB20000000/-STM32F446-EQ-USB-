# Copyright (c) 2026 SURA_
# SPDX-License-Identifier: GPL-3.0-or-later
# AI-generated code, reviewed and maintained by SURA_.

"""F446 USB Sound Card - 10-band EQ control panel.

Runs a local HTTP server; open http://127.0.0.1:8765 in a browser.
Requires: pip install hidapi
"""
import json
import os
import subprocess
import sys
import tempfile
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import hid

from eq_common import (
    VID, PID, BAND_FREQS, GAIN_MIN, GAIN_MAX, NUM_BANDS, SAMPLE_RATE,
    build_reports, build_disable_report, build_gain_report, gains_to_coeffs,
)

# Signal gain modes (match firmware EQ_GAIN_* enum)
GAIN_MODES = {0: "0dB（正常）", 1: "-3dB（低增益）", 2: "+3dB（高增益）"}

HERE = os.path.dirname(os.path.abspath(__file__))
RES_DIR = HERE
if getattr(sys, 'frozen', False):
    HERE = os.path.dirname(sys.executable)          # user_presets.json beside the exe
    RES_DIR = getattr(sys, '_MEIPASS', HERE)        # bundled index.html
DEFAULT_GAINS = [0.0] * NUM_BANDS
PRESETS = {
    "flat":    [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
    "pop":     [3.0, 2.0, 0.0, -1.0, 0.0, 1.0, 2.0, 3.0, 3.0, 2.0],
    "rock":    [5.0, 3.0, 0.0, -2.0, -1.0, 1.0, 3.0, 4.0, 4.0, 3.0],
    "bass":    [9.0, 7.0, 5.0, 2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
    "vocal":   [-2.0, -1.0, 0.0, 2.0, 4.0, 5.0, 4.0, 2.0, 0.0, -1.0],
    "treble":  [0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 3.0, 5.0, 7.0, 9.0],
}

gains = list(DEFAULT_GAINS)       # preview parameters (sliders / curve)
gain_mode = 0                     # preview signal gain: 0=0dB, 1=-3dB, 2=+3dB
eq_enabled = False                # device EQ on/off
device_gains = list(DEFAULT_GAINS)  # parameters actually downloaded to MCU
device_gain_mode = 0                # signal gain actually downloaded to MCU
hid_lock = threading.Lock()
seq = 0

# Local custom EQ presets: 10 slots persisted in user_presets.json.
USER_PRESET_FILE = os.path.join(HERE, 'user_presets.json')
# One-time migration from the script version next to the exe's parent folder
LEGACY_PRESET_FILE = (os.path.join(os.path.dirname(HERE), 'user_presets.json')
                      if getattr(sys, 'frozen', False) else None)
USER_PRESET_COUNT = 10
preset_lock = threading.Lock()


def _blank_slots():
    return [None] * USER_PRESET_COUNT


def _read_user_presets():
    """Read slots from disk (caller holds preset_lock). Corrupt file -> empty."""
    try:
        if (LEGACY_PRESET_FILE and not os.path.exists(USER_PRESET_FILE)
                and os.path.exists(LEGACY_PRESET_FILE)):
            import shutil
            shutil.copyfile(LEGACY_PRESET_FILE, USER_PRESET_FILE)
    except OSError:
        pass
    try:
        with open(USER_PRESET_FILE, 'r', encoding='utf-8') as f:
            data = json.load(f)
        raw = data.get('slots') if isinstance(data, dict) else None
        if not isinstance(raw, list):
            return _blank_slots()
        slots = _blank_slots()
        for i in range(min(USER_PRESET_COUNT, len(raw))):
            s = raw[i]
            if not isinstance(s, dict) or not isinstance(s.get('gains'), list):
                continue
            if len(s['gains']) != NUM_BANDS:
                continue
            try:
                g = [max(GAIN_MIN, min(GAIN_MAX, float(x))) for x in s['gains']]
            except Exception:
                continue
            try:
                mode = int(s.get('gain_mode', 0))
            except Exception:
                mode = 0
            if mode not in GAIN_MODES:
                mode = 0
            name = str(s.get('name', '')).strip()[:24] or ('自定义 %d' % (i + 1))
            slots[i] = {'name': name, 'gains': g, 'gain_mode': mode,
                        'saved_at': str(s.get('saved_at', ''))}
        return slots
    except (OSError, ValueError):
        return _blank_slots()


def _write_user_presets(slots):
    """Atomically write slots to disk (caller holds preset_lock)."""
    tmp = USER_PRESET_FILE + '.tmp'
    with open(tmp, 'w', encoding='utf-8') as f:
        json.dump({'version': 1, 'slots': slots}, f, ensure_ascii=False, indent=2)
    os.replace(tmp, USER_PRESET_FILE)


def get_user_presets():
    with preset_lock:
        return _read_user_presets()


def is_dirty():
    """True when preview parameters differ from what is downloaded to MCU."""
    return (any(abs(a - b) > 1e-6 for a, b in zip(gains, device_gains))
            or gain_mode != device_gain_mode)


def state_payload():
    return {'gains': gains, 'freqs': BAND_FREQS,
            'min': GAIN_MIN, 'max': GAIN_MAX,
            'enabled': eq_enabled, 'gain_mode': gain_mode,
            'device_gains': device_gains, 'device_gain_mode': device_gain_mode,
            'dirty': is_dirty(), 'device': find_device() is not None}


def download_preview():
    """Manually download preview gains + signal gain to MCU. Returns (ok, msg)."""
    global device_gains, device_gain_mode, eq_enabled
    with hid_lock:
        ok, msg = send_gains(gains)
        if not ok:
            return False, msg
        device_gains = list(gains)
        if gain_mode != device_gain_mode:
            ok2, msg2 = send_gain(gain_mode)
            if not ok2:
                return False, msg + '；' + msg2
        device_gain_mode = gain_mode
        eq_enabled = True
    return True, '已下发到设备（%d 段，%dHz，信号增益 %s）' % (
        NUM_BANDS, SAMPLE_RATE, GAIN_MODES[gain_mode])


def find_device():
    devs = hid.enumerate(VID, PID)
    # Prefer interface 2 (EQ HID)
    for d in devs:
        if d.get('interface_number') == 2:
            return d['path']
    return devs[0]['path'] if devs else None


def send_gains(g):
    """Send EQ gains to MCU (one-way, no status readback).
    Returns (ok, message).
    """
    global seq
    path = find_device()
    if path is None:
        return False, "未找到 EQ HID 设备（请确认开发板已连接）"
    try:
        dev = hid.device()
        dev.open_path(path)
        seq = (seq + 1) & 0xFF
        coeffs = gains_to_coeffs(g, SAMPLE_RATE)
        reports = build_reports(coeffs, seq)
        for r in reports:
            dev.write(bytearray(r))
            time.sleep(0.005)
        dev.close()
        return True, "已应用（%d 段，%dHz，序列 %d）" % (NUM_BANDS, SAMPLE_RATE, seq)
    except Exception as e:
        return False, "发送失败: %s" % str(e)


def send_disable():
    """Send the bypass command to the MCU (one-way, no status readback)."""
    global seq
    path = find_device()
    if path is None:
        return False, "未找到 EQ HID 设备（请确认开发板已连接）"
    try:
        dev = hid.device()
        dev.open_path(path)
        seq = (seq + 1) & 0xFF
        dev.write(bytearray(build_disable_report(seq)))
        dev.close()
        return True, "EQ 已禁用（音频直通）"
    except Exception as e:
        return False, "发送失败: %s" % str(e)


def send_gain(mode):
    """Send the signal-gain command to the MCU (one-way, no status readback)."""
    global seq
    path = find_device()
    if path is None:
        return False, "未找到 EQ HID 设备（请确认开发板已连接）"
    try:
        dev = hid.device()
        dev.open_path(path)
        seq = (seq + 1) & 0xFF
        dev.write(bytearray(build_gain_report(mode, seq)))
        dev.close()
        return True, "信号增益已设为 %s" % GAIN_MODES.get(mode, str(mode))
    except Exception as e:
        return False, "发送失败: %s" % str(e)


class Handler(BaseHTTPRequestHandler):
    def _json(self, obj, code=200):
        body = json.dumps(obj).encode('utf-8')
        self.send_response(code)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(body)

    def _file(self, name, ctype):
        path = os.path.join(RES_DIR, name)
        with open(path, 'rb') as f:
            data = f.read()
        self.send_response(200)
        self.send_header('Content-Type', ctype)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path == '/' or self.path == '/index.html':
            self._file('index.html', 'text/html; charset=utf-8')
        elif self.path == '/api/state':
            self._json(state_payload())
        elif self.path == '/api/user_presets':
            self._json({'slots': get_user_presets(), 'max': USER_PRESET_COUNT})
        else:
            self.send_error(404)

    def do_POST(self):
        global gains, eq_enabled, gain_mode, device_gains, device_gain_mode
        length = int(self.headers.get('Content-Length', 0))
        raw = self.rfile.read(length) if length else b''
        if self.path == '/api/set':
            # Manual download: send the current preview (gains + signal gain).
            try:
                data = json.loads(raw.decode('utf-8')) if raw else {}
                g = data.get('gains', gains)
                if not isinstance(g, list) or len(g) != NUM_BANDS:
                    raise ValueError('参数错误')
                gains = [max(GAIN_MIN, min(GAIN_MAX, float(x))) for x in g]
            except Exception as e:
                self._json({'ok': False, 'msg': str(e)}, 400)
                return
            ok, msg = download_preview()
            self._json(dict(state_payload(), ok=ok, msg=msg))
        elif self.path == '/api/eq':
            try:
                on = bool(json.loads(raw.decode('utf-8')).get('enabled'))
            except Exception:
                self._json({'ok': False, 'msg': '参数错误'}, 400)
                return
            with hid_lock:
                if on:
                    # Re-send only already-downloaded gains; never leak preview.
                    ok, msg = send_gains(device_gains)
                else:
                    ok, msg = send_disable()
            if ok:
                eq_enabled = on
            self._json(dict(state_payload(), ok=ok, msg=msg))
        elif self.path == '/api/gain':
            try:
                mode = int(json.loads(raw.decode('utf-8')).get('mode'))
            except Exception:
                self._json({'ok': False, 'msg': '参数错误'}, 400)
                return
            if mode not in GAIN_MODES:
                self._json({'ok': False, 'msg': '无效增益档位'}, 400)
                return
            with hid_lock:
                ok, msg = send_gain(mode)
            if ok:
                gain_mode = mode
                device_gain_mode = mode
            self._json(dict(state_payload(), ok=ok, msg=msg))
        elif self.path == '/api/preset':
            # Presets only load into app preview; nothing is sent to the MCU.
            try:
                name = json.loads(raw.decode('utf-8')).get('name')
            except Exception:
                name = None
            if name not in PRESETS:
                self._json({'ok': False, 'msg': '未知预设'}, 400)
                return
            gains = list(PRESETS[name])
            self._json(dict(state_payload(), ok=True, preset=name,
                            msg='已载入「%s」预览，点击「应用到设备」下发' % name))
        elif self.path == '/api/reset':
            gains = list(DEFAULT_GAINS)
            self._json(dict(state_payload(), ok=True,
                            msg='已载入平坦预览，点击「应用到设备」下发'))
        elif self.path in ('/api/user_presets/save', '/api/user_presets/load',
                           '/api/user_presets/delete'):
            try:
                data = json.loads(raw.decode('utf-8'))
                slot = int(data.get('slot'))
                if not (1 <= slot <= USER_PRESET_COUNT):
                    raise ValueError()
            except Exception:
                self._json({'ok': False, 'msg': '槽位必须为 1~%d' % USER_PRESET_COUNT}, 400)
                return
            idx = slot - 1
            if self.path == '/api/user_presets/save':
                g = data.get('gains', gains)
                if not isinstance(g, list) or len(g) != NUM_BANDS:
                    self._json({'ok': False, 'msg': '需要 10 段增益参数'}, 400)
                    return
                try:
                    g = [max(GAIN_MIN, min(GAIN_MAX, float(x))) for x in g]
                except Exception:
                    self._json({'ok': False, 'msg': '增益参数错误'}, 400)
                    return
                mode = data.get('gain_mode', gain_mode)
                try:
                    mode = int(mode)
                except Exception:
                    mode = gain_mode
                if mode not in GAIN_MODES:
                    mode = gain_mode
                with preset_lock:
                    slots = _read_user_presets()
                    old = slots[idx]
                    name = str(data.get('name', '')).strip()[:24]
                    if not name:
                        name = old['name'] if old else ('自定义 %d' % slot)
                    slots[idx] = {'name': name, 'gains': g, 'gain_mode': mode,
                                  'saved_at': time.strftime('%Y-%m-%d %H:%M:%S')}
                    try:
                        _write_user_presets(slots)
                    except OSError as e:
                        self._json({'ok': False, 'msg': '保存失败: %s' % str(e)}, 500)
                        return
                self._json({'ok': True, 'msg': '已保存到自定义槽位 %d（%s）' % (slot, name),
                            'slots': slots})
            elif self.path == '/api/user_presets/load':
                # Custom preset only loads into app preview; manual download needed.
                s = get_user_presets()[idx]
                if s is None:
                    self._json({'ok': False, 'msg': '槽位 %d 为空' % slot}, 400)
                    return
                gains = list(s['gains'])
                gain_mode = s['gain_mode']
                self._json(dict(state_payload(), ok=True,
                                msg='已载入槽位 %d「%s」预览，点击「应用到设备」下发'
                                    % (slot, s['name'])))
            else:  # delete
                with preset_lock:
                    slots = _read_user_presets()
                    if slots[idx] is None:
                        self._json({'ok': False, 'msg': '槽位 %d 已经是空的' % slot}, 400)
                        return
                    slots[idx] = None
                    try:
                        _write_user_presets(slots)
                    except OSError as e:
                        self._json({'ok': False, 'msg': '删除失败: %s' % str(e)}, 500)
                        return
                self._json({'ok': True, 'msg': '已清空自定义槽位 %d' % slot, 'slots': slots})
        else:
            self.send_error(404)

    def log_message(self, fmt, *args):
        pass  # quiet


def find_edge():
    """Locate Windows Edge for standalone app-window mode."""
    roots = [os.environ.get('PROGRAMFILES(X86)'), os.environ.get('PROGRAMFILES'),
             os.environ.get('LOCALAPPDATA')]
    for root in roots:
        if not root:
            continue
        exe = os.path.join(root, 'Microsoft', 'Edge', 'Application', 'msedge.exe')
        if os.path.isfile(exe):
            return exe
    return None


def open_app_window(url):
    """Open the panel in a standalone app window (no tabs or address bar).

    Returns the browser process handle so main() can exit when the window closes,
    or None when falling back to the system browser.
    """
    edge = find_edge()
    if edge is None:
        webbrowser.open(url)
        return None
    profile = os.path.join(os.environ.get('LOCALAPPDATA', tempfile.gettempdir()),
                           'F446_EQ_Control_Panel', 'edge_profile')
    try:
        return subprocess.Popen([
            edge, '--app=' + url,
            '--window-size=1000,900',
            '--user-data-dir=' + profile,
            '--no-first-run', '--no-default-browser-check',
        ], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except OSError:
        webbrowser.open(url)
        return None


def main():
    port = 8765
    url = 'http://127.0.0.1:%d' % port
    try:
        srv = ThreadingHTTPServer(('127.0.0.1', port), Handler)
    except OSError:
        # An instance is already running: just reopen its app window.
        open_app_window(url)
        return
    found = find_device() is not None
    print("F446 EQ Control Panel v1.1.0.0")
    print("App window: %s" % url)
    print("HID device: %s" % ("found (VID=%04X PID=%04X)" % (VID, PID) if found else "NOT FOUND"))
    srv_thread = threading.Thread(target=srv.serve_forever, daemon=True)
    srv_thread.start()
    proc = open_app_window(url)
    try:
        if proc is None:
            srv_thread.join()
        else:
            while proc.poll() is None:
                time.sleep(0.5)
    except KeyboardInterrupt:
        print("\nbye")
    finally:
        srv.shutdown()
        srv.server_close()


if __name__ == '__main__':
    main()
