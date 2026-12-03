#!/usr/bin/env python3
"""keymap からチートシート(HTML)を生成する。

使い方:  python3 scripts/cheatsheet.py
出力:    keymap-cheatsheet.html（git管理外）

標準ライブラリのみで動く。出力は生成先のパス1行だけにしている
（AIエージェントのコンテキストを圧迫しないため）。
"""

import html
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEYMAP = ROOT / "config" / "zitaotech_q10.keymap"
LAYOUT = ROOT / "config" / "boards" / "arm" / "zitaotech_q10" / "zitaotech_q10-layouts.dtsi"
OUT = ROOT / "keymap-cheatsheet.html"

# 物理キーの呼び名（keymap の並び順）。上部の4キーは手元の刻印に合わせて ○△×□ と呼ぶ。
PHYSICAL_NAMES = {0: "肩L", 1: "肩R", 2: "○", 3: "△", 4: "パッド", 5: "×", 6: "□"}

LAYER_TITLES = {
    "default_layer": "デフォルト（Mac / 共通）",
    "layer_1": "レイヤー1（記号・数字）",
    "layer_2": "レイヤー2（矢印・記号・BT・バックライト）",
    "layer_3": "レイヤー3（設定。レイヤー1で Lの下を2回押し）",
    "iphone_layer": "iPhone 上書き（BLEプロファイル0・デフォルト中のみ自動で有効）",
}

KEY_LABELS = {
    "SPACE": "Space", "BSPC": "⌫", "ENTER": "⏎", "TAB": "Tab", "ESC": "Esc", "DEL": "Del",
    "LSHFT": "Shift", "RSHFT": "Shift", "LCTRL": "Ctrl", "RCTRL": "Ctrl",
    "LALT": "Opt", "RALT": "Opt", "LGUI": "Cmd", "RGUI": "Cmd", "CLCK": "Caps",
    "UP": "↑", "DOWN": "↓", "LEFT": "←", "RIGHT": "→",
    "HASH": "#", "STAR": "*", "SLASH": "/", "COLON": ":", "SEMI": ";", "APOS": "'",
    "DQT": '"', "QMARK": "?", "EXCL": "!", "COMMA": ",", "DOT": ".", "UNDER": "_",
    "MINUS": "-", "PLUS": "+", "AT": "@", "LBKT": "[", "RBKT": "]", "LPAR": "(",
    "RPAR": ")", "LBRC": "{", "RBRC": "}", "LT": "<", "GT": ">", "PIPE": "|",
    "BSLH": "\\", "AMPS": "&", "CARET": "^", "DLLR": "$", "KP_EQUAL": "=",
    "C_VOL_UP": "Vol+", "C_VOL_DN": "Vol−", "C_MUTE": "Mute", "C_AC_SEARCH": "検索",
    "PSCRN": "PrtSc", "K_BACK": "Back", "GRAVE": "`", "LANG1": "かな", "LANG2": "英数",
    "LCLK": "左クリック", "RCLK": "右クリック", "MCLK": "中クリック",
    "SCRL_UP": "スクロール↑", "SCRL_DOWN": "スクロール↓",
}

LAYER_DEFINES = {}  # "LAYER1" -> 1 など（keymap の #define から取得）
LAYER_NAMES = {}    # 1 -> "LAYER1"


def key(code):
    code = code.strip()
    m = re.fullmatch(r"N(\d)", code)
    if m:
        return m.group(1)
    m = re.fullmatch(r"F(\d+)", code)
    if m:
        return code
    m = re.fullmatch(r"(LG|LA|LC|LS)\((.+)\)", code)
    if m:
        mod = {"LG": "Cmd+", "LA": "Opt+", "LC": "Ctrl+", "LS": "Shift+"}[m.group(1)]
        return mod + key(m.group(2))
    return KEY_LABELS.get(code, code)


def layer_name(arg):
    if arg == "DEFAULT":
        return "デフォルト"
    if arg in LAYER_DEFINES:
        return arg.replace("LAYER", "レイヤー")
    if arg.isdigit():
        return LAYER_NAMES.get(int(arg), arg)
    return arg


