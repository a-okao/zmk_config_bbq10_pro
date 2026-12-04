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
  - 37–41: 最下段（左から Zの下 / Xの下(刻印0) / Space / SYM / UPPER(刻印aA)）。Aの下は位置27（Z行の左端、刻印alt）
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
- 呼び名は「デフォルト、レイヤー1、レイヤー2、レイヤー3」（2026-12-03 に SYM / UPPER / MEDIA から変更）。keymap の define は DEFAULT / LAYER1 / LAYER2 / LAYER3。

| index | define | 内容 | 入り方 / 戻り方 |
|---|---|---|---|
| 0 | DEFAULT | Mac 用兼共通ベース | — |
| 1 | LAYER1 | 記号・数字 | DEFAULT で SYM キー（右から2番目）→ もう一度押すと DEFAULT |
| 2 | LAYER2 | 矢印・BT切替・記号・日英切替・リセット等 | 右端キー（aA）→ もう一度押すと DEFAULT |
| 3 | LAYER3 | 設定用。A/S=カーソル 遅く/速く、D/F=スクロール 遅く/速く、G=両方を初期値に。その下の段にトラックパッド LED の設定（下の「LED」を参照）。AeroSpace 用に使う案もあったが、レイヤー1 → Option → 数字 で動いたので不要になった | レイヤー1 の Lの下（$）を2回押し |
| 4 | IPHONE | iPhone 用の上書き層（`iphone_layer`） | 自動（下記） |

## 接続先によるレイヤー自動切替
- キーボードは接続先の機種を判別できないので、**BLE プロファイル番号**で判定する。**0 = iPhone、1 = Mac**（レイヤー2 の ○=BT 0、△=BT 1）。
- `config/boards/arm/zitaotech_q10/custom_driver/profile_layer.c`（`CMakeLists.txt` に登録済み）:
  - BLE 接続中で、プロファイルが `PROFILE_LAYER_BLE_PROFILE`(0) で、DEFAULT 以外のレイヤーが有効になっていないとき、レイヤー `PROFILE_LAYER_LAYER`(4) を有効にする。それ以外のときは無効にする。
  - `zmk_endpoint_changed` と `zmk_layer_state_changed` を受けて判定する。判定は再帰を避けるため k_work で遅延実行する。起動から2秒後にも一度判定する。
  - USB 接続中は対象外（Mac 扱い）。
  - `&to DEFAULT` で戻ったときにも自動で層が復帰するので、keymap 側に専用の behavior は不要。
  - **keymap の `#define IPHONE 4` と `profile_layer.h` の `PROFILE_LAYER_LAYER` は必ず揃える。** レイヤーを追加・並べ替えるときは両方を直す。
- `iphone_layer` で `&trans` にしたキーは DEFAULT（Mac 用）と同じになる。iPhone 用の割り当ては上部7キーだけを書き換える方針。

## 決定済みの割り当て（2026-12-03）
DEFAULT（Mac 用。iPhone で変わるキーは下の「iPhone 層」を参照）:
| キー | 割り当て | 変更前 |
|---|---|---|
| 肩L | `&none`。押している間はパッドでスクロール（スクロール専用。単押しでは何もしない） | 左クリック |
| 肩R | `&kp DEL`（前方削除。2026-12-03） | 右クリック |
| ○ | `&sk LGUI`（Cmd、スティッキー） | Caps Lock |
| △ | `&mkp LCLK`（左クリック） | Cmd |
| トラックパッド押下 | `&mkp LCLK`（両 OS 共通にする方針） | 同じ |
| × | `&mkp RCLK`（右クリック） | `&mt ESC K_BACK` |
| □ | `&kp TAB` | 同じ |

