# CLAUDE.md（AIエージェント向けの完全な記録）

人間向けの要約は `DECISIONS.md`。決定事項が増えたり変わったりしたら、**このファイルには漏れなく**、`DECISIONS.md` には必要最低限だけを反映すること。

## ユーザーとのやり取り
- 日本語で会話する。
- 上部4キーは手元の刻印に合わせて **○ △ × □** と呼ぶ（旧称: Call / BlackBerry / Back / End）。
- 方針: 後から作り直しにならない構成にする。

## ハードウェア
- ZitaoTech BBQ10 Pro（board: `zitaotech_q10`、nRF52840、トラックパッド A320）。Bluetooth と USB の両対応。
- 全42キー。keymap の並び順（index）:
  - 0–1: 肩L / 肩R
  - 2–6: ○ / △ / トラックパッド押下 / × / □
  - 7–36: 文字部 3×10（Q行・A行・Z行）
  - 37–41: 最下段（左から Ctrl / Alt(刻印0) / Space / SYM / UPPER(刻印aA)）
  - 物理座標は `config/boards/arm/zitaotech_q10/zitaotech_q10-layouts.dtsi`。
- **ダイオードなし＝同時押し不可。** キー設計の制約:
  - 修飾キーはスティッキー（`&sk`）にし、「押して離してから次のキー」で使う。`&sk` は重ねがけ可能（例: Cmd → Shift → Z）。
  - 修飾キー付きのショートカットを1キーに割り当てる場合は `&kp LG(X)` のように1キーで完結させる。
  - 1キーだけで完結する長押し（hold-tap、tap-dance）は問題ない。2キーの同時押しが必要なもの（combo、修飾キーを押したまま別のキー）は使わない。
  - Cmd を押したまま Tab を何度も押すアプリ切替のように、修飾キーを押し続ける操作は構造上できない。

## ビルド・リポジトリ
- ZMK **v0.3.0**（`config/west.yml`）。ビルドは GitHub Actions（`.github/workflows/main.yml` → zmk の build-user-config）。対象は `build.yaml`（本体と settings_reset）。
- origin は `a-okao/zmk_config_bbq10_pro`（`ZitaoTech/zmk_config_bbq10_pro` のフォーク）。フォークのため、Actions はリポジトリの Actions タブで手動で有効化しないと動かない（2026-12-03 に有効化済み。`gh workflow run main.yml --ref <branch>` で手動実行もできる）。
- ローカルに Zephyr/west/docker はない。C のコードについてエディタが出す include エラーは無視してよい。ビルドの確認は CI で行う。
- **実際に使われる keymap は `config/zitaotech_q10.keymap`**。`config/boards/arm/zitaotech_q10/zitaotech_q10.keymap` は上流のデフォルトで、編集対象ではない。
- `config/zitaotech_q10.keymap` の改行コードは **CRLF**。編集するときは CRLF を保つこと。
- ZMK Studio が有効（`CONFIG_ZMK_STUDIO=y`）。Studio で保存した割り当てがキーボード内にあると keymap より優先される。書き込んでも反映されないときは Studio の Restore Stock Settings で戻す。

## レイヤー
| index | define | 内容 | 入り方 / 戻り方 |
|---|---|---|---|
| 0 | DEFAULT | Mac 用兼共通ベース | — |
| 1 | SYM | 記号・数字 | DEFAULT で SYM キー（右から2番目）→ もう一度押すと DEFAULT |
| 2 | UPPER | 矢印・BT切替・RGB/バックライト・リセット等 | 右端キー（aA）→ もう一度押すと DEFAULT |
| 3 | MEDIA | 空 | SYM の $ 位置を2回押し |
| 4 | IPHONE | iPhone 用の上書き層（`iphone_layer`） | 自動（下記） |

## 接続先によるレイヤー自動切替
- キーボードは接続先の機種を判別できないので、**BLE プロファイル番号**で判定する。**0 = iPhone、1 = Mac**（UPPER の ○=BT 0、△=BT 1）。
- `config/boards/arm/zitaotech_q10/custom_driver/profile_layer.c`（`CMakeLists.txt` に登録済み）:
  - BLE 接続中で、プロファイルが `PROFILE_LAYER_BLE_PROFILE`(0) で、DEFAULT 以外のレイヤーが有効になっていないとき、レイヤー `PROFILE_LAYER_LAYER`(4) を有効にする。それ以外のときは無効にする。
  - `zmk_endpoint_changed` と `zmk_layer_state_changed` を受けて判定する。判定は再帰を避けるため k_work で遅延実行する。起動から2秒後にも一度判定する。
  - USB 接続中は対象外（Mac 扱い）。
  - `&to DEFAULT` で戻ったときにも自動で層が復帰するので、keymap 側に専用の behavior は不要。
  - **keymap の `#define IPHONE 4` と C の `PROFILE_LAYER_LAYER` は必ず揃える。** レイヤーを追加・並べ替えるときは両方を直す。
