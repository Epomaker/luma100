// Copyright 2025 Epomaker (@Epomaker)
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include QMK_KEYBOARD_H
#include "wls/wls.h"
#include "rgb_record/rgb_record.h"
#include "rgb_record/rgb_rgblight.h"

#ifdef WIRELESS_ENABLE
#    include "wireless.h"
#    include "usb_main.h"
#    include "lowpower.h"
#    include "rgb_matrix_blink.h"
#endif

// Persistent configuration. Keep the EEPROM representation unchanged.
typedef union {
    uint32_t raw;
    struct {
        uint8_t system_flag : 1;
        uint8_t devs : 3;
        uint8_t record_channel : 4;
        uint8_t record_last_mode;
        uint8_t last_btdevs : 3;
        uint8_t ctrl_app_flag : 1;
        uint8_t rgb_enable : 1;
        uint8_t rgblight_flag : 1;
        uint8_t hs_rgb_tog : 1;
        uint8_t sleep_timeout : 3;
    };
} confinfo_t;

extern confinfo_t confinfo;

// Logical layers shared by the keyboard callbacks.
enum layers {
    _BL = 0,
    _FL,
    _MBL,
    _MFL,
    _FBL,
};

#define keymap_is_mac_system() ((get_highest_layer(default_layer_state) == _MBL) || (get_highest_layer(default_layer_state) == _MFL))
#define keymap_is_base_layer() ((get_highest_layer(default_layer_state) == _BL) || (get_highest_layer(default_layer_state) == _FL))

// Indicator blink state used by the key handler and lighting module.
typedef enum {
    ind_state_none = 0,
    ind_state_exec,
    ind_state_blink3,
    ind_state_blinkon,
    ind_state_blinkoff,
} ind_status_t;

// Wireless and battery state shared with the keyboard lifecycle.
extern uint32_t post_init_timer;
extern bool     charging_state;
extern bool     bat_full_flag;
extern bool     lower_sleep;

// State shared by key handling and lighting.
extern bool test_white_light_flag;
extern HSV  start_hsv;
extern bool no_record_fg;
extern bool hs_color_test;
extern bool hs_frequency_test;
extern bool Mode_Query;
extern bool hs_rgb_tog_flag;

// Settings and reset.
void eeconfig_confinfo_init(void);
void eeconfig_confinfo_update(void);
void hs_reset_settings(void);
bool hs_reset_settings_user(void);
void luma100_reset_hold_set(bool pressed);
void luma100_reset_hold_task(void);

// Lighting.
extern uint8_t buff[];
void           ind_set_blink(ind_status_t status);
void           im_rgblight_increase(void);
void           luma100_rgblight_mark_off(void);
void           rgb_matrix_wls_indicator(void);
void           hs_rgb_blink_hook_user(void);

// Wireless and battery.
bool process_record_wls(uint16_t keycode, keyrecord_t *record);
void luma100_battery_task(void);
void hs_usb_quick_start_task(void);

// Keyboard lifecycle.
void matrix_init_user(void);
void keyboard_post_init_kb(void);