修飾キー（2026-12-03 決定。ThinkPad のキーボードと並べたときの位置に寄せる。すべて `&sk`）:
| 位置 | DEFAULT | レイヤー1 | レイヤー2 | 変更前（DEFAULT / レイヤー1 / レイヤー2） |
|---|---|---|---|---|
| ○(2) | Cmd | — | — | Caps Lock |
| Aの下(27) | Shift | Shift | Shift | `&sk LSHFT` / `&kp LSHFT` / `&kp LSHFT` |
| Zの下(37) | Option | Option | Option | `&sk_kp LCTRL LCTRL` / `&kp LCTRL` / `&kp LCTRL` |
| Xの下(38) | Control | 数字の0（据え置き） | Control | `&kp LALT` / `&kp N0` / `&kp LALT` |
- そのため レイヤー1 には Control がない。
- `&sk` の `release-after-ms` は 3000（標準は1000）。押してから次のキーまで3秒待つ。
- AeroSpace（ウィンドウマネージャ）で Option+数字 を使う。手順は SYM キー → Zの下(Option) → 数字（2026-12-03 に実機で動作を確認済み）。修飾キー付きで数字を送るために、レイヤー1 の Zの下を Option にしている。
- Windows と Mac の修飾キーの対応は説明済み（LGUI=Cmd/Win、LALT=Option/Alt、LCTRL=Control/Ctrl）。
- `sk_kp`（タップでスティッキー、長押しで通常）は使わなくなったが、定義は keymap に残している。

