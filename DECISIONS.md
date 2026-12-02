# 決定事項メモ

詳しい経緯や技術的な記録は `CLAUDE.md` にあります。

## 前提
- 同時押しはできない。修飾キーは **押して離してから次のキー**（例: ○ → C で Cmd+C）。
- 接続先はBTプロファイルで区別する: **0 = iPhone、1 = Mac**

## Mac用の上部キー
| 肩L | ○ | △ | パッド | × | □ | 肩R |
|---|---|---|---|---|---|---|
| スクロール用 | Cmd | 左クリック | 左クリック | 右クリック | Tab | Delete（前方削除） |

- 修飾キー（ThinkPad に寄せた配置。すべて「押して離して次のキー」、猶予3秒）

| ○ | Aの下 | Zの下 | Xの下 |
|---|---|---|---|
| Cmd | Shift | Option | Control（SYMでは0） |

- AeroSpace のワークスペース移動: SYM → Zの下 → 数字
- 左ショルダーを押している間は、パッドでスクロールする。
- Lの下は伸ばし棒（-）。$ は SYM の Lの下にある（2回押しは MEDIA へ）。
- SYM の Pの下は ⌫（DEFAULT と同じ）。
- Esc は SYM の ○。Caps Lock は削除した。
- UPPER の HJKL は ← ↓ ↑ →。& は UPPER の Z、^ は UPPER の F に移した。
- 日英切替: UPPER の W = 英数、E = かな
- トラックパッドの速さ: MEDIA（SYM の Lの下を2回押し）で A/S = カーソル 遅く/速く、D/F = スクロール 遅く/速く、G = 初期値に戻す。設定はキーボードに保存される。

## iPhone用
- **未決定。** 決まるまでは Mac と同じ割り当て。

## チートシート
```
python3 scripts/cheatsheet.py   # → keymap-cheatsheet.html
```
