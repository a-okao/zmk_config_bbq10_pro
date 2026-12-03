/*
 * キーで調整し、フラッシュに保存する設定（カーソル・スクロールの速さ、LED の明るさ）
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* &tpc の引数。keymap の #define TPC_* と値を揃えること */
#define TPC_CURSOR_DEC 0
#define TPC_CURSOR_INC 1
#define TPC_SCROLL_DEC 2
#define TPC_SCROLL_INC 3
#define TPC_RESET 4
/* KB = キーボードのバックライト、PAD = トラックパッドの LED */
#define TPC_KB_DEC 5
#define TPC_KB_INC 6
#define TPC_KB_TOG 7
#define TPC_PAD_DEC 8
#define TPC_PAD_INC 9
#define TPC_PAD_TOG 10

/* カーソル移動量の倍率（%） */
uint16_t tpc_cursor_pct(void);
/* スクロール量の倍率（%）。100 で従来と同じ速さ */
uint16_t tpc_scroll_pct(void);
/* トラックパッドの LED を光らせるか */
bool tpc_pad_led_on(void);
