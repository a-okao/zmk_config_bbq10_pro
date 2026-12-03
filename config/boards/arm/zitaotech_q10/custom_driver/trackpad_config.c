/*
 * &tpc behavior: カーソル・スクロールの速さと、LED の明るさをキーで調整する。
 *
 * 以前のカーソル速度はキーボードのバックライトの明るさに連動していて、
 * スクロール速度は固定だった（.conf の A320_TRACKPAD_* は定義だけで使われていない）。
 * どちらもキーボード側で独立に変えられるように、ここで値を持つ。
 * 値は ZMK の他の設定と同じく、少し待ってからフラッシュに保存し、電源を切っても残す。
 */

#define DT_DRV_COMPAT zmk_behavior_trackpad_config

#include <stdio.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <drivers/behavior.h>

#include <zmk/backlight.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/rgb_underglow.h>

#include "trackpad_config.h"
#include "trackpad_led.h"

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

/* trackpad_led.c はこれより暗く光らせないので、表示する値と実際の明るさが合うよう下限を揃える */
#define PAD_LED_MIN 10

static uint16_t cursor_pct = CURSOR_DEFAULT;
static uint16_t scroll_pct = SCROLL_DEFAULT;
static uint16_t pad_led_on = 1;

uint16_t tpc_cursor_pct(void) { return cursor_pct; }
uint16_t tpc_scroll_pct(void) { return scroll_pct; }
bool tpc_pad_led_on(void) { return pad_led_on; }

static uint16_t clamp_u16(int v, int lo, int hi) { return (uint16_t)CLAMP(v, lo, hi); }

#if IS_ENABLED(CONFIG_SETTINGS)

static void tpc_save_work_handler(struct k_work *work) {
    settings_save_one("tpc/cursor", &cursor_pct, sizeof(cursor_pct));
    settings_save_one("tpc/scroll", &scroll_pct, sizeof(scroll_pct));
    settings_save_one("tpc/pad_led", &pad_led_on, sizeof(pad_led_on));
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
    } else if (settings_name_steq(name, "pad_led", NULL)) {
        pad_led_on = v ? 1 : 0;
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

/*
 * 画面のないキーボードで今の値を確かめられるよう、変更のたびに「cursor 230 」のような文字を入力する。
 * 日本語入力中だと変換途中の文字になるので、先に英数キー(LANG2)を送る。
 * Enter は、チャットなどで誤送信になるので送らない。
 */
#define TYPE_INTERVAL_MS 15
#define TYPE_LANG_WAIT_MS 100 /* 入力モードが切り替わるのを待つ時間 */
#define TYPE_LANG2 '\x01'

#define SHOW_CURSOR BIT(0)
#define SHOW_SCROLL BIT(1)
#define SHOW_KB BIT(2)
#define SHOW_PAD BIT(3)

static char type_buf[80];
static uint8_t type_pos;
static bool type_key_down;
static uint8_t type_pending; /* まだ入力していない SHOW_* */

static uint32_t type_usage(char c) {
    if (c >= 'a' && c <= 'z') {
        return HID_USAGE_KEY_KEYBOARD_A + (c - 'a');
    }
    if (c >= '1' && c <= '9') {
        return HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION + (c - '1');
    }
    if (c == '0') {
        return HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS;
    }
    if (c == TYPE_LANG2) {
        return HID_USAGE_KEY_KEYBOARD_LANG2;
    }
    return HID_USAGE_KEY_KEYBOARD_SPACEBAR;
}

static void tpc_type_work_handler(struct k_work *work) {
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);

    if (type_buf[type_pos] == '\0') {
        /* 入力中にキーが押されていたら、最新の値で続けて入力する */
        uint8_t show = type_pending;
        int n = 0;

        type_pending = 0;
        type_pos = 0;
        type_buf[0] = '\0';
        if (!show) {
            return;
        }

        n += snprintf(type_buf + n, sizeof(type_buf) - n, "%c", TYPE_LANG2);
        if (show & SHOW_CURSOR) {
            n += snprintf(type_buf + n, sizeof(type_buf) - n, "cursor %u ", cursor_pct);
        }
        if (show & SHOW_SCROLL) {
            n += snprintf(type_buf + n, sizeof(type_buf) - n, "scroll %u ", scroll_pct);
        }
        if (show & SHOW_KB) {
            bool on = true;

            zmk_rgb_underglow_get_state(&on);
            n += snprintf(type_buf + n, sizeof(type_buf) - n, "keyboard %u %s",
                          zmk_rgb_underglow_calc_brt(0).b, on ? "" : "off ");
        }
        if (show & SHOW_PAD) {
            snprintf(type_buf + n, sizeof(type_buf) - n, "trackpad %u %s",
                     MAX(zmk_backlight_calc_brt(0), PAD_LED_MIN), pad_led_on ? "" : "off ");
        }
    }

    char c = type_buf[type_pos];

    type_key_down = !type_key_down;
    raise_zmk_keycode_state_changed_from_encoded(ZMK_HID_USAGE(HID_USAGE_KEY, type_usage(c)),
                                                 type_key_down, k_uptime_get());
    if (!type_key_down) {
        type_pos++;
    }

    k_work_schedule(dwork, K_MSEC(!type_key_down && c == TYPE_LANG2 ? TYPE_LANG_WAIT_MS
                                                                    : TYPE_INTERVAL_MS));
}