def describe(binding, behaviors):
    """1キー分のバインディングを (表示文字列, 種類) にする。"""
    parts = binding.split()
    name, args = parts[0].lstrip("&"), parts[1:]
    if name == "trans":
        return "", "trans"
    if name == "none":
        return "", "none"
    if name == "kp":
        return key(args[0]), "key"
    if name == "sk":
        return f"{key(args[0])}（次の1キーに付く）", "mod"
    if name == "mkp":
        return key(args[0]), "mouse"
    if name == "msc":
        return key(args[0]), "mouse"
    if name == "mt":
        return f"{key(args[1])} / 長押し {key(args[0])}", "key"
    if name == "to":
        return f"→ {layer_name(args[0])}", "layer"
    if name == "sl":
        return f"次の1キーだけ {layer_name(args[0])}", "layer"
    if name == "bt":
        if args[0] == "BT_SEL":
            label = {"0": "（iPhone）", "1": "（Mac）"}.get(args[1], "")
            return f"BT {args[1]}{label}", "system"
        return args[0].replace("BT_", "BT "), "system"
    if name == "out":
        return args[0].replace("OUT_", "出力 "), "system"
    if name in ("bl", "rgb_ug", "ext_power"):
        return " ".join(args).replace("_", " "), "system"
    if name == "tpc":
        return {
            "TPC_CURSOR_DEC": "カーソル遅く", "TPC_CURSOR_INC": "カーソル速く",
            "TPC_SCROLL_DEC": "スクロール遅く", "TPC_SCROLL_INC": "スクロール速く",
            "TPC_RESET": "速さを初期値に",
            "TPC_KB_DEC": "キーボード暗く", "TPC_KB_INC": "キーボード明るく",
            "TPC_KB_TOG": "キーボード点灯/消灯", "TPC_PAD_DEC": "パッド暗く",
            "TPC_PAD_INC": "パッド明るく", "TPC_PAD_TOG": "パッド点灯/消灯",
        }.get(args[0], args[0]), "system"
    if name in ("sys_reset", "bootloader"):
        return {"sys_reset": "リセット", "bootloader": "ブートローダ"}[name], "system"
    if name in behaviors:
        return behaviors[name](args), "combo"
    return binding.lstrip("&"), "key"


def parse_behaviors(text):
    """keymap 内のカスタム behavior を、読みやすい説明に変換する関数の辞書にする。"""
    result = {}
    for m in re.finditer(r"(\w+):\s*\w+\s*\{(.*?)\};", text, re.S):
        label, body = m.group(1), m.group(2)
        compat = re.search(r'compatible\s*=\s*"([^"]+)"', body)
        binds = re.search(r"bindings\s*=\s*(.*?);", body, re.S)
        if not compat or not binds:
            continue
        inner = re.findall(r"<([^>]*)>", binds.group(1))
        subs = [b.strip() for b in inner]
        compat = compat.group(1)
        if compat.endswith("tap-dance"):
            def f(_args, subs=subs):
                s = [describe(b, {})[0] for b in subs]
                return f"{s[0]} / 2回押し {s[1]}" if len(s) > 1 else s[0]
            result[label] = f
        elif compat.endswith("hold-tap"):
            beh = re.findall(r"&(\w+)", subs[0])
            def f(args, beh=beh):
                hold = describe(f"&{beh[0]} {args[0]}", {})[0]
                tap = describe(f"&{beh[1]} {args[1]}", {})[0]
                return f"{tap} / 長押し {hold}"
            result[label] = f
        elif compat.endswith("macro"):
            def f(_args, subs=subs):
                return " → ".join(describe(b, {})[0] for b in subs)
            result[label] = f
    return result


def parse_layers(text):
    keymap = re.search(r'compatible\s*=\s*"zmk,keymap";(.*)', text, re.S).group(1)
    layers = []
    for m in re.finditer(r"(\w+)\s*\{\s*(?:display-name[^;]*;\s*)?bindings\s*=\s*<(.*?)>\s*;", keymap, re.S):
        body = re.sub(r"//[^\n]*", "", m.group(2))
        bindings = ["&" + b.strip() for b in body.split("&") if b.strip()]
        layers.append((m.group(1), bindings))
    return layers


def parse_layout(text):
    keys = []
    for m in re.finditer(r"&key_physical_attrs\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)", text):
        keys.append(tuple(int(v) for v in m.groups()))
    return keys


