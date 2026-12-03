// Copyright 2025 Epomaker (@Epomaker)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "luma100_internal.h"

// Persistent state and the reset-key hold timer.
confinfo_t      confinfo;
static uint32_t ee_clr_timer = 0;

void eeconfig_confinfo_update(void) {
    eeconfig_update_kb(confinfo.raw);
}

uint32_t eeconfig_confinfo_read(void) {
    return eeconfig_read_kb();
}

uint8_t hs_get_sleep_timeout(void) {
    return confinfo.sleep_timeout;
}

void hs_set_sleep_timeout(uint8_t sleep_timeout) {
    confinfo.sleep_timeout = sleep_timeout;
}

bool hs_get_rgb_enable(void) {
#ifdef RGBLIGHT_ENABLE
    return confinfo.rgb_enable;
#else
    return rgb_matrix_config.enable;
#endif
}

void hs_set_rgb_enable(bool state) {
#ifdef RGBLIGHT_ENABLE
    confinfo.rgb_enable = state;
    if (confinfo.rgb_enable)
        rgblight_enable();
    else
        rgblight_disable();
    eeconfig_confinfo_update();
#else
    rgb_matrix_config.enable = state;
#endif
}

void eeconfig_confinfo_default(void) {
    confinfo.record_channel   = 0;
    confinfo.record_last_mode = 0xff;
    confinfo.last_btdevs      = 1;
    confinfo.ctrl_app_flag    = 0;
    confinfo.sleep_timeout    = 7;
    confinfo.rgb_enable       = true;
    confinfo.rgblight_flag    = true;
    confinfo.hs_rgb_tog       = false;
    confinfo.system_flag      = true;
#ifdef WIRELESS_ENABLE
    confinfo.devs = DEVS_USB;
#endif

    confinfo.devs = wireless_get_current_devs();
    eeconfig_init_user_datablock();
    eeconfig_confinfo_update();

#if defined(NKRO_ENABLE) && defined(FORCE_NKRO)
    if (keymap_is_mac_system()) { // mac system
        keymap_config.nkro = false;
    } else if (!keymap_is_mac_system()) { // win system nkro
        keymap_config.nkro = true;
    }
    eeconfig_update_keymap(keymap_config.raw);
#endif

#ifdef RGBLIGHT_ENABLE
    rgblight_mode(buff[0]);
#endif
}

void eeconfig_confinfo_init(void) {
    confinfo.raw = eeconfig_confinfo_read();

    if (!confinfo.raw) {
        eeconfig_confinfo_default();
    }
}

// Called from the existing EE_CLR press/release handler.
void luma100_reset_hold_set(bool pressed) {
    if (pressed) {
        ee_clr_timer = timer_read32();
    } else {
        ee_clr_timer = 0;
    }
}

// Keep reset polling at the original position in RGB rendering.
void luma100_reset_hold_task(void) {
    if (ee_clr_timer && timer_elapsed32(ee_clr_timer) > 3000) {
        hs_reset_settings();
        ee_clr_timer = 0;
    }
}

void hs_reset_settings(void) {
    eeconfig_init();
    eeconfig_update_rgb_matrix_default();
    extern uint32_t suspend_timer;
    suspend_timer = 0;
#ifdef RGBLIGHT_ENABLE
    extern void rgblight_init(void);
    is_rgblight_initialized = false;
    rgblight_init();
    eeconfig_update_rgblight_default();
    rgblight_enable();
#endif

    keymap_config.raw = eeconfig_read_keymap();

#if defined(WIRELESS_ENABLE)
    wireless_devs_change(wireless_get_current_devs(), DEVS_USB, false);
#endif

    if (hs_reset_settings_user() != true) {
        return;
    }
    hs_rgb_blink_set_timer(timer_read32());
    keyboard_post_init_kb();
}
