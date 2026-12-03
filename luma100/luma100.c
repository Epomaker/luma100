// Copyright 2025 Epomaker (@Epomaker)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "modules/luma100_internal.h"

// Board lifecycle and task scheduling; implementations live in modules/.
// The original RGB blink handler undefines this feature before post-init.
#undef HS_RGB_BLINK_INDEX_REC

void keyboard_post_init_kb(void) {
#ifdef CONSOLE_ENABLE
    debug_enable = true;
#endif

    eeconfig_confinfo_init();

#ifdef LED_POWER_EN_PIN
    gpio_set_pin_output(LED_POWER_EN_PIN);
    gpio_write_pin_high(LED_POWER_EN_PIN);
#endif

#ifdef HS_LED_BOOSTING_PIN
    gpio_set_pin_output(HS_LED_BOOSTING_PIN);
    gpio_write_pin_high(HS_LED_BOOSTING_PIN);
#endif

#ifdef HS_BT_DEF_PIN
    setPinInputHigh(HS_BT_DEF_PIN);
#endif

#ifdef HS_2G4_DEF_PIN
    setPinInputHigh(HS_2G4_DEF_PIN);
#endif

#ifdef HS_MODE_SW_PIN
    setPinInputHigh(HS_MODE_SW_PIN);
#endif

#ifdef USB_POWER_EN_PIN
    gpio_set_pin_output(USB_POWER_EN_PIN);
    gpio_write_pin_low(USB_POWER_EN_PIN);
#endif

#ifdef HS_LED_DCDC_PIN
    gpio_set_pin_output(HS_LED_DCDC_PIN);
    gpio_write_pin_high(HS_LED_DCDC_PIN);
#endif

#ifdef HS_BAT_CABLE_PIN
    setPinInput(HS_BAT_CABLE_PIN);
#endif

#ifdef BAT_FULL_PIN
    setPinInputHigh(BAT_FULL_PIN);
#endif

#ifdef RGB_MATRIX_BLINK_INDEX_BAT
    rgb_matrix_blink_set_interval_times(RGB_MATRIX_BLINK_INDEX_BAT, 200, 0xFF);
    rgb_matrix_blink_set(RGB_MATRIX_BLINK_INDEX_BAT);
#endif

#ifdef RGB_MATRIX_BLINK_INDEX_IND
    rgb_matrix_blink_set_interval_times(RGB_MATRIX_BLINK_INDEX_IND, 200, 0xFF);
    rgb_matrix_blink_set(RGB_MATRIX_BLINK_INDEX_IND);
#endif

#ifdef HS_RGB_BLINK_INDEX_REC
    rgb_matrix_blink_set_interval_times(HS_RGB_BLINK_INDEX_REC, 200, 0xFF);
    rgb_matrix_blink_set(HS_RGB_BLINK_INDEX_REC);
#endif

#ifdef WIRELESS_ENABLE
    wireless_init();
#    if (!(defined(HS_BT_DEF_PIN) && defined(HS_2G4_DEF_PIN)))

    wireless_devs_change(!DEVS_USB, confinfo.devs, false);

#    endif

    post_init_timer = timer_read32();
#endif

    keyboard_post_init_user();

    rgbrec_init(confinfo.record_channel);

    start_hsv = rgb_matrix_get_hsv();
    if (!rgblight_is_enabled()) luma100_rgblight_mark_off();
    matrix_init_user();
}

void housekeeping_task_user(void) { // loop
    luma100_battery_task();

    if (confinfo.system_flag == true) {
        if (keymap_is_mac_system()) { // mac system
            keymap_config.nkro = false;
        } else if (!keymap_is_mac_system()) { // win system nkro
            keymap_config.nkro = true;
        }
        confinfo.system_flag = false;
    }

    hs_usb_quick_start_task();

    extern bool jumpboot_flag;
    if (jumpboot_flag) {
        reset_keyboard();
    }
}