その他（2026-12-03）:
- Lの下（位置35）: `&kp MINUS`（日本語入力では伸ばし棒「ー」になる）。変更前は `&mt DLLR SEMI`（タップで ;、長押しで $）。; は レイヤー1 にある。$ は レイヤー1 の Lの下に移した（下記）。
- レイヤー1 の Pの下（位置26）: `&kp BSPC`（DEFAULT と同じ）。変更前は `&kp DEL`。前方削除は DEFAULT の肩R にある。
- レイヤー1 の Lの下（位置35）: tap-dance `tdc_to_LAYER3` の単押しを `&kp DLLR`（$）に変えた。2回押しで レイヤー3 に移るのは同じ。変更前の単押しは Mute（なくなった）。tap-dance なので、$ は 400ms 待ってから入力される。
- レイヤー2 の HJKL（位置22–25）: ← ↓ ↑ →（vim 式。2026-12-03）。WASD 位置にあった矢印はユーザーの希望で削除した（W は英数、A/S/D はキーボードのバックライトの設定）。押し出されたキー: `&`→レイヤー2 の Z（位置28）、`^`→レイヤー2 の F（位置20）。`{` `}`（元は J/K）→レイヤー2 の V/B。`<` `>`（元は U/I）→レイヤー2 の N/M。
- レイヤー2 の Q: `&kp GRAVE`（`` ` ``。Aの下(Shift)を先に押すと `~`）。これで ASCII 文字はすべて打てる（US 配列前提）。

- 日本語/英語の切替（2026-12-03 決定）: レイヤー2 の W（位置8）= `&kp LANG2`（英数）、E（位置9）= `&kp LANG1`（かな）。トグルではなく、押せば必ずそのモードになる。iPhone で効くかは未確認。

押せなくなったキーの移動先:
- Esc → レイヤー1 の ○（元の PrintScreen を置き換えた）
- Caps Lock → いったん レイヤー2 の Q 位置に移したが、使わないので削除した（2026-12-03。Q は `&none`）。Caps Lock 中にパッドが縦スクロールになるドライバの機能は残っている。
- K_BACK（Android の戻る）は廃止

iPhone 層（プロファイル0。2026-12-05 決定）:
- ○ = `&kp CLCK`（iPhone では日英切替になる。ユーザーが実機で確認済みの挙動）、△ = `&kp LEFT`、× = `&kp RIGHT`、□ = `&kp LG(SPACE)`（検索。iPhone では Tab が押せなくなる）。他は `&trans`（DEFAULT と同じ）。
- Cmd は iPhone ではどのレイヤーにもない（ユーザーの要望で Cmd/Option 系は置かない）。Cmd を使う操作は `&kp LG(X)` の1キーにする。
- Caps Lock が点灯扱いになると、パッドが縦スクロールになり、LED も光る（`a320.c`、`trackpad_led.c`）。iPhone の日英切替で点灯扱いになるかは未確認。なるなら iPhone 接続中は止める。
- iOS の外部キーボード（調査のみ、実機では未確認）: Control+スペースで入力言語を順に切替、Cmd+スペースで検索（どちらも Apple 公式）。Cmd+H と Cmd+Tab は情報が食い違う。

## トラックパッド（`custom_driver/a320.c`）
- トラックパッドは I2C 接続でキーマトリクスとは別の回路。そのため「キーを押したままパッドを操作する」ことはダイオードなしでもできる（キー同士の同時押しとは違う）。
- ドライバは keymap のバインディングではなく**キーの物理位置**を見る（`zmk_position_state_changed`）。そのため、どのレイヤーでも有効になる。
  - `PRECISION_POSITION`(37、Zの下): 押している間はカーソル速度が半分になる（上流の機能。元は Ctrl の長押しで使われていた）。ユーザーの希望で位置37のまま。今は Option のキー。
  - `SCROLL_POSITION`(0、左ショルダー): 押している間はパッドで縦横スクロールになる（2026-12-03 に追加）。スクロール量は 移動量 × スクロール倍率 ÷ (`SCROLL_DIVISOR`(16) × 100) で、端数は持ち越す。縦横とも向きは実機で確認済み。
- **速さの調整（2026-12-03 に追加。`custom_driver/trackpad_config.c/.h`、binding は `dts/bindings/zmk,behavior-trackpad-config.yaml`）**:
  - 変更前の実情: カーソル速度は**トラックパッド LED の明るさ（当時は レイヤー2 の V/N で変えていた）に連動**していた（1.5 × (0.4 + 0.01 × 明るさ)）。スクロール速度は固定。`.conf` の `CONFIG_A320_TRACKPAD_SCROLL_INTERVAL` と `SPEEDMULTIPLIER_*` は Kconfig に定義はあるが、ドライバでは使われていない。A320 のハードウェア解像度（DPI）は設定していない。
  - 今の仕組み: `&tpc` behavior（引数は TPC_CURSOR_DEC/INC、TPC_SCROLL_DEC/INC、TPC_RESET。keymap の #define と .h の値を揃える）。カーソル倍率は初期値 210%（変更前のバックライト最大時と同じ速さ）、範囲 40–500、20 刻み。スクロール倍率は初期値 100%、範囲 20–400、20 刻み。バックライトとの連動はなくした。
  - 値は Zephyr settings の `tpc/cursor` と `tpc/scroll` に保存する（`CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE` ms 後）。電源を切っても残る。settings_reset で消える。
  - カーソルの端数も持ち越す（指を離したらリセット）。
  - 調整キーを押すたびに、今の値を `cursor 230 ` / `scroll 120 ` のように文字として入力する（G は両方）。日本語入力で変換されないよう先に LANG2（英数）を送るので、調整後は英数モードになる。誤送信を防ぐため Enter は送らない。
  - キーは レイヤー3に置いた（頻繁に使わないので、空いているレイヤーにまとめた）。
  - Caps Lock が点いている間は、パッドが縦スクロールになる（上流の機能。端数は持ち越さない）。
- レイヤー1 の肩は L=音量を下げる、R=音量を上げる（ユーザーの希望で左右を入れ替えた）。レイヤー2 の肩L（スクロール↑）は据え置き。どちらのレイヤーでも、肩L を押している間はスクロールモードにもなる。

## LED
- `&rgb_ug` と `&bl` の名前と、実際に光るものは違う（dts の RGB と pwm0 は実在しないダミーで、独自ドライバが値だけ読む）。
  - ZMK の RGB underglow（レイヤー2の A=暗く、S=オン/オフ、D=明るく）→ **キーボードのバックライト**（`keyboard_backlight.c`）。
  - ZMK の backlight（レイヤー3の Aの下=暗く、Z=オン/オフ、X=明るく）→ **トラックパッドの LED**（`trackpad_led.c`）。PWM 1本の単色で、色は変えられない。
  - トラックパッド LED のオン/オフは、ZMK の backlight のオン/オフがアイドル時の自動消灯にも使われるので、別の値（settings の `tpc/pad_led`）で持つ。オフのときは Caps Lock や USB 接続中の点滅も含めて光らない。
  - 6キーとも `&rgb_ug`/`&bl` ではなく `&tpc`（TPC_KB_*、TPC_PAD_*）を使う。**明るさを変えたときは `keyboard 60 ` / `trackpad 60 ` のように値を文字で入力し、オン/オフでは入力しない**（見れば分かるため。ユーザーの決定）。初期値に戻すキーは不要とのこと。
- キーボードのバックライトは現在のレイヤーも示す（2秒見れば分かるように、というユーザーの希望）: デフォルト=点灯、レイヤーN=1秒ごとに N 回光る（100ms ずつ。最初は2秒周期だったが、レイヤー1の点滅が少なすぎるとのことで短くした。頻度が多すぎないかは試用中）。点滅の明るさは設定値に合わせ、変更はすぐ反映する。バックライトをオフにしていても、設定した明るさで点滅する（オフにする目的は暗さではなく電池の節約、というユーザーの説明による）。明るさ0のときだけ10%で点滅する。そのためキーボードのオン/オフの結果は、デフォルトに戻るまで見えない。IPHONE 層はデフォルトと同じ扱い（それ以外の層は消灯するため、レイヤーを足すときは `keyboard_backlight.c` も確認する）。

## 未決定・次にやること
- レイヤー2 のリセット（R）とブートローダー（Lの下）は、押し間違えやすい位置だがユーザーの希望で今のまま。レイヤー2 で空いているのは Y(12)、U(13)、I(14)、X(29)、C(30)。
- iPhone 層の肩R は DEFAULT と同じ前方削除のまま。1キーで完結するショートカットを置く候補の位置。
- ブランチ `feature/profile-keymap` は CI のビルドに成功済み（2026-12-03、run 46934562547）。実機での動作確認と main へのマージはまだ。

## ファームウェアの自動書き込み
- `python3 scripts/flash.py`: push 済みの HEAD について、CI の完了待ち → ダウンロード → 書き込み → 再接続の確認まで行う。**ファームウェアに関わる変更を push したら、続けてこれを実行する**（ユーザーの承認済み。2026-12-03）。CI の起動も中で行うので、`gh workflow run` を別に実行しない。数分かかるのでバックグラウンドで実行する。
- USB 接続中だけ使える。シリアルポートを 1200 baud にすると、`custom_driver/usb_bootloader.c` が書き込みモードで再起動する。この機能が入っていないファームウェアからは、手動で レイヤー2 の Lの下を1回押す必要がある（スクリプトが30分待つ）。
- 同じ Mac に別のマイコン（MicroPython）もつながっているので、ポートは USB 製品名で、ドライブは INFO_UF2.TXT の中身で特定する。`settings_reset` 用の UF2 はペアリングが消えるので書き込まない。

## キーマップのチートシート
- `python3 scripts/cheatsheet.py` を実行すると `keymap-cheatsheet.html` を生成する（git 管理外。出力はパス1行だけ）。
- `.claude/settings.json` の PostToolUse hook により、Edit/Write で `.keymap` を変更すると自動で再生成される。**Bash（sed や python）で keymap を書き換えた場合は hook が動かないので、手動で実行すること。**
- 新しい behavior やキーコードを使ってチートシートの表示が分かりにくくなったら、`scripts/cheatsheet.py` の `KEY_LABELS` と `describe()` を更新する。生成された HTML 全体を読み込む必要はない。
