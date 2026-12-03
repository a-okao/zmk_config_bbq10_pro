/*
 * Copyright (c) 2025 ZitaoTech
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Get current indicator led brightness
 *
 * @return uint8_t valid LED brightness
 */
uint8_t indicator_tp_get_last_valid_brightness(void);

/**
 * @brief LED のオン/オフ（tpc_pad_led_on）を切り替えた直後に呼び、すぐ反映する
 */
void indicator_tp_refresh(void);

#ifdef __cplusplus
}
#endif
