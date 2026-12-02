/*
 * 接続先ごとに上部キーの割り当てを切り替える。
 *
 * キーボードは接続先の機種を判別できないため、BLEプロファイル番号を接続先とみなす。
 * PROFILE_LAYER_BLE_PROFILE に接続中で、かつベース（DEFAULT）レイヤーにいる間だけ、
 * keymap の iphone_layer（上部キー以外は &trans）を重ねて有効にする。
 *
 * ベースにいるかどうかも条件に含めるのは、&to SYM などで別レイヤーへ移ると
 * ZMK が他のレイヤーをすべて無効にするため。条件を毎回評価し直すことで、
 * &to DEFAULT で戻ったときや起動直後にも iPhone 用の割り当てに戻る。
 * keymap 側の &to DEFAULT を専用の behavior に置き換えずに済む。
 */

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>

#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

/* iPhone をつないでいる BLE プロファイル番号（BT_SEL 0） */
#define PROFILE_LAYER_BLE_PROFILE 0
/* keymap 内の iphone_layer の位置。keymap の #define IPHONE と揃えること */
#define PROFILE_LAYER_LAYER 4

static void profile_layer_update(struct k_work *work) {
    struct zmk_endpoint_instance ep = zmk_endpoints_selected();
    bool on_target = ep.transport == ZMK_TRANSPORT_BLE &&
                     ep.ble.profile_index == PROFILE_LAYER_BLE_PROFILE;

    zmk_keymap_layers_state_t others =
        zmk_keymap_layer_state() & ~(BIT(zmk_keymap_layer_default()) | BIT(PROFILE_LAYER_LAYER));
    bool want = on_target && others == 0;

    if (want == zmk_keymap_layer_active(PROFILE_LAYER_LAYER)) {
        return;
    }

    LOG_DBG("profile layer %s", want ? "on" : "off");
    if (want) {
        zmk_keymap_layer_activate(PROFILE_LAYER_LAYER);
    } else {
        zmk_keymap_layer_deactivate(PROFILE_LAYER_LAYER);
    }
}

static K_WORK_DELAYABLE_DEFINE(profile_layer_work, profile_layer_update);

/*
 * イベント処理中にレイヤーを変えると layer_state_changed が再帰的に発生するため、
 * 判定はワークキューに回して、イベント処理が終わってから行う。
 */
static int profile_layer_listener(const zmk_event_t *eh) {
    k_work_reschedule(&profile_layer_work, K_NO_WAIT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(profile_layer, profile_layer_listener);
ZMK_SUBSCRIPTION(profile_layer, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(profile_layer, zmk_layer_state_changed);

/* 起動直後、設定（前回のプロファイル）の読み込みが終わった後にも一度判定する */
static int profile_layer_init(void) {
    k_work_reschedule(&profile_layer_work, K_SECONDS(2));
    return 0;
}

SYS_INIT(profile_layer_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