CSS = """
body { font-family: -apple-system, "Hiragino Sans", sans-serif; margin: 24px; color: #222; background: #fafafa; }
h1 { font-size: 20px; margin: 0 0 4px; }
p.note { margin: 0 0 20px; color: #555; font-size: 13px; }
h2 { font-size: 15px; margin: 28px 0 8px; }
.board { position: relative; background: #fff; border: 1px solid #ddd; border-radius: 10px; }
.k { position: absolute; box-sizing: border-box; border: 1px solid #c9c9c9; border-radius: 6px;
     background: #fff; padding: 3px 4px; font-size: 11px; line-height: 1.25; overflow: hidden; }
.k .n { font-size: 9px; color: #999; }
.k .v { font-weight: 600; word-break: break-all; }
.k.top { border-color: #8aa4d6; }
.k.trans .v, .k.none .v { color: #bbb; font-weight: 400; }
.k.mod { background: #fff4d6; } .k.mouse { background: #e3f4e6; }
.k.layer { background: #e8e3f7; } .k.system { background: #f1f1f1; } .k.combo { background: #fde8e8; }
.legend span { display: inline-block; padding: 2px 8px; border-radius: 4px; margin-right: 6px; font-size: 12px; border: 1px solid #ccc; }
@media print { body { background: #fff; margin: 8mm; } h2 { break-after: avoid; } .board { break-inside: avoid; } }
"""


def render(layers, layout, behaviors):
    unit = 0.62  # 物理座標(1キー=100) → px
    w = max(x + kw for kw, _h, x, _y in layout) * unit
    h = max(y + kh for _w, kh, _x, y in layout) * unit
    out = [
        "<!doctype html><html lang='ja'><meta charset='utf-8'>",
        "<title>BBQ10 Pro キーマップ</title><style>" + CSS + "</style>",
        "<h1>BBQ10 Pro キーマップ</h1>",
        "<p class='note'>config/zitaotech_q10.keymap から自動生成。同時押し不可のため、修飾キーは「押して離してから次のキー」。"
        "iPhone 上書き層の空欄はデフォルトと同じ。"
        "左ショルダーを押している間はパッドがスクロール、Zの下のキーを押している間はカーソルが低速になる（どのレイヤーでも）。</p>",
        "<div class='legend'><span style='background:#fff4d6'>修飾（スティッキー）</span>"
        "<span style='background:#e3f4e6'>マウス</span><span style='background:#e8e3f7'>レイヤー</span>"
        "<span style='background:#fde8e8'>タップダンス等</span><span style='background:#f1f1f1'>システム</span></div>",
    ]
    for lname, bindings in layers:
        out.append(f"<h2>{html.escape(LAYER_TITLES.get(lname, lname))}</h2>")
        out.append(f"<div class='board' style='width:{w + 8:.0f}px;height:{h + 8:.0f}px'>")
        for i, b in enumerate(bindings):
            if i >= len(layout):
                break
            kw, kh, x, y = layout[i]
            label, kind = describe(b, behaviors)
            if kind == "trans":
                label = "（デフォルトと同じ）" if lname == "iphone_layer" else "▽"
            cls = f"k {kind}" + (" top" if i in PHYSICAL_NAMES else "")
            name = PHYSICAL_NAMES.get(i, "")
            out.append(
                f"<div class='{cls}' style='left:{x * unit + 4:.0f}px;top:{y * unit + 4:.0f}px;"
                f"width:{kw * unit - 3:.0f}px;height:{kh * unit - 3:.0f}px'>"
                f"<div class='n'>{html.escape(name)}</div><div class='v'>{html.escape(label)}</div></div>"
            )
        out.append("</div>")
    return "\n".join(out) + "\n"


def main():
    text = KEYMAP.read_text(encoding="utf-8")
    for m in re.finditer(r"#define\s+(\w+)\s+(\d+)\b", text):
        LAYER_DEFINES[m.group(1)] = int(m.group(2))
        LAYER_NAMES[int(m.group(2))] = m.group(1)
    layout = parse_layout(LAYOUT.read_text(encoding="utf-8"))
    layers = parse_layers(text)
    for lname, bindings in layers:
        if len(bindings) != len(layout):
            print(f"warning: {lname} has {len(bindings)} keys (expected {len(layout)})", file=sys.stderr)
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(render(layers, layout, parse_behaviors(text)), encoding="utf-8")
    print(OUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