- `iphone_layer` で `&trans` にしたキーは DEFAULT（Mac 用）と同じになる。iPhone 用の割り当ては上部7キーだけを書き換える方針。

## 決定済みの割り当て（2026-12-03）
DEFAULT（Mac 用。iPhone 層が未設定の間は iPhone でも同じ）:
| キー | 割り当て | 変更前 |
|---|---|---|
| 肩L | `&none`。押している間はパッドでスクロール（スクロール専用。単押しでは何もしない） | 左クリック |
| 肩R | 右クリック（据え置き、未検討） | 同じ |
| ○ | `&sk LGUI`（Cmd、スティッキー） | Caps Lock |
| △ | `&mkp LCLK`（左クリック） | Cmd |
| トラックパッド押下 | `&mkp LCLK`（両 OS 共通にする方針） | 同じ |
| × | `&mkp RCLK`（右クリック） | `&mt ESC K_BACK` |
| □ | `&kp TAB` | 同じ |
| 最下段 Alt | `&sk LALT`（Option をスティッキーにした） | `&kp LALT` |
| 最下段 Ctrl（Zの下） | `&sk_kp LCTRL LCTRL`（タップでスティッキー、長押しで通常） | 同じ |

押せなくなったキーの移動先:
- Esc → SYM の ○（元の PrintScreen を置き換えた）
- Caps Lock → UPPER の Q 位置（元は `&none`）
- K_BACK（Android の戻る）は廃止

## トラックパッド（`custom_driver/a320.c`）
- トラックパッドは I2C 接続でキーマトリクスとは別の回路。そのため「キーを押したままパッドを操作する」ことはダイオードなしでもできる（キー同士の同時押しとは違う）。
- ドライバは keymap のバインディングではなく**キーの物理位置**を見る（`zmk_position_state_changed`）。そのため、どのレイヤーでも有効になる。
  - `PRECISION_POSITION`(37、Zの下): 押している間はカーソル速度が半分になる（上流の機能）。Ctrl の長押しに意味があるのはこのため。2026-12-03 の回答: Zの下を Shift に変えても、精密モードは位置37のまま（Shift 押下中に低速）。
  - `SCROLL_POSITION`(0、左ショルダー): 押している間はパッドで縦横スクロールになる（2026-12-03 に追加）。移動量 ÷ `SCROLL_DIVISOR`(16) をスクロール量にし、端数は持ち越す。縦の向きは Caps Lock スクロールに合わせた。横の向きは実機で未確認。
  - Caps Lock が点いている間は、パッドが縦スクロールになる（上流の機能。端数は持ち越さない）。
- SYM の肩L（Vol+）と UPPER の肩L（スクロール↑）は据え置き。押している間はスクロールモードにもなる。

## 未決定・次にやること
- **修飾キーの再配置（検討中）**。ユーザーの希望: Aの下（位置27、今は Shift）を Alt、Zの下（位置37、今は Ctrl）を Shift にし、どちらもスティッキーにする。SYM と UPPER も同じ並びにする。Ctrl の移動先は未定で、ユーザーは Windows と Mac の修飾キーの対応を整理してから決めたいとのこと。SYM/UPPER の Shift・Ctrl・Alt は今 `&kp`（非スティッキー）。最下段の位置38は DEFAULT では `&sk LALT`、SYM では `&kp N0`（刻印が0のキー）、UPPER では `&kp LALT`。
- **iPhone 層（プロファイル0）の上部キー**。ユーザーの要望: iPhone ではカーソル移動を中心にし、Cmd/Option 系は割り当てない。過去に提示した案（未承認）: ○ ←、△ →、× ↑、□ ↓、肩L 行頭（`LG(LEFT)`）、肩R 行末（`LG(RIGHT)`）、トラックパッドはクリックのまま。
- Mac 側の肩キー（今は左右クリックで、△/× と重複している）。
- ブランチ `feature/profile-keymap` は CI のビルドに成功済み（2026-12-03、run 46934562547）。実機での動作確認と main へのマージはまだ。

## キーマップのチートシート
- `python3 scripts/cheatsheet.py` を実行すると `keymap-cheatsheet.html` を生成する（git 管理外。出力はパス1行だけ）。
- `.claude/settings.json` の PostToolUse hook により、Edit/Write で `.keymap` を変更すると自動で再生成される。**Bash（sed や python）で keymap を書き換えた場合は hook が動かないので、手動で実行すること。**
- 新しい behavior やキーコードを使ってチートシートの表示が分かりにくくなったら、`scripts/cheatsheet.py` の `KEY_LABELS` と `describe()` を更新する。生成された HTML 全体を読み込む必要はない。
