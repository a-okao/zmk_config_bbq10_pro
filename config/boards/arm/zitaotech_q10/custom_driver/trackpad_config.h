/*
 * トラックパッドのカーソル速度・スクロール速度（キーで調整し、フラッシュに保存する）
 */
#pragma once

#include <stdint.h>

/* &tpc の引数。keymap の #define TPC_* と値を揃えること */
#define TPC_CURSOR_DEC 0
#define TPC_CURSOR_INC 1
#define TPC_SCROLL_DEC 2
#define TPC_SCROLL_INC 3
#define TPC_RESET 4

/* カーソル移動量の倍率（%） */
uint16_t tpc_cursor_pct(void);
/* スクロール量の倍率（%）。100 で従来と同じ速さ */
uint16_t tpc_scroll_pct(void);
