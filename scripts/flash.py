#!/usr/bin/env python3
"""push 済みのコミットのファームウェアを、USB 接続したキーボードに書き込む。

使い方:  python3 scripts/flash.py

CI のビルド完了を待つ → ダウンロード → 書き込みモードに切替 → 書き込み → 再接続の確認。
必要なもの: macOS、gh コマンド（ログイン済み）、USB 接続。
"""

import os
import re
import struct
import subprocess
import sys
import tempfile
import termios
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
USB_NAME = "ZitaoTech_q10"
UF2_NAME = "zitaotech_q10-zmk.uf2"  # settings_reset 用はペアリングが消えるので、名前を完全一致で選ぶ
UF2_MAGIC = (0x0A324655, 0x9E5D5157)
UF2_FAMILY_NRF52840 = 0xADA52840
MANUAL_WAIT_S = 30 * 60


def run(*cmd):
    return subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True, text=True).stdout.strip()


def say(msg):
    print(msg, flush=True)


def wait_for(check, timeout, interval=1.0):
    end = time.monotonic() + timeout
    while True:
        result = check()
        if result or time.monotonic() > end:
            return result
        time.sleep(interval)


def find_run(sha):
    return run("gh", "run", "list", "--commit", sha, "--workflow", "main.yml", "--limit", "1",
               "--json", "databaseId", "--jq", ".[0].databaseId // empty")


def build(sha, branch):
    run_id = wait_for(lambda: find_run(sha), 60, 5)
    if not run_id:  # push してもビルドが始まらないことがある
        run("gh", "workflow", "run", "main.yml", "--ref", branch)
        run_id = wait_for(lambda: find_run(sha), 120, 5)
    if not run_id:
        sys.exit("ビルドを開始できませんでした。")
    say(f"ビルド {run_id} の完了を待っています")

    def done():
        out = run("gh", "run", "view", run_id, "--json", "status,conclusion",
                  "--jq", '.status + " " + .conclusion')
        return out if out.startswith("completed") else None

    if wait_for(done, 20 * 60, 10) != "completed success":
        sys.exit(f"ビルドに失敗したか、時間内に終わりませんでした: gh run view {run_id}")
    return run_id


def load_uf2(directory):
    files = list(Path(directory).rglob(UF2_NAME))
    if len(files) != 1:
        sys.exit(f"{UF2_NAME} が見つかりません。")
    data = files[0].read_bytes()
    head = struct.unpack("<8I", data[:32])
    if len(data) % 512 or head[:2] != UF2_MAGIC or head[7] != UF2_FAMILY_NRF52840:
        sys.exit("ダウンロードしたファイルが nRF52840 用の UF2 ではありません。")
    return data


def serial_port():
    out = subprocess.run(["ioreg", "-r", "-n", USB_NAME, "-l", "-w0"],
                         capture_output=True, text=True).stdout
    m = re.search(r'"IOCalloutDevice" = "([^"]+)"', out)
    return m.group(1) if m else None


def bootloader_volume():
    """nRF52840 の UF2 ブートローダーのドライブだけを返す（他のマイコンに書き込まないため）。"""
    for info in Path("/Volumes").glob("*/INFO_UF2.TXT"):
        try:
            if re.search(r"nrf52840|s140", info.read_text(errors="replace"), re.I):
                return info.parent
        except OSError:
            pass
    return None


def enter_bootloader():
    volume = bootloader_volume()
    if volume:
        say("すでに書き込みモードになっています")
        return volume
    port = serial_port()
    if port:
        try:
            fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
            try:
                attrs = termios.tcgetattr(fd)
                attrs[4] = attrs[5] = termios.B1200
                termios.tcsetattr(fd, termios.TCSANOW, attrs)
                time.sleep(0.3)
            finally:
                os.close(fd)
        except (OSError, termios.error):
            pass  # 再起動でポートが消えるとエラーになる
        volume = wait_for(bootloader_volume, 15)
        if volume:
            say("自動で書き込みモードに切り替えました")
            return volume
    say("自動で書き込みモードに入れませんでした。レイヤー2で Lの下を1回押してください（30分待ちます）")
    volume = wait_for(bootloader_volume, MANUAL_WAIT_S)
    if not volume:
        sys.exit("書き込みモードのキーボードが見つかりませんでした。")
    return volume


def write(volume, data):
    written = 0
    try:
        with open(volume / "firmware.uf2", "wb", buffering=0) as f:
            while written < len(data):
                written += f.write(data[written:written + 4096])
            os.fsync(f.fileno())
    except OSError as e:
        # 書き込みが終わるとキーボードがすぐ再起動するので、最後のエラーは正常。成否は再接続で判定する
        if written < len(data):
            say(f"書き込み中にエラーが出ました（{written}/{len(data)} バイト）: {e}")


def main():
    sha, branch = run("git", "rev-parse", "HEAD"), run("git", "branch", "--show-current")
    if run("git", "ls-remote", "origin", f"refs/heads/{branch}").split("\t")[0] != sha:
        sys.exit("最新のコミットが push されていません。先に push してください。")
    run_id = build(sha, branch)
    with tempfile.TemporaryDirectory() as tmp:
        run("gh", "run", "download", run_id, "-D", tmp)
        data = load_uf2(tmp)
    volume = enter_bootloader()
    say(f"{volume} に書き込んでいます")
    write(volume, data)
    if not wait_for(lambda: not volume.exists() and serial_port(), 60):
        sys.exit("書き込み後にキーボードが再接続されませんでした。")
    say(f"書き込み完了: {sha[:7]}")


if __name__ == "__main__":
    main()
