/*
 * Copyright (c) 2023 ZitaoTech
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/led.h>
#include <zephyr/logging/log.h>

#include <zmk/rgb_underglow.h>
#include <zmk/event_manager.h>
#include <zmk/activity.h>
#include <zmk/keymap.h>
#include <zmk/events/activity_state_changed.h>

#include "profile_layer.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

BUILD_ASSERT(DT_HAS_CHOSEN(zmk_keyboard_backlight),
             "keyboard_backlight: No zmk_keyboard_backlight chosen node found");

static const struct device *const indiled_dev = DEVICE_DT_GET(DT_CHOSEN(zmk_keyboard_backlight));

#define CHILD_COUNT(...) +1
#define DT_NUM_CHILD(node_id) (DT_FOREACH_CHILD(node_id, CHILD_COUNT))
#define INDICATOR_LED_NUM_LEDS (DT_NUM_CHILD(DT_CHOSEN(zmk_keyboard_backlight)))

/*
 * レイヤー1〜3にいる間は、1秒ごとにレイヤー番号と同じ回数だけ光らせる。
 * 少し見れば、今どのレイヤーにいるか分かるようにするため（2秒周期では、レイヤー1の点滅が少なすぎた）。
 */
#define BLINK_LAYER_MAX 3
#define BLINK_SLOT_MS 100
#define BLINK_SLOTS 10 /* 100ms × 10 = 1秒 */

/* 明るさの設定が 0 でもレイヤーが分かるよう、点滅はこれより暗くしない */
#define BLINK_BRT_MIN 10

static bool prev_active = false;
static int prev_layer = -1;
static int blink_slot = 0;

static struct k_work_delayable polling_work;
static struct k_work_delayable blink_work;

static void set_led_brightness(uint8_t level) {
    if (!device_is_ready(indiled_dev)) {
        LOG_ERR("Indicator LED device not ready");
        return;
    }
    for (int i = 0; i < INDICATOR_LED_NUM_LEDS; i++) {
        int err = led_set_brightness(indiled_dev, i, level);
        if (err < 0) {
            LOG_ERR("Failed to set LED[%d] brightness: %d", i, err);
        }
    }
}

/* 設定されているバックライトの明るさ（点灯/消灯とは関係なく、最後に設定した値） */
static uint8_t configured_brightness(void) { return zmk_rgb_underglow_calc_brt(0).b; }

static bool backlight_on(void) {
    bool on = true;

    return zmk_rgb_underglow_get_state(&on) < 0 || on;
}

static void blink_work_handler(struct k_work *work) {
    if (prev_layer < 1 || prev_layer > BLINK_LAYER_MAX) {
        return;
    }

    /*
     * 偶数番目の枠で光る。明るさは毎回読み直し、点滅中の設定変更をすぐ反映する。
     * 消灯の設定は電池を節約するためのもので、短い点滅には適用しない。
     */
    bool lit = blink_slot % 2 == 0 && blink_slot / 2 < prev_layer;

    set_led_brightness(lit ? MAX(configured_brightness(), BLINK_BRT_MIN) : 0);
    blink_slot = (blink_slot + 1) % BLINK_SLOTS;
    k_work_reschedule(&blink_work, K_MSEC(BLINK_SLOT_MS));
}

static void polling_work_handler(struct k_work *work) {
    bool active = (zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE);
    int current_layer = zmk_keymap_highest_layer_active();

    /* iPhone 用の層は DEFAULT に重なるだけなので、DEFAULT と同じ光り方にする（しないと消灯する） */
    if (current_layer == PROFILE_LAYER_LAYER) {
        current_layer = 0;
    }

    if (current_layer != prev_layer || active != prev_active) {
        prev_layer = current_layer;
        prev_active = active;
        k_work_cancel_delayable(&blink_work);

        if (current_layer == 0) {
            set_led_brightness(active && backlight_on() ? configured_brightness() : 0);
        } else if (current_layer <= BLINK_LAYER_MAX) {
            blink_slot = 0;
            k_work_reschedule(&blink_work, K_NO_WAIT);
        } else {
            set_led_brightness(0);
        }
    }

    k_work_reschedule(&polling_work, K_MSEC(100));
}

static int keyboardbacklight_init(void) {
    if (!device_is_ready(indiled_dev)) {
        LOG_ERR("LED indicator device not ready");
        return -ENODEV;
    }

    prev_active = (zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE);
    prev_layer = -1;

    k_work_init_delayable(&polling_work, polling_work_handler);
    k_work_init_delayable(&blink_work, blink_work_handler);

    k_work_reschedule(&polling_work, K_MSEC(100));
    return 0;
}

SYS_INIT(keyboardbacklight_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
