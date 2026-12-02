/*
 * &tpc behavior: トラックパッドのカーソル速度・スクロール速度をキーで調整する。
 *
 * 以前のカーソル速度はキーボードのバックライトの明るさに連動していて、
 * スクロール速度は固定だった（.conf の A320_TRACKPAD_* は定義だけで使われていない）。
 * どちらもキーボード側で独立に変えられるように、ここで値を持つ。
 * 値は ZMK の他の設定と同じく、少し待ってからフラッシュに保存し、電源を切っても残す。
 */

#define DT_DRV_COMPAT zmk_behavior_trackpad_config

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <drivers/behavior.h>

#include <zmk/behavior.h>

#include "trackpad_config.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

/*
 * カーソルの初期値 210% は、従来の計算（バックライト最大時: 1.5 × (0.4 + 0.01 × 100)）と
 * 同じ速さ。スクロールの 100% は、左ショルダー押下中のスクロールを入れたときの速さ。
 */
#define CURSOR_DEFAULT 210
#define CURSOR_MIN 40
#define CURSOR_MAX 500
#define CURSOR_STEP 20

#define SCROLL_DEFAULT 100
#define SCROLL_MIN 20
#define SCROLL_MAX 400
#define SCROLL_STEP 20

static uint16_t cursor_pct = CURSOR_DEFAULT;
static uint16_t scroll_pct = SCROLL_DEFAULT;

uint16_t tpc_cursor_pct(void) { return cursor_pct; }
uint16_t tpc_scroll_pct(void) { return scroll_pct; }

static uint16_t clamp_u16(int v, int lo, int hi) { return (uint16_t)CLAMP(v, lo, hi); }

#if IS_ENABLED(CONFIG_SETTINGS)

static void tpc_save_work_handler(struct k_work *work) {
    settings_save_one("tpc/cursor", &cursor_pct, sizeof(cursor_pct));
    settings_save_one("tpc/scroll", &scroll_pct, sizeof(scroll_pct));
}

static K_WORK_DELAYABLE_DEFINE(tpc_save_work, tpc_save_work_handler);

static int tpc_settings_set(const char *name, size_t len, settings_read_cb read_cb,
                            void *cb_arg) {
    uint16_t v;

    if (len != sizeof(v) || read_cb(cb_arg, &v, sizeof(v)) < 0) {
        return -EINVAL;
    }

    if (settings_name_steq(name, "cursor", NULL)) {
        cursor_pct = clamp_u16(v, CURSOR_MIN, CURSOR_MAX);
    } else if (settings_name_steq(name, "scroll", NULL)) {
        scroll_pct = clamp_u16(v, SCROLL_MIN, SCROLL_MAX);
    }
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(trackpad_config, "tpc", NULL, tpc_settings_set, NULL, NULL);

static void tpc_schedule_save(void) {
    k_work_reschedule(&tpc_save_work, K_MSEC(CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE));
}

#else
static void tpc_schedule_save(void) {}
#endif

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int tpc_binding_pressed(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    switch (binding->param1) {
    case TPC_CURSOR_DEC:
        cursor_pct = clamp_u16(cursor_pct - CURSOR_STEP, CURSOR_MIN, CURSOR_MAX);
        break;
    case TPC_CURSOR_INC:
        cursor_pct = clamp_u16(cursor_pct + CURSOR_STEP, CURSOR_MIN, CURSOR_MAX);
        break;
    case TPC_SCROLL_DEC:
        scroll_pct = clamp_u16(scroll_pct - SCROLL_STEP, SCROLL_MIN, SCROLL_MAX);
        break;
    case TPC_SCROLL_INC:
        scroll_pct = clamp_u16(scroll_pct + SCROLL_STEP, SCROLL_MIN, SCROLL_MAX);
        break;
    case TPC_RESET:
        cursor_pct = CURSOR_DEFAULT;
        scroll_pct = SCROLL_DEFAULT;
        break;
    default:
        return -ENOTSUP;
    }

    LOG_DBG("trackpad cursor %d%% scroll %d%%", cursor_pct, scroll_pct);
    tpc_schedule_save();
    return ZMK_BEHAVIOR_OPAQUE;
}

static int tpc_binding_released(struct zmk_behavior_binding *binding,
                                struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)

/* ZMK Studio で選べるようにするための一覧 */
static const struct behavior_parameter_value_metadata tpc_values[] = {
    {.display_name = "Cursor Slower", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_CURSOR_DEC},
    {.display_name = "Cursor Faster", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_CURSOR_INC},
    {.display_name = "Scroll Slower", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_SCROLL_DEC},
    {.display_name = "Scroll Faster", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_SCROLL_INC},
    {.display_name = "Reset Speeds", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_RESET},
};

static const struct behavior_parameter_metadata_set tpc_metadata_set = {
    .param1_values = tpc_values,
    .param1_values_len = ARRAY_SIZE(tpc_values),
};

static const struct behavior_parameter_metadata tpc_metadata = {
    .sets_len = 1,
    .sets = &tpc_metadata_set,
};

#endif

static const struct behavior_driver_api tpc_driver_api = {
    .binding_pressed = tpc_binding_pressed,
    .binding_released = tpc_binding_released,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &tpc_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &tpc_driver_api);

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
