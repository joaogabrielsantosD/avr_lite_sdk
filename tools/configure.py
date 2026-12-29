#!/usr/bin/env python3
"""AVR Lite SDK - per-project configurator (Step 1) using `menuconfig`.

Generates `board.mk` (in the project root), which is included by the `Makefile`. Configuration can be performed in two ways, selectable via `menuconfig`:
* Development board (Uno, Nano, Mega, Leonardo, Pro Micro, etc.)
* AVR chip (atmega328p, atmega2560, atmega32u4, attiny85)

Usage:
./configure.py menuconfig              # interactive interface (default 'set' behavior)
./configure.py set                     # same as above
./configure.py set nano --port /dev/ttyUSB0       # without menu
./configure.py set atmega2560 --fcpu 16000000 --baud 115200
./configure.py list | show | ports
./configure.py build | flash | clean | size
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys
import time

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

import kconfig  # noqa: E402

ROOT = os.path.dirname(TOOLS_DIR)              # project root
BOARD_MK = os.path.join(ROOT, "board.mk")
MAKEFILE = os.path.join(ROOT, "Makefile")
KCONFIG = os.path.join(ROOT, "Kconfig")
SDKCONFIG = os.path.join(ROOT, "sdkconfig")
SDKCONFIG_MK = os.path.join(ROOT, "sdkconfig.mk")
VSCODE_DIR = os.path.join(ROOT, ".vscode")
VSCODE_CPP = os.path.join(VSCODE_DIR, "c_cpp_properties.json")

# ------------------------------------------------------------------- data
CHIPS = {
    "atmega328p": dict(part="m328p", flash=32768, sram=2048, eeprom=1024,
                       clocks=[16000000, 8000000, 20000000, 12000000, 1000000], programmer="arduino"),
    "atmega328":  dict(part="m328", flash=32768, sram=2048, eeprom=1024,
                   clocks=[16000000, 8000000, 20000000, 12000000, 1000000], programmer="arduino"),
                   
    "atmega2560": dict(part="m2560", flash=262144, sram=8192, eeprom=4096,
                       clocks=[16000000, 8000000], programmer="wiring"),
    "atmega32u4": dict(part="m32u4", flash=32768, sram=2560, eeprom=1024,
                       clocks=[16000000, 8000000], programmer="avr109"),
    "attiny85":   dict(part="t85", flash=8192, sram=512, eeprom=512,
                       clocks=[1000000, 8000000, 16000000], programmer="usbasp"),
}

# avrdude name -> (default baud rate, description). Baud 0 = does not use a serial port.
PROGRAMMERS = {
    "arduino":  (115200, "Arduino bootloader (Uno / Nano / Pro Mini)"),
    "wiring":   (115200, "Wiring bootloader (Mega 2560)"),
    "avr109":   (57600,  "Caterina (Leonardo / Pro Micro)"),
    "usbasp":   (0,      "USBasp (ISP via USB, no serial port)"),
    "stk500v1": (19200,  "Arduino as ISP / STK500v1"),
}

BAUDS = [9600, 19200, 38400, 57600, 115200, 230400, 250000, 500000]

BOARDS = {
    "uno":          dict(mcu="atmega328p", f_cpu=16000000, programmer="arduino", baud=115200,
                         desc="Arduino Uno"),
    "nano":         dict(mcu="atmega328p", f_cpu=16000000, programmer="arduino", baud=115200,
                         desc="Arduino Nano (new bootloader)"),
    "nano-old":     dict(mcu="atmega328p", f_cpu=16000000, programmer="arduino", baud=57600,
                         desc="Arduino Nano (old bootloader, 57600)"),
    "promini-5v":   dict(mcu="atmega328p", f_cpu=16000000, programmer="arduino", baud=57600,
                         desc="Arduino Pro Mini 5V / 16 MHz"),
    "promini-3v3":  dict(mcu="atmega328p", f_cpu=8000000, programmer="arduino", baud=57600,
                         desc="Arduino Pro Mini 3.3V / 8 MHz"),
    "mega2560":     dict(mcu="atmega2560", f_cpu=16000000, programmer="wiring", baud=115200,
                         desc="Arduino Mega 2560"),
    "leonardo":     dict(mcu="atmega32u4", f_cpu=16000000, programmer="avr109", baud=57600,
                         desc="Arduino Leonardo"),
    "promicro-5v":  dict(mcu="atmega32u4", f_cpu=16000000, programmer="avr109", baud=57600,
                         desc="Pro Micro 5V / 16 MHz"),
    "promicro-3v3": dict(mcu="atmega32u4", f_cpu=8000000, programmer="avr109", baud=57600,
                         desc="Pro Micro 3.3V / 8 MHz"),
    "attiny85-usbasp": dict(mcu="attiny85", f_cpu=1000000, programmer="usbasp", baud=0,
                            desc="ATtiny85 + USBasp (1 MHz, internal clock)"),
}

ALIASES = {
    "mega": "mega2560",
    "promini": "promini-5v",
    "promicro": "promicro-5v",
    "tiny85": "attiny85",
    "atmega328p-old": "nano-old",
}

# avr-gcc __AVR_<Device>__ macro name for each MCU
AVR_DEFINES = {
    "atmega328p": "__AVR_ATmega328P__",
    "atmega328":  "__AVR_ATmega328__",
    "atmega2560": "__AVR_ATmega2560__",
    "atmega32u4": "__AVR_ATmega32U4__",
    "attiny85":   "__AVR_ATtiny85__",
}


# --------------------------------------------------------------- utilities
def fmt_mem(n):
    return f"{n // 1024} KB" if n >= 1024 else f"{n} B"


def fmt_spec(mcu):
    c = CHIPS[mcu]
    return (f"Flash {fmt_mem(c['flash'])}, SRAM {fmt_mem(c['sram'])}, "
            f"EEPROM {fmt_mem(c['eeprom'])}")


def fmt_clock(hz):
    return f"{hz / 1e6:g} MHz"


def uses_serial(programmer):
    return PROGRAMMERS.get(programmer, (115200,))[0] != 0


def default_touch(mcu, programmer):
    return mcu == "atmega32u4" and programmer == "avr109"


def board_define(st):
    """Board macro passed to the compiler (-DBOARD_UNO, -DBOARD_PROMINI_5V...). 
    
    In 'chip' mode (without board) it uses BOARD_CUSTOM. 
    """
    if st["mode"] == "board" and st["board"]:
        return "BOARD_" + st["board"].upper().replace("-", "_")
    return "BOARD_CUSTOM"


def update_vscode_intellisense(st, extra_defines=None):
    """Regenerate .vscode/c_cpp_properties.json to match the current MCU/F_CPU/board.

    Keeps IntelliSense (clangd / ms-vscode.cpptools) in sync with the
    board.mk and sdkconfig configuration so squiggles, completions and
    go-to-definition always reflect the active chip and features.
    """
    mcu = st["mcu"]
    avr_def = AVR_DEFINES.get(mcu, f"__AVR_{mcu}__")
    f_cpu = st["f_cpu"]
    brd = board_define(st)
    defs = [
        avr_def,
        f"F_CPU={f_cpu}UL",
        brd,
    ]
    for d in (extra_defines or []):
        if d not in defs:
            defs.append(d)

    props = {
        "configurations": [
            {
                "name": "AVR-Linux",
                "includePath": [
                    "${workspaceFolder}/sdk/include",
                    "${workspaceFolder}/sdk/boards",
                    "${workspaceFolder}/src",
                    "${workspaceFolder}/examples",
                    "${workspaceFolder}/lib/*/include",
                    "${workspaceFolder}/components/*/include",
                    "${workspaceFolder}/components/*",
                    "/usr/avr/include",
                    "/usr/lib/avr/include",
                ],
                "defines": defs,
                "compilerPath": "/usr/bin/avr-gcc",
                "compilerArgs": [
                    f"-mmcu={mcu}",
                    "-fpack-struct",
                    "-fshort-enums",
                    "-funsigned-bitfields",
                    "-funsigned-char",
                ],
                "cStandard": "gnu11",
                "intelliSenseMode": "linux-gcc-x64",
            }
        ],
        "version": 4,
    }

    os.makedirs(VSCODE_DIR, exist_ok=True)
    with open(VSCODE_CPP, "w") as f:
        json.dump(props, f, indent=2)
        f.write("\n")
    print(f"c_cpp_properties.json updated ({avr_def}, F_CPU={f_cpu}UL, {brd}).")


def detect_ports():
    patterns = ["/dev/ttyUSB*", "/dev/ttyACM*", "/dev/cu.usbserial*",
                "/dev/cu.usbmodem*", "/dev/tty.usbserial*"]
    ports = []
    for p in patterns:
        ports.extend(glob.glob(p))
    return sorted(ports)


def run_make(*args):
    sys.exit(subprocess.call(["make", *args], cwd=ROOT))


# ------------------------------------------------------------------- state
def state_from_chip(mcu):
    prog = CHIPS[mcu]["programmer"]
    return dict(mode="chip", board="", mcu=mcu, f_cpu=CHIPS[mcu]["clocks"][0],
                programmer=prog, baud=PROGRAMMERS[prog][0], port="",
                touch=default_touch(mcu, prog))


def state_from_board(key):
    b = BOARDS[key]
    return dict(mode="board", board=key, mcu=b["mcu"], f_cpu=b["f_cpu"],
                programmer=b["programmer"], baud=b["baud"], port="",
                touch=default_touch(b["mcu"], b["programmer"]))


# ------------------------------------------------------ sdkconfig / Kconfig
def load_kconfig_context():
    """Load Kconfig tree, forced Makefile EXTRA_DEFINES, and resolved values."""
    if not os.path.exists(KCONFIG):
        return None, kconfig.parse_forced_makefile_defines(MAKEFILE), {}
    try:
        tree = kconfig.load_kconfig(KCONFIG, ROOT)
    except kconfig.KconfigError as exc:
        sys.exit(f"Kconfig error: {exc}")
    forced = kconfig.parse_forced_makefile_defines(MAKEFILE)
    sdkcfg = kconfig.load_sdkconfig(SDKCONFIG)
    values = kconfig.resolve_values(tree, sdkcfg, forced)
    return tree, forced, values


def _count_kconfig_summary(tree, values, forced):
    if tree is None:
        return 0, 0
    total = 0
    enabled = 0
    for sym in tree.order:
        if not kconfig.is_visible(sym, values):
            continue
        total += 1
        val = values.get(sym.name, kconfig.zero_default(sym))
        if sym.name in forced:
            enabled += 1
        elif sym.kind == "bool":
            if val:
                enabled += 1
        elif val != kconfig.get_default(sym, values):
            enabled += 1
    return enabled, total


def apply_preset(st, new):
    """Replacement of the board/chip while keeping port and Kconfig values."""
    port = st.get("port", "")
    cfg_vals = st.get("kconfig", {})
    st.clear()
    st.update(new)
    st["port"] = port
    st["kconfig"] = cfg_vals


def read_current():
    cfg = {}
    if os.path.exists(BOARD_MK):
        with open(BOARD_MK) as f:
            for line in f:
                line = line.strip()
                if line.startswith("#") or "=" not in line:
                    continue
                k, v = line.split("=", 1)
                cfg[k.strip()] = v.strip()
    return cfg


def load_state():
    """Reconstructs the state from board.mk (or None)."""
    cfg = read_current()
    if cfg.get("MCU") not in CHIPS:
        return None
    try:
        port = cfg.get("PORT", "")
        return dict(
            mode=cfg.get("CONFIG_MODE", "chip") if cfg.get("CONFIG_MODE") in ("board", "chip") else "chip",
            board=cfg.get("CONFIG_BOARD", "") if cfg.get("CONFIG_BOARD") in BOARDS else "",
            mcu=cfg["MCU"], f_cpu=int(cfg["F_CPU"]),
            programmer=cfg.get("PROGRAMMER", CHIPS[cfg["MCU"]]["programmer"]),
            baud=int(cfg.get("BAUD", "0")),
            port="" if port in ("usb", "auto") else port,
            touch=cfg.get("TOUCH_1200") == "1")
    except (KeyError, ValueError):
        return None


def save_state(st, tree=None, forced=None):
    """Save board.mk, sdkconfig, sdkconfig.mk and IntelliSense config."""
    if tree is None or forced is None:
        loaded_tree, loaded_forced, loaded_vals = load_kconfig_context()
        tree = loaded_tree if tree is None else tree
        forced = loaded_forced if forced is None else forced
        cfg_vals = st.get("kconfig", loaded_vals)
    else:
        cfg_vals = st.get("kconfig")
        if cfg_vals is None:
            cfg_vals = kconfig.resolve_values(tree, kconfig.load_sdkconfig(SDKCONFIG), forced)

    serial = uses_serial(st["programmer"])
    port = st["port"]
    if serial and not port:
        port = "auto"  # detected during the upload process (configure.py upload)
    if not serial:
        port = "usb"
    target = st["board"] if st["mode"] == "board" and st["board"] else st["mcu"]

    lines = [
        "# File generated by tools/configure.py - do not edit manually",
        f"# Target: {target} | {fmt_spec(st['mcu'])}",
        f"TARGET = {target}",
        f"MCU = {st['mcu']}",
        f"F_CPU = {st['f_cpu']}",
        f"BOARD_DEFS = -D{board_define(st)}",
        f"AVRDUDE_PART = {CHIPS[st['mcu']]['part']}",
        f"PROGRAMMER = {st['programmer']}",
        f"PORT = {port}",
        f"BAUD = {st['baud'] if serial else 0}",
        f"TOUCH_1200 = {1 if st['touch'] else 0}",
        f"CONFIG_MODE = {st['mode']}",
        f"CONFIG_BOARD = {st['board']}",
        "",
    ]

    with open(BOARD_MK, "w") as f:
        f.write("\n".join(lines))

    active_macros = []
    if tree is not None:
        flags = kconfig.save_sdkconfig(tree, cfg_vals, forced, SDKCONFIG, SDKCONFIG_MK)
        active_macros = kconfig.active_macros(tree, cfg_vals, forced)
        summary = ", ".join(flags) if flags else "none"
        print(f"sdkconfig and sdkconfig.mk updated (SDKCONFIG_DEFINES: {summary}).")
    else:
        active_macros = [f"{k}={v}" if v is not None else k for k, v in forced.items()]

    update_vscode_intellisense(st, active_macros)
    print(f"board.mk generated for {target} ({st['mcu']} @ {st['f_cpu']} Hz, "
          f"programmer {st['programmer']}, port {port}, {board_define(st)}).")
    print(f"Memory: {fmt_spec(st['mcu'])}")
    print("Next steps: make and make flash")


# ------------------------------------------------------------- menuconfig TUI
FOOT_MAIN = " Arrow keys/jk: move   Enter: edit   S: save and exit   Q/Esc: exit "
FOOT_SUB = " Arrows/jk: move   Enter: select   Esc/Q: go back "


def _put(scr, y, x, text, attr=0):
    import curses
    h, w = scr.getmaxyx()
    if y < 0 or y >= h or x >= w - 1:
        return
    try:
        scr.addnstr(y, x, text, max(0, w - x - 1), attr)
    except curses.error:
        pass


def pick(scr, title, rows, sel=0, footer=FOOT_SUB, hotkeys="", sel_out=None):
    """Navigable list. rows = [(label, value, selectable)].
    Returns ("sel", i) | ("key", c) | ("back", None)."""
    import curses
    selectable = [i for i, r in enumerate(rows) if r[2]]
    if not selectable:
        return ("back", None)
    if sel not in selectable:
        sel = selectable[0]
    top = 0
    while True:
        if sel_out is not None:
            sel_out[0] = sel
        h, w = scr.getmaxyx()
        view = max(1, h - 4)
        if sel < top:
            top = sel
        if sel >= top + view:
            top = sel - view + 1
        scr.erase()
        _put(scr, 0, 0, title.ljust(w), curses.A_REVERSE)
        for i in range(top, min(len(rows), top + view)):
            label, value, ok = rows[i]
            y = 2 + i - top
            if label == "-":
                _put(scr, y, 2, "-" * max(0, w - 6), curses.A_DIM)
                continue
            attr = curses.A_REVERSE if i == sel else (0 if ok else curses.A_DIM)
            _put(scr, y, 0, f"  {label:<26} {value}".ljust(w), attr)
        _put(scr, h - 1, 0, footer.ljust(w), curses.A_DIM)
        scr.refresh()

        ch = scr.getch()
        pos = selectable.index(sel)
        if ch in (curses.KEY_UP, ord("k")):
            sel = selectable[(pos - 1) % len(selectable)]
        elif ch in (curses.KEY_DOWN, ord("j")):
            sel = selectable[(pos + 1) % len(selectable)]
        elif ch == curses.KEY_HOME:
            sel = selectable[0]
        elif ch == curses.KEY_END:
            sel = selectable[-1]
        elif ch in (10, 13, curses.KEY_ENTER, curses.KEY_RIGHT, ord(" ")):
            return ("sel", sel)
        elif ch == 27:
            return ("back", None)
        elif 0 <= ch < 256 and chr(ch).lower() in hotkeys:
            return ("key", chr(ch).lower())
        elif ch in (curses.KEY_LEFT, ord("q"), ord("Q")):
            return ("back", None)


def choose(scr, title, options, current=0):
    """options = [(label, detail)] -> chosen index or None."""
    rows = [(l, d, True) for l, d in options]
    kind, val = pick(scr, f" {title} ", rows, current)
    return val if kind == "sel" else None


def text_input(scr, title, prompt, initial=""):
    import curses
    buf = list(initial)
    curses.curs_set(1)
    try:
        while True:
            h, w = scr.getmaxyx()
            scr.erase()
            _put(scr, 0, 0, f" {title} ".ljust(w), curses.A_REVERSE)
            _put(scr, 2, 2, prompt)
            _put(scr, 4, 2, "> " + "".join(buf))
            _put(scr, h - 1, 0, " Enter: confirm   Esc: cancel ".ljust(w), curses.A_DIM)
            scr.move(4, min(4 + len(buf), max(0, w - 2)))
            scr.refresh()
            ch = scr.get_wch()
            if ch in ("\n", "\r", curses.KEY_ENTER):
                return "".join(buf).strip()
            if ch == "\x1b":
                return None
            if ch in (curses.KEY_BACKSPACE, "\x7f", "\b"):
                if buf:
                    buf.pop()
            elif isinstance(ch, str) and ch.isprintable():
                buf.append(ch)
    finally:
        curses.curs_set(0)


def message(scr, text):
    import curses
    h, w = scr.getmaxyx()
    scr.erase()
    _put(scr, 0, 0, " Notice ".ljust(w), curses.A_REVERSE)
    _put(scr, 2, 2, text)
    _put(scr, 4, 2, "Press any key...", curses.A_DIM)
    scr.refresh()
    scr.getch()


def confirm(scr, text):
    import curses
    h, w = scr.getmaxyx()
    scr.erase()
    _put(scr, 0, 0, " Confirm ".ljust(w), curses.A_REVERSE)
    _put(scr, 2, 2, text + " (y/N)")
    scr.refresh()
    return scr.getch() in (ord("y"), ord("Y"))


def main_rows(st, tree=None, forced=None):
    rows, acts = [], []
    forced = forced or {}
    cfg_vals = st.get("kconfig", {})

    def add(label, value, act=None):
        rows.append((label, value, act is not None))
        acts.append(act)

    add("Selection method",
        "Development board" if st["mode"] == "board" else "AVR chip", "mode")
    if st["mode"] == "board":
        b = BOARDS.get(st["board"])
        add("Board", b["desc"] if b else "(none - select)", "board")
        add("Chip", st["mcu"])
    else:
        add("AVR chip", st["mcu"], "chip")
    add("Memory", fmt_spec(st["mcu"]))
    add("-", "")
    add("Clock (F_CPU)", f"{fmt_clock(st['f_cpu'])}  ({st['f_cpu']} Hz)", "clock")
    add("Programmer (avrdude -c)", st["programmer"], "prog")
    if uses_serial(st["programmer"]):
        add("Upload baud rate", str(st["baud"]), "baud")
        add("Serial port", st["port"] or "Automatic (detected on upload)", "port")
    else:
        add("Upload baud rate", "n/a (USB)")
        add("Serial port", "n/a (USB)")
    add("1200-bps touch", "[x]" if st["touch"] else "[ ]", "touch")
    add("-", "")
    if tree is not None and tree.order:
        active_cnt, total_cnt = _count_kconfig_summary(tree, cfg_vals, forced)
        add("SDK configuration (Kconfig)", f"{active_cnt}/{total_cnt} customized  ->", "kconfig")
    else:
        add("SDK configuration (Kconfig)", "(Kconfig not found)")
    add("-", "")
    add("Save and exit", "", "save")
    add("Exit without saving", "", "quit")
    return rows, acts


def edit_board(scr, st):
    keys = list(BOARDS)
    opts = [(BOARDS[k]["desc"], f"{BOARDS[k]['mcu']} @ {fmt_clock(BOARDS[k]['f_cpu'])}")
            for k in keys]
    cur = keys.index(st["board"]) if st["board"] in keys else 0
    i = choose(scr, "Development board", opts, cur)
    if i is None:
        return False
    apply_preset(st, state_from_board(keys[i]))
    return True


def edit_chip(scr, st):
    keys = list(CHIPS)
    opts = [(k, fmt_spec(k)) for k in keys]
    i = choose(scr, "AVR chip", opts, keys.index(st["mcu"]))
    if i is None:
        return False
    apply_preset(st, state_from_chip(keys[i]))
    return True


def edit_clock(scr, st):
    clocks = list(CHIPS[st["mcu"]]["clocks"])
    if st["f_cpu"] not in clocks:
        clocks.insert(0, st["f_cpu"])
    opts = [(fmt_clock(c), f"{c} Hz") for c in clocks] + [("Other value...", "type in Hz")]
    cur = clocks.index(st["f_cpu"])
    i = choose(scr, "Clock (F_CPU)", opts, cur)
    if i is None:
        return
    if i < len(clocks):
        st["f_cpu"] = clocks[i]
        return
    raw = text_input(scr, "Clock (F_CPU)", "Frequency in Hz (e.g.: 16000000):", str(st["f_cpu"]))
    if raw is None:
        return
    if raw.isdigit() and int(raw) >= 1000:
        st["f_cpu"] = int(raw)
    else:
        message(scr, "Invalid value (use Hz, e.g.: 16000000).")


def edit_prog(scr, st):
    keys = list(PROGRAMMERS)
    opts = [(k, PROGRAMMERS[k][1]) for k in keys]
    cur = keys.index(st["programmer"]) if st["programmer"] in keys else 0
    i = choose(scr, "Programmer (avrdude -c)", opts, cur)
    if i is None:
        return
    st["programmer"] = keys[i]
    st["baud"] = PROGRAMMERS[keys[i]][0]
    st["touch"] = default_touch(st["mcu"], keys[i])


def edit_baud(scr, st):
    opts = [(str(b), "") for b in BAUDS] + [("Other value...", "type in")]
    cur = BAUDS.index(st["baud"]) if st["baud"] in BAUDS else 0
    i = choose(scr, "Upload baud rate", opts, cur)
    if i is None:
        return
    if i < len(BAUDS):
        st["baud"] = BAUDS[i]
        return
    raw = text_input(scr, "Upload baud rate", "Baud rate:", str(st["baud"]))
    if raw is not None:
        if raw.isdigit() and int(raw) > 0:
            st["baud"] = int(raw)
        else:
            message(scr, "Invalid value.")


def edit_port(scr, st):
    ports = detect_ports()
    found = ", ".join(ports) if ports else "no port detected right now"
    opts = ([("Automatic", f"detected on upload ({found})")]
            + [(p, "detected") for p in ports]
            + [("Other...", "type the path")])
    if not st["port"]:
        cur = 0
    elif st["port"] in ports:
        cur = 1 + ports.index(st["port"])
    else:
        cur = len(opts) - 1
    i = choose(scr, "Serial port", opts, cur)
    if i is None:
        return
    if i == 0:
        st["port"] = ""
    elif i <= len(ports):
        st["port"] = ports[i - 1]
    else:
        raw = text_input(scr, "Serial port", "Port path (e.g.: /dev/ttyUSB0):",
                         st["port"] or "/dev/ttyUSB0")
        if raw:
            st["port"] = raw


def _show_kconfig_help(scr, title, body):
    import curses
    h, w = scr.getmaxyx()
    scr.erase()
    _put(scr, 0, 0, f" Help: {title} ".ljust(w), curses.A_REVERSE)
    lines = (body or "No help available for this option.").splitlines()
    for i, line in enumerate(lines[:max(1, h - 5)]):
        _put(scr, 2 + i, 2, line)
    _put(scr, h - 1, 0, " Press any key to return ".ljust(w), curses.A_DIM)
    scr.refresh()
    scr.getch()


def _menu_has_visible_items(menu, values):
    for item in menu.items:
        if isinstance(item, kconfig.Menu):
            if _menu_has_visible_items(item, values):
                return True
        elif isinstance(item, kconfig.Choice):
            if any(kconfig.is_visible(s, values) for s in item.symbols):
                return True
        elif isinstance(item, kconfig.Symbol):
            if kconfig.is_visible(item, values):
                return True
    return False


def _edit_kconfig_choice(scr, choice, values, forced):
    visible = [s for s in choice.symbols if kconfig.is_visible(s, values)]
    if not visible:
        return
    cur = next((i for i, s in enumerate(visible) if values.get(s.name)), 0)
    opts = [(s.prompt or s.name, s.name) for s in visible]
    idx = choose(scr, choice.prompt or choice.name or "Select option", opts, cur)
    if idx is None:
        return
    chosen = visible[idx]
    if any(s.name in forced for s in visible) and chosen.name not in forced:
        message(scr, "An option in this choice is forced by EXTRA_DEFINES in Makefile.")
        return
    for s in choice.symbols:
        values[s.name] = (s is chosen)


def _format_symbol_row(sym, values, forced):
    val = values.get(sym.name, kconfig.zero_default(sym))
    is_forced = sym.name in forced
    if sym.kind == "bool":
        mark = "[x]" if (is_forced or val) else "[ ]"
        label = f"{mark} {sym.prompt or sym.name}"
        detail = f"{sym.name} (forced in EXTRA_DEFINES)" if is_forced else sym.name
        return label, detail
    if sym.kind == "string":
        label = f"({kconfig.format_value(sym, val)}) {sym.prompt or sym.name}"
    else:
        rng = kconfig.get_range(sym, values)
        rng_txt = f" [{kconfig.format_value(sym, rng[0])}..{kconfig.format_value(sym, rng[1])}]" if rng else ""
        label = f"({kconfig.format_value(sym, val)}) {sym.prompt or sym.name}"
        detail = f"{sym.name}{rng_txt}" + (" (forced in EXTRA_DEFINES)" if is_forced else "")
        return label, detail
    detail = f"{sym.name}" + (" (forced in EXTRA_DEFINES)" if is_forced else "")
    return label, detail


def edit_kconfig_menu(scr, menu, values, forced):
    """Navigate a Kconfig Menu recursively in the curses TUI."""
    sel = 0
    footer = " Arrows/jk: move   Enter/Space: edit/toggle   ?: help   Esc/Q: back "
    while True:
        rows = []
        items = []
        for item in menu.items:
            if isinstance(item, kconfig.Menu):
                if not _menu_has_visible_items(item, values):
                    continue
                rows.append((f"{item.title}  --->", "", True))
                items.append(item)
            elif isinstance(item, kconfig.Choice):
                visible = [s for s in item.symbols if kconfig.is_visible(s, values)]
                if not visible:
                    continue
                active = next((s for s in visible if values.get(s.name)), visible[0])
                rows.append((f"{item.prompt or item.name}", f"({active.prompt or active.name})  --->", True))
                items.append(item)
            elif isinstance(item, kconfig.Symbol):
                if not kconfig.is_visible(item, values):
                    continue
                label, detail = _format_symbol_row(item, values, forced)
                rows.append((label, detail, True))
                items.append(item)
            elif isinstance(item, kconfig.Comment):
                if all(kconfig.eval_expr(e, values) for e in item.depends):
                    rows.append((f"*** {item.text} ***", "", False))
                    items.append(item)

        if not any(r[2] for r in rows):
            message(scr, f"No visible options in '{menu.title}'.")
            return

        sel_box = [sel]
        kind, val = pick(scr, f" {menu.title} ", rows, sel, footer, hotkeys="?h", sel_out=sel_box)
        sel = sel_box[0]
        if kind == "back":
            return
        if kind == "key":
            target = items[sel]
            if isinstance(target, (kconfig.Symbol, kconfig.Choice)):
                title = target.name if isinstance(target, kconfig.Symbol) else (target.prompt or target.name)
                _show_kconfig_help(scr, title, target.help_text)
            continue

        sel = val
        target = items[sel]
        if isinstance(target, kconfig.Menu):
            edit_kconfig_menu(scr, target, values, forced)
        elif isinstance(target, kconfig.Choice):
            _edit_kconfig_choice(scr, target, values, forced)
        elif isinstance(target, kconfig.Symbol):
            if target.name in forced:
                message(scr, f"{target.name} is forced in EXTRA_DEFINES in Makefile.")
                continue
            if target.kind == "bool":
                values[target.name] = not values.get(target.name, False)
            else:
                cur_str = kconfig.format_value(target, values.get(target.name, kconfig.zero_default(target)))
                rng = kconfig.get_range(target, values)
                prompt = f"{target.name}"
                if rng is not None:
                    prompt += f" ({kconfig.format_value(target, rng[0])}..{kconfig.format_value(target, rng[1])})"
                if target.help_text:
                    prompt += " - press Esc to cancel"
                raw = text_input(scr, target.prompt or target.name, prompt + ":", cur_str)
                if raw is None:
                    continue
                ok, parsed = kconfig.parse_value(target, raw, values)
                if ok:
                    values[target.name] = parsed
                else:
                    message(scr, parsed)


def _ui(scr, st, tree, forced):
    import curses
    curses.curs_set(0)
    scr.keypad(True)
    orig = dict(st)
    orig["kconfig"] = dict(st.get("kconfig", {}))
    sel = 0
    while True:
        rows, acts = main_rows(st, tree, forced)
        kind, val = pick(scr, " AVR Lite SDK - menuconfig ", rows, sel, FOOT_MAIN, hotkeys="sq")
        action = None
        if kind == "sel":
            sel, action = val, acts[val]
        elif kind == "key":
            action = "save" if val == "s" else "quit"
        else:
            action = "quit"

        if action == "mode":
            i = choose(scr, "Selection method",
                       [("Development board", "Uno, Nano, Mega, Leonardo, Pro Micro..."),
                        ("AVR chip", "atmega328p, atmega2560, atmega32u4, attiny85")],
                       0 if st["mode"] == "board" else 1)
            if i == 0 and st["mode"] != "board":
                prev = dict(st)
                st["mode"] = "board"
                if not st["board"] and not edit_board(scr, st):
                    st.clear()
                    st.update(prev)
            elif i == 1 and st["mode"] != "chip":
                st["mode"], st["board"] = "chip", ""
        elif action == "board":
            edit_board(scr, st)
        elif action == "chip":
            edit_chip(scr, st)
        elif action == "clock":
            edit_clock(scr, st)
        elif action == "prog":
            edit_prog(scr, st)
        elif action == "baud":
            edit_baud(scr, st)
        elif action == "port":
            edit_port(scr, st)
        elif action == "touch":
            st["touch"] = not st["touch"]
        elif action == "kconfig":
            if tree is not None:
                edit_kconfig_menu(scr, tree.root, st.setdefault("kconfig", {}), forced)
        elif action == "save":
            if st["mode"] == "board" and not st["board"]:
                message(scr, "Select a board before saving.")
                continue
            return True
        elif action == "quit":
            if st == orig or confirm(scr, "Discard changes?"):
                return False


# ------------------------------------------------- fallback without curses / without TTY
def _text_kconfig_menu(menu, values, forced, indent=0):
    pad = "  " * indent
    for item in menu.items:
        if isinstance(item, kconfig.Menu):
            if not _menu_has_visible_items(item, values):
                continue
            print(f"\n{pad}[{item.title}]")
            _text_kconfig_menu(item, values, forced, indent + 1)
        elif isinstance(item, kconfig.Choice):
            visible = [s for s in item.symbols if kconfig.is_visible(s, values)]
            if not visible:
                continue
            cur = next((i for i, s in enumerate(visible, 1) if values.get(s.name)), 1)
            print(f"{pad}{item.prompt or item.name}:")
            for i, s in enumerate(visible, 1):
                print(f"{pad}  {i}) {s.prompt or s.name} ({s.name})")
            raw = input(f"{pad}Choice [{cur}]: ").strip()
            if raw.isdigit() and 1 <= int(raw) <= len(visible):
                chosen = visible[int(raw) - 1]
                for s in item.symbols:
                    values[s.name] = (s is chosen)
        elif isinstance(item, kconfig.Symbol):
            if not kconfig.is_visible(item, values):
                continue
            if item.name in forced:
                print(f"{pad}[x] {item.name} (forced in EXTRA_DEFINES)")
                continue
            cur = values.get(item.name, kconfig.zero_default(item))
            if item.kind == "bool":
                cur_ch = "y" if cur else "n"
                r = input(f"{pad}{item.prompt or item.name} ({item.name})? [y/n, default={cur_ch}]: ").strip().lower()
                if r in ("y", "yes", "1"):
                    values[item.name] = True
                elif r in ("n", "no", "0"):
                    values[item.name] = False
            else:
                cur_str = kconfig.format_value(item, cur)
                rng = kconfig.get_range(item, values)
                rng_txt = f" [{kconfig.format_value(item, rng[0])}..{kconfig.format_value(item, rng[1])}]" if rng else ""
                while True:
                    r = input(f"{pad}{item.prompt or item.name} ({item.name}){rng_txt} [{cur_str}]: ").strip()
                    if not r:
                        break
                    ok, parsed = kconfig.parse_value(item, r, values)
                    if ok:
                        values[item.name] = parsed
                        break
                    print(f"{pad}  {parsed}")


def text_menu(st, tree=None, forced=None):
    forced = forced or {}
    print("Selection method:\n  1) Development board\n  2) AVR chip")
    while True:
        raw = input("Number [1]: ").strip() or "1"
        if raw in ("1", "2"):
            break
    if raw == "1":
        keys = list(BOARDS)
        for i, k in enumerate(keys, 1):
            b = BOARDS[k]
            print(f"  {i:2d}) {k:16s} {b['desc']}  [{fmt_spec(b['mcu'])}]")
        while True:
            r = input("Board (number or name): ").strip().lower()
            r = ALIASES.get(r, r)
            if r.isdigit() and 1 <= int(r) <= len(keys):
                r = keys[int(r) - 1]
            if r in BOARDS:
                apply_preset(st, state_from_board(r))
                break
            print("Invalid option.")
    else:
        keys = list(CHIPS)
        for i, k in enumerate(keys, 1):
            print(f"  {i}) {k:12s} {fmt_spec(k)}")
        while True:
            r = input("Chip (number or name): ").strip().lower()
            if r.isdigit() and 1 <= int(r) <= len(keys):
                r = keys[int(r) - 1]
            if r in CHIPS:
                apply_preset(st, state_from_chip(r))
                break
            print("Invalid option.")

    clocks = CHIPS[st["mcu"]]["clocks"]
    print("Clock: " + ", ".join(f"{i}) {fmt_clock(c)}" for i, c in enumerate(clocks, 1)))
    r = input(f"Number or Hz [{st['f_cpu']}]: ").strip()
    if r.isdigit():
        n = int(r)
        st["f_cpu"] = clocks[n - 1] if 1 <= n <= len(clocks) else (n if n >= 1000 else st["f_cpu"])
    if uses_serial(st["programmer"]):
        ports = detect_ports()
        if ports:
            print("Detected ports:", ", ".join(ports))
        r = input("Serial port (Enter or 'auto' = detect on upload): ").strip()
        st["port"] = "" if r.lower() in ("", "auto") else r
    if tree is not None and tree.order:
        print(f"\n--- {tree.title} ---")
        _text_kconfig_menu(tree.root, st.setdefault("kconfig", {}), forced)
    return True


# ------------------------------------------------------------------ commands
def _print_kconfig_tree(menu, values, forced, indent=0):
    pad = "  " * indent
    for item in menu.items:
        if isinstance(item, kconfig.Menu):
            if not _menu_has_visible_items(item, values):
                continue
            print(f"{pad}{item.title}:")
            _print_kconfig_tree(item, values, forced, indent + 1)
        elif isinstance(item, kconfig.Choice):
            for sym in item.symbols:
                if not kconfig.is_visible(sym, values):
                    continue
                mark = "y" if values.get(sym.name) else "n"
                tag = " (forced in EXTRA_DEFINES)" if sym.name in forced else ""
                print(f"{pad}[{mark}] {sym.name}{tag}")
        elif isinstance(item, kconfig.Symbol):
            if not kconfig.is_visible(item, values):
                continue
            val = values.get(item.name, kconfig.zero_default(item))
            is_forced = item.name in forced
            tag = " (forced in EXTRA_DEFINES)" if is_forced else ""
            if item.kind == "bool":
                mark = "y" if (is_forced or val) else "n"
                print(f"{pad}[{mark}] {item.name}{tag}")
            else:
                dflt = kconfig.get_default(item, values)
                non_dflt = "" if val == dflt or is_forced else " (modified)"
                print(f"{pad}{item.name} = {kconfig.format_value(item, val)}{non_dflt}{tag}")


def cmd_list(_):
    print("Development boards:")
    for k, b in BOARDS.items():
        print(f"  {k:16s} {b['desc']}  ({b['mcu']} @ {fmt_clock(b['f_cpu'])})")
    print("\nAVR chips:")
    for k in CHIPS:
        print(f"  {k:16s} {fmt_spec(k)}")
    print("\nAliases:", ", ".join(f"{a}->{t}" for a, t in ALIASES.items()))


def cmd_ports(_):
    ports = detect_ports()
    print("\n".join(ports) if ports else "No serial port found.")


def cmd_show(_):
    cfg = read_current()
    if not cfg:
        print("No configuration. Run: ./setup.sh  (or tools/configure.py menuconfig)")
        return
    for k, v in cfg.items():
        print(f"{k:13s} = {v}")
    if cfg.get("MCU") in CHIPS:
        print(f"{'MEMORY':13s} = {fmt_spec(cfg['MCU'])}")
    tree, forced, values = load_kconfig_context()
    if tree is not None and tree.order:
        print(f"\n{tree.title} (Kconfig):")
        _print_kconfig_tree(tree.root, values, forced, indent=1)
        flags = kconfig.active_flags(tree, values, forced)
        print(f"\nSDKCONFIG_DEFINES = {' '.join(flags) if flags else '(none)'}")


def cmd_menuconfig(_):
    tree, forced, values = load_kconfig_context()
    st = load_state() or state_from_board("uno")
    st["kconfig"] = values
    interactive = sys.stdin.isatty() and sys.stdout.isatty()
    saved = False
    if interactive:
        try:
            import curses
            os.environ.setdefault("ESCDELAY", "25")
            saved = curses.wrapper(_ui, st, tree, forced)
        except ImportError:
            print("curses unavailable; using text menu.")
            saved = text_menu(st, tree, forced)
    else:
        saved = text_menu(st, tree, forced)
    if saved:
        save_state(st, tree, forced)
    else:
        print("No changes saved.")


def cmd_set(args):
    if not args.target:
        return cmd_menuconfig(args)
    name = ALIASES.get(args.target.lower(), args.target.lower())
    if name in BOARDS:
        st = state_from_board(name)
    elif name in CHIPS:
        st = state_from_chip(name)
    else:
        sys.exit(f"Unknown target: {args.target}. Use './configure.py list'.")
    if args.programmer:
        if args.programmer not in PROGRAMMERS:
            sys.exit(f"Unknown programmer. Options: {', '.join(PROGRAMMERS)}")
        st["programmer"] = args.programmer
        st["baud"] = PROGRAMMERS[args.programmer][0]
        st["touch"] = default_touch(st["mcu"], args.programmer)
    if args.fcpu:
        st["f_cpu"] = args.fcpu
    if args.baud:
        st["baud"] = args.baud
    if args.port:
        st["port"] = "" if args.port.lower() == "auto" else args.port
    tree, forced, values = load_kconfig_context()
    st["kconfig"] = values
    save_state(st, tree, forced)


def touch_1200(port):
    """Opens the port at 1200 bps and closes it: puts Leonardo/Pro Micro into the bootloader."""
    try:
        import serial  # pyserial
        s = serial.Serial(port, 1200)
        s.dtr = False
        s.close()
    except ImportError:
        import termios
        fd = os.open(port, os.O_RDWR | os.O_NOCTTY)
        attrs = termios.tcgetattr(fd)
        attrs[4] = attrs[5] = termios.B1200
        termios.tcsetattr(fd, termios.TCSANOW, attrs)
        os.close(fd)


def cmd_touch(args):
    port = args.port
    print(f"1200-bps touch on {port}...")
    try:
        touch_1200(port)
    except Exception as e:  # noqa: BLE001
        sys.exit(f"Touch failed: {e}")
    # wait for the port to disappear and come back (bootloader re-enumerates)
    time.sleep(1.0)
    deadline = time.time() + 8
    while time.time() < deadline and not os.path.exists(port):
        time.sleep(0.2)
    time.sleep(0.5)
    if not os.path.exists(port):
        print(f"Warning: {port} did not come back; the bootloader may have a different name. "
              "Check with './configure.py ports' and reconfigure the port.")


def pick_port():
    """Automatic serial port: the first one detected (warns if there are several)."""
    ports = detect_ports()
    if not ports:
        sys.exit("No serial port detected. Connect the board, or set the "
                 "port in 'tools/configure.py menuconfig'.")
    if len(ports) > 1:
        print(f"Several ports detected: {', '.join(ports)}. Using {ports[0]}.")
    return ports[0]


def wait_port_after_touch(before, timeout=8):
    """After the 1200-bps touch the bootloader re-enumerates; wait for the port to return."""
    time.sleep(1.0)
    deadline = time.time() + timeout
    while time.time() < deadline:
        ports = detect_ports()
        new = [p for p in ports if p not in before]
        if new or ports:
            time.sleep(0.5)
            ports = detect_ports()
            new = [p for p in ports if p not in before]
            return (new or ports)[0] if ports else None
        time.sleep(0.2)
    return None


def cmd_upload(args):
    """Flashes the .hex with avrdude: resolves the automatic port and does the touch if needed."""
    cfg = read_current()
    if cfg.get("MCU") not in CHIPS:
        sys.exit("No configuration. Run: ./setup.sh  (or tools/configure.py menuconfig)")
    prog = cfg["PROGRAMMER"]
    cmd = ["avrdude", "-p", cfg["AVRDUDE_PART"], "-c", prog]
    if uses_serial(prog):
        port = cfg.get("PORT", "auto")
        auto = port in ("", "auto")
        if auto:
            port = pick_port()
        if cfg.get("TOUCH_1200") == "1":
            before = set(detect_ports())
            print(f"1200-bps touch on {port}...")
            try:
                touch_1200(port)
            except Exception as e:  # noqa: BLE001
                sys.exit(f"Touch failed: {e}")
            new = wait_port_after_touch(before)
            if auto:
                if not new:
                    sys.exit("The bootloader port did not appear. Try again.")
                port = new
            elif not os.path.exists(port):
                print(f"Warning: {port} did not come back; the bootloader may have a different name.")
        cmd += ["-P", port]
        if cfg.get("BAUD", "0") != "0":
            cmd += ["-b", cfg["BAUD"]]
    cmd += ["-U", f"flash:w:{args.hex}:i"]
    print(" ".join(cmd))
    sys.exit(subprocess.call(cmd, cwd=ROOT))


def _open_serial_termios(port, baud):
    import termios
    baud_const = getattr(termios, f"B{baud}", None)
    if baud_const is None:
        sys.exit(f"Unsupported baud rate for termios: {baud}. Install pyserial or use a standard baud.")
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    attrs = termios.tcgetattr(fd)
    attrs[0] = 0  # iflag: raw input
    attrs[1] = 0  # oflag: raw output
    attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL  # cflag: 8N1
    attrs[3] = 0  # lflag: non-canonical, no echo
    attrs[4] = baud_const
    attrs[5] = baud_const
    termios.tcsetattr(fd, termios.TCSANOW, attrs)
    termios.tcflush(fd, termios.TCIFLUSH)
    return fd


def _iter_serial_lines(port, baud, timeout):
    """Yield decoded lines from serial port using pyserial or termios fallback."""
    deadline = (time.time() + timeout) if timeout and timeout > 0 else None
    try:
        import serial  # pyserial
        ser = serial.Serial(port, baud, timeout=0.1)
        try:
            buf = b""
            while True:
                if deadline and time.time() > deadline:
                    raise TimeoutError()
                chunk = ser.read(256)
                if chunk:
                    buf += chunk
                    while b"\n" in buf:
                        line, buf = buf.split(b"\n", 1)
                        yield line.decode("utf-8", errors="replace").rstrip("\r")
        finally:
            ser.close()
    except ImportError:
        import select
        fd = _open_serial_termios(port, baud)
        try:
            buf = b""
            while True:
                if deadline and time.time() > deadline:
                    raise TimeoutError()
                wait = 0.1 if not deadline else min(0.1, max(0.01, deadline - time.time()))
                r, _, _ = select.select([fd], [], [], wait)
                if r:
                    chunk = os.read(fd, 256)
                    if chunk:
                        buf += chunk
                        while b"\n" in buf:
                            line, buf = buf.split(b"\n", 1)
                            yield line.decode("utf-8", errors="replace").rstrip("\r")
        finally:
            os.close(fd)


def cmd_monitor(args):
    """Opens the serial monitor, optionally waiting for a Unity test summary."""
    import re
    cfg = read_current()
    port = args.port or cfg.get("PORT", "auto")
    if port in ("", "auto", "usb"):
        port = pick_port()
    baud = args.baud
    timeout = args.timeout if args.test else 0
    print(f"--- Serial monitor on {port} @ {baud} baud (Ctrl+C to exit) ---", flush=True)

    summary_re = re.compile(r"(\d+)\s+Tests\s+(\d+)\s+Failures\s+(\d+)\s+Ignored")
    failures = None
    try:
        for line in _iter_serial_lines(port, baud, timeout):
            print(line, flush=True)
            if args.test:
                if failures is not None:
                    # Printed the trailing OK / FAIL line right after summary
                    sys.exit(0 if failures == 0 else 1)
                m = summary_re.search(line)
                if m:
                    failures = int(m.group(2))
    except TimeoutError:
        if failures is not None:
            sys.exit(0 if failures == 0 else 1)
        print(f"Timeout ({timeout}s) waiting for Unity test summary on {port}.", file=sys.stderr)
        sys.exit(2)
    except KeyboardInterrupt:
        print("\nMonitor closed.")
        sys.exit(0)


def main():
    p = argparse.ArgumentParser(description="AVR Lite SDK configurator (Step 1)")
    sub = p.add_subparsers(dest="cmd", required=True)

    sub.add_parser("list").set_defaults(fn=cmd_list)
    sub.add_parser("ports").set_defaults(fn=cmd_ports)
    sub.add_parser("show").set_defaults(fn=cmd_show)
    sub.add_parser("menuconfig").set_defaults(fn=cmd_menuconfig)

    s = sub.add_parser("set")
    s.add_argument("target", nargs="?", help="board or chip (without argument opens menuconfig)")
    s.add_argument("--port")
    s.add_argument("--fcpu", type=int)
    s.add_argument("--baud", type=int)
    s.add_argument("--programmer")
    s.set_defaults(fn=cmd_set)

    u = sub.add_parser("upload", help="flash the .hex (used by 'make flash')")
    u.add_argument("hex")
    u.set_defaults(fn=cmd_upload)

    t = sub.add_parser("touch")
    t.add_argument("port")
    t.set_defaults(fn=cmd_touch)

    m = sub.add_parser("monitor", help="open serial monitor (used by 'make monitor' / 'make test')")
    m.add_argument("--port", help="serial port (defaults to board.mk PORT or auto)")
    m.add_argument("--baud", type=int, default=9600, help="serial baud rate (default: 9600)")
    m.add_argument("--test", action="store_true", help="exit automatically after Unity summary")
    m.add_argument("--timeout", type=float, default=15.0, help="timeout in seconds for --test (default: 15)")
    m.set_defaults(fn=cmd_monitor)

    for name in ("build", "flash", "clean", "size"):
        sub.add_parser(name).set_defaults(fn=lambda a, n=name: run_make("all" if n == "build" else n))

    args = p.parse_args()
    try:
        args.fn(args)
    except (KeyboardInterrupt, EOFError):
        print("\nCancelled.")
        sys.exit(130)


if __name__ == "__main__":
    main()