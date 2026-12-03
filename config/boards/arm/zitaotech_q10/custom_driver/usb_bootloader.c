/*
 * USB のシリアルポートが 1200 baud に設定されたら、書き込みモード（UF2 ブートローダー）で再起動する。
 *
 * scripts/flash.py が、キーボードのキーを押さずにファームウェアを書き込むために使う。
 * 1200 baud は Arduino などと同じ合図で、ZMK Studio や通常の通信では使われない。
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart/cdc_acm.h>
#include <zephyr/init.h>
#include <zephyr/sys/reboot.h>

#include <dt-bindings/zmk/reset.h>

#if IS_ENABLED(CONFIG_CDC_ACM_DTE_RATE_CALLBACK_SUPPORT)

#define BOOTLOADER_BAUD 1200

static void usb_bootloader_reboot(struct k_work *work) { sys_reboot(RST_UF2); }

static K_WORK_DELAYABLE_DEFINE(usb_bootloader_work, usb_bootloader_reboot);

static void usb_bootloader_rate_changed(const struct device *dev, uint32_t rate) {
    if (rate == BOOTLOADER_BAUD) {
        /* USB の応答を返し終えてから再起動する */
        k_work_schedule(&usb_bootloader_work, K_MSEC(100));
    }
}

static int usb_bootloader_init(void) {
    return cdc_acm_dte_rate_callback_set(DEVICE_DT_GET(DT_NODELABEL(cdc_acm_uart)),
                                         usb_bootloader_rate_changed);
}

SYS_INIT(usb_bootloader_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

#endif