static K_WORK_DELAYABLE_DEFINE(tpc_type_work, tpc_type_work_handler);

static void tpc_show(uint8_t what) {
    type_pending |= what;
    k_work_schedule(&tpc_type_work, K_NO_WAIT); /* 入力中なら何もしない（予約済みのまま） */
}

static int tpc_binding_pressed(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    uint8_t show = 0; /* 点灯/消灯は見れば分かるので、文字を入力しない */

    switch (binding->param1) {
    case TPC_CURSOR_DEC:
        cursor_pct = clamp_u16(cursor_pct - CURSOR_STEP, CURSOR_MIN, CURSOR_MAX);
        show = SHOW_CURSOR;
        break;
    case TPC_CURSOR_INC:
        cursor_pct = clamp_u16(cursor_pct + CURSOR_STEP, CURSOR_MIN, CURSOR_MAX);
        show = SHOW_CURSOR;
        break;
    case TPC_SCROLL_DEC:
        scroll_pct = clamp_u16(scroll_pct - SCROLL_STEP, SCROLL_MIN, SCROLL_MAX);
        show = SHOW_SCROLL;
        break;
    case TPC_SCROLL_INC:
        scroll_pct = clamp_u16(scroll_pct + SCROLL_STEP, SCROLL_MIN, SCROLL_MAX);
        show = SHOW_SCROLL;
        break;
    case TPC_RESET:
        cursor_pct = CURSOR_DEFAULT;
        scroll_pct = SCROLL_DEFAULT;
        show = SHOW_CURSOR | SHOW_SCROLL;
        break;
    case TPC_KB_DEC:
        zmk_rgb_underglow_change_brt(-1);
        show = SHOW_KB;
        break;
    case TPC_KB_INC:
        zmk_rgb_underglow_change_brt(1);
        show = SHOW_KB;
        break;
    case TPC_KB_TOG:
        zmk_rgb_underglow_toggle();
        break;
    case TPC_PAD_DEC:
        zmk_backlight_set_brt(MAX(zmk_backlight_calc_brt(-1), PAD_LED_MIN));
        show = SHOW_PAD;
        break;
    case TPC_PAD_INC:
        zmk_backlight_set_brt(zmk_backlight_calc_brt(1));
        show = SHOW_PAD;
        break;
    case TPC_PAD_TOG:
        pad_led_on = !pad_led_on;
        indicator_tp_refresh();
        break;
    default:
        return -ENOTSUP;
    }

    LOG_DBG("trackpad cursor %d%% scroll %d%%", cursor_pct, scroll_pct);
    tpc_schedule_save();
    if (show) {
        tpc_show(show);
    }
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
    {.display_name = "Keyboard Light Dimmer", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_KB_DEC},
    {.display_name = "Keyboard Light Brighter", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_KB_INC},
    {.display_name = "Keyboard Light On/Off", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_KB_TOG},
    {.display_name = "Trackpad LED Dimmer", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_PAD_DEC},
    {.display_name = "Trackpad LED Brighter", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_PAD_INC},
    {.display_name = "Trackpad LED On/Off", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = TPC_PAD_TOG},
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
