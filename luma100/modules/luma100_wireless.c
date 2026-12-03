// Copyright 2025 Epomaker (@Epomaker)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "luma100_internal.h"

// Wireless and battery state (including symbols used by the shared wireless library).
uint32_t post_init_timer  = 0;
uint32_t hs_suspend_timer = 0;
bool     inqbat_flag      = false;
bool     charging_state   = false;
bool     bat_full_flag    = false;
bool     lower_sleep      = false;
bool     linker_ok        = false;
bool     linker_fg        = false;

// USB and power hooks, mode switching and deferred pairing.
#ifdef WIRELESS_ENABLE

void usb_power_connect(void) {
#    ifdef USB_POWER_EN_PIN
    gpio_write_pin_low(USB_POWER_EN_PIN);
#    endif
}

void usb_power_disconnect(void) {
#    ifdef USB_POWER_EN_PIN
    gpio_write_pin_high(USB_POWER_EN_PIN);
#    endif
}
bool temp = false;
void suspend_power_down_kb(void) {
#    ifdef LED_POWER_EN_PIN
    gpio_write_pin_low(LED_POWER_EN_PIN);
#    endif

    suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
#    ifdef LED_POWER_EN_PIN
    gpio_write_pin_high(LED_POWER_EN_PIN);
#    endif

    wireless_devs_change(wireless_get_current_devs(), wireless_get_current_devs(), false);
    suspend_wakeup_init_user();
    hs_rgb_blink_set_timer(timer_read32());
    temp = false;
}

bool lpwr_is_allow_timeout_hook(void) {
    // if (wireless_get_current_devs() == DEVS_USB) {
    //     return false;
    // }

    return true;
}

void wireless_post_task(void) {
    // auto switching devs
    if (post_init_timer && timer_elapsed32(post_init_timer) >= 100) {
        md_send_devctrl(MD_SND_CMD_DEVCTRL_FW_VERSION);   // get the module fw version.
        md_send_devctrl(MD_SND_CMD_DEVCTRL_SLEEP_BT_EN);  // timeout 30min to sleep in bt mode, enable
        md_send_devctrl(MD_SND_CMD_DEVCTRL_SLEEP_2G4_EN); // timeout 30min to sleep in 2.4g mode, enable
        wireless_devs_change(!confinfo.devs, confinfo.devs, false);
        post_init_timer = 0x00;
    }

    hs_mode_scan(false, confinfo.devs, confinfo.last_btdevs);
}
bool     state = false;
uint32_t wls_process_long_press(uint32_t trigger_time, void *cb_arg) {
    uint16_t keycode = *((uint16_t *)cb_arg);

    switch (keycode) {
        case KC_BT1: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_bt) || (mode == hs_wireless) || (mode == hs_none)) {
                wireless_devs_change(wireless_get_current_devs(), DEVS_BT1, true);
                // if (wireless_get_current_devs() != DEVS_BT1) {
                state = true;
                hs_rgb_blink_set_timer(timer_read32());
                // }
            }

        } break;
        case KC_BT2: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_bt) || (mode == hs_wireless) || (mode == hs_none)) {
                wireless_devs_change(wireless_get_current_devs(), DEVS_BT2, true);
                // if (wireless_get_current_devs() != DEVS_BT1) {
                state = true;
                hs_rgb_blink_set_timer(timer_read32());
                // }
            }
        } break;
        case KC_BT3: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_bt) || (mode == hs_wireless) || (mode == hs_none)) {
                wireless_devs_change(wireless_get_current_devs(), DEVS_BT3, true);
                // if (wireless_get_current_devs() != DEVS_BT1) {
                state = true;
                hs_rgb_blink_set_timer(timer_read32());
                // }
            }
        } break;
        case KC_2G4: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_2g4) || (mode == hs_wireless) || (mode == hs_none)) {
                wireless_devs_change(wireless_get_current_devs(), DEVS_2G4, true);
                // if (wireless_get_current_devs() != DEVS_BT1) {
                state = true;
                hs_rgb_blink_set_timer(timer_read32());
                // }
            }
        } break;
        case BT_TEST: {
            // md_send_devctrl(0x62);
            // wait_ms(30);
            // wireless_devs_change(wireless_get_current_devs(), DEVS_BT2, true);
        } break;
        default:
            break;
    }

    return 0;
}

bool process_record_wls(uint16_t keycode, keyrecord_t *record) {
    static uint16_t       keycode_shadow               = 0x00;
    static deferred_token wls_process_long_press_token = INVALID_DEFERRED_TOKEN;

    keycode_shadow = keycode;

#    ifndef WLS_KEYCODE_PAIR_TIME
#        define WLS_KEYCODE_PAIR_TIME 3000
#    endif

#    define WLS_KEYCODE_EXEC(wls_dev)                                                                                          \
        do {                                                                                                                   \
            if (record->event.pressed) {                                                                                       \
                if (wireless_get_current_devs() != wls_dev) wireless_devs_change(wireless_get_current_devs(), wls_dev, false); \
                if (wls_process_long_press_token == INVALID_DEFERRED_TOKEN) {                                                  \
                    wls_process_long_press_token = defer_exec(WLS_KEYCODE_PAIR_TIME, wls_process_long_press, &keycode_shadow); \
                }                                                                                                              \
            } else {                                                                                                           \
                cancel_deferred_exec(wls_process_long_press_token);                                                            \
                wls_process_long_press_token = INVALID_DEFERRED_TOKEN;                                                         \
            }                                                                                                                  \
        } while (false)

    switch (keycode) {
        case BT_TEST: {
            // WLS_KEYCODE_EXEC(wireless_get_current_devs());
        } break;

        case KC_BT1: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_bt) || (mode == hs_wireless) || (mode == hs_none)) {
                WLS_KEYCODE_EXEC(DEVS_BT1);
                if (record->event.pressed) {
                    suspend_wakeup_init();
                    state = false;
                    hs_rgb_blink_set_timer(timer_read32());
                }
            }

        } break;
        case KC_BT2: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_bt) || (mode == hs_wireless) || (mode == hs_none)) {
                WLS_KEYCODE_EXEC(DEVS_BT2);
                if (record->event.pressed) {
                    suspend_wakeup_init();
                    state = false;
                    hs_rgb_blink_set_timer(timer_read32());
                }
            }
        } break;
        case KC_BT3: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_bt) || (mode == hs_wireless) || (mode == hs_none)) {
                WLS_KEYCODE_EXEC(DEVS_BT3);
                if (record->event.pressed) {
                    suspend_wakeup_init();
                    state = false;
                    hs_rgb_blink_set_timer(timer_read32());
                }
            }
        } break;
        case KC_2G4: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_2g4) || (mode == hs_wireless) || (mode == hs_none)) {
                WLS_KEYCODE_EXEC(DEVS_2G4);
                if (record->event.pressed) {
                    suspend_wakeup_init();
                    state = false;
                    hs_rgb_blink_set_timer(timer_read32());
                }
            }
        } break;

        case KC_USB: {
            uint8_t mode = confinfo.devs;
            hs_modeio_detection(true, &mode, confinfo.last_btdevs);
            if ((mode == hs_2g4) || (mode == hs_wireless) || (mode == hs_none)) {
                WLS_KEYCODE_EXEC(DEVS_USB);
                state = false;
                hs_rgb_blink_set_timer(timer_read32());
            }
            rgb_matrix_blink_set_remain_time(HS_RGB_BLINK_INDEX_USB, 0);
            rgb_matrix_blink_set_interval_times(HS_RGB_BLINK_INDEX_USB, 250, 3);
            rgb_matrix_blink_set(HS_RGB_BLINK_INDEX_USB);
        } break;
        default:
            return true;
    }

    return false;
}
#endif

// Recover a stalled USB control endpoint and resync keyboard reports.
volatile uint8_t usb_report_resync = 0;
void             hs_usb_quick_start_task(void) {
                static uint32_t ep0_stuck_since = 0;
                bool            stuck           = false;
                if (USB_DRIVER.ep0state != USB_EP0_STP_WAITING) {
                    stuck = true;
    } else {
                    chSysLock();
                    WB32_USB->INDEX = 0;
                    uint8_t csr0    = WB32_USB->CSR0;
                    chSysUnlock();
                    if (csr0 & USB_CSR0_OUTPKTRDY) stuck = true;
    }
                if (!stuck) {
                    ep0_stuck_since = 0;
    } else {
                    uint32_t now = timer_read32();
                    if (!ep0_stuck_since) {
                        ep0_stuck_since = now;
        } else if ((now - ep0_stuck_since) > 120) {
                        ep0_stuck_since = 0;
                        chSysLock();
                        USB_DRIVER.ep0state = USB_EP0_STP_WAITING;
                        WB32_USB->INDEX     = 0;
                        WB32_USB->CSR0      = USB_CSR0_SENDSTALL | USB_CSR0_SVDOUTPKTRDY;
                        chSysUnlock();
        }
    }

                if (usb_report_resync) {
                    usb_report_resync = 0;
                    send_keyboard_report();
    }
}

// Battery polling and charging/DCDC control.
void luma100_battery_task(void) {
    uint8_t         hs_now_mode;
    static uint32_t hs_current_time;

    charging_state = readPin(HS_BAT_CABLE_PIN);

    bat_full_flag = readPin(BAT_FULL_PIN);

    if (charging_state && (bat_full_flag)) {
        hs_now_mode = MD_SND_CMD_DEVCTRL_CHARGING_DONE;
    } else if (charging_state) {
        hs_now_mode = MD_SND_CMD_DEVCTRL_CHARGING;
    } else {
        hs_now_mode = MD_SND_CMD_DEVCTRL_CHARGING_STOP;
    }

    if (!hs_current_time || timer_elapsed32(hs_current_time) > 1000) {
        hs_current_time = timer_read32();
        md_send_devctrl(hs_now_mode);
        md_send_devctrl(MD_SND_CMD_DEVCTRL_INQVOL);
    }

    if (charging_state) {
        gpio_write_pin_low(HS_LED_DCDC_PIN);
    } else {
        gpio_write_pin_high(HS_LED_DCDC_PIN);
    }
}

// Wireless indicator state and device-change callback.
#ifdef RGB_MATRIX_ENABLE

#    ifdef WIRELESS_ENABLE
bool     wls_rgb_indicator_reset    = false;
uint32_t wls_rgb_indicator_timer    = 0x00;
uint32_t wls_rgb_indicator_interval = 0;
uint32_t wls_rgb_indicator_times    = 0;
uint32_t wls_rgb_indicator_index    = 0;
RGB      wls_rgb_indicator_rgb      = {0};

void rgb_matrix_wls_indicator_set(uint8_t index, RGB rgb, uint32_t interval, uint8_t times) {
    wls_rgb_indicator_timer = timer_read32();

    wls_rgb_indicator_index    = index;
    wls_rgb_indicator_interval = interval;
    wls_rgb_indicator_times    = times * 2;
    wls_rgb_indicator_rgb      = rgb;
}

void wireless_devs_change_kb(uint8_t old_devs, uint8_t new_devs, bool reset) {
    wls_rgb_indicator_reset = reset;

    if (confinfo.devs != wireless_get_current_devs()) {
        confinfo.devs = wireless_get_current_devs();
        if (confinfo.devs > 0 && confinfo.devs < 4) confinfo.last_btdevs = confinfo.devs;
        if (new_devs == DEVS_2G4) confinfo.last_btdevs = 0;
        eeconfig_confinfo_update();
    }

    if (!reset && (wireless_get_current_devs() == new_devs && *md_getp_state() == MD_STATE_CONNECTED)) return;

    switch (new_devs) {
        case DEVS_BT1: {
            if (reset) {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_BT1, (RGB){HS_LBACK_COLOR_BT1}, 200, 1);
            } else {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_BT1, (RGB){HS_PAIR_COLOR_BT1}, 500, 1);
            }
        } break;
        case DEVS_BT2: {
            if (reset) {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_BT2, (RGB){HS_LBACK_COLOR_BT2}, 200, 1);
            } else {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_BT2, (RGB){HS_PAIR_COLOR_BT2}, 500, 1);
            }
        } break;
        case DEVS_BT3: {
            if (reset) {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_BT3, (RGB){HS_LBACK_COLOR_BT3}, 200, 1);
            } else {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_BT3, (RGB){HS_PAIR_COLOR_BT3}, 500, 1);
            }
        } break;
        case DEVS_2G4: {
            if (reset) {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_2G4, (RGB){HS_LBACK_COLOR_2G4}, 200, 1);
            } else {
                rgb_matrix_wls_indicator_set(HS_RGB_BLINK_INDEX_2G4, (RGB){HS_PAIR_COLOR_2G4}, 500, 1);
            }
        } break;
        default:
            break;
    }
}

bool rgb_matrix_wls_indicator_cb(void) {
    if (*md_getp_state() != MD_STATE_CONNECTED) {
        if (!(wireless_get_current_devs() == DEVS_USB && USB_DRIVER.state == USB_ACTIVE)) wireless_devs_change_kb(wireless_get_current_devs(), wireless_get_current_devs(), wls_rgb_indicator_reset);
        return true;
    }

    // refresh led
    led_wakeup();

    return false;
}

void rgb_matrix_wls_indicator(void) {
    if (wls_rgb_indicator_timer) {
        if (timer_elapsed32(wls_rgb_indicator_timer) >= wls_rgb_indicator_interval) {
            wls_rgb_indicator_timer = timer_read32();

            if (wls_rgb_indicator_times) {
                wls_rgb_indicator_times--;
            }

            if (wls_rgb_indicator_times <= 0) {
                wls_rgb_indicator_timer = 0x00;
                if (rgb_matrix_wls_indicator_cb() != true) {
                    return;
                }
            }
        }

        if (wls_rgb_indicator_times % 2) {
            rgb_matrix_set_color(wls_rgb_indicator_index, wls_rgb_indicator_rgb.g, wls_rgb_indicator_rgb.r, wls_rgb_indicator_rgb.b);
        } else {
            rgb_matrix_set_color(wls_rgb_indicator_index, 0x00, 0x00, 0x00);
        }
    }
}
#    endif

#endif

void lpwr_wakeup_hook(void) { // WAKEUP

#ifdef HS_LED_DCDC_PIN
    gpio_write_pin_high(HS_LED_DCDC_PIN);
#endif

    hs_mode_scan(false, confinfo.devs, confinfo.last_btdevs);

#ifdef LED_POWER_EN_PIN
    gpio_write_pin_high(LED_POWER_EN_PIN);
#endif

#ifdef HS_LED_BOOSTING_PIN
    gpio_write_pin_high(HS_LED_BOOSTING_PIN);
#endif
}

void hs_rgb_blink_hook_user(void) {
    static uint32_t connect_ok_time = 0;
    if (wireless_get_current_devs() == DEVS_USB) {
        if (USB_DRIVER.state == USB_ACTIVE) {
            if (linker_ok == false) {
                linker_ok = true;
                linker_fg = true;
            }
            if (timer_elapsed32(connect_ok_time) < HS_SUCCEED_TIME) {
                rgb_matrix_set_color(HS_RGB_BLINK_INDEX_USB, HS_LBACK_COLOR_USB);
            }
        } else {
            linker_ok       = false;
            linker_fg       = false;
            connect_ok_time = timer_read32();
        }
    } else {
        switch (*md_getp_state()) {
            case MD_STATE_DISCONNECTED: {
                linker_ok       = false;
                linker_fg       = false;
                connect_ok_time = timer_read32();
            } break;
            case MD_STATE_PAIRING: {
                linker_ok       = false;
                linker_fg       = false;
                connect_ok_time = timer_read32();
            } break;
            case MD_STATE_CONNECTED: {
                if (linker_ok == false) {
                    if (timer_elapsed32(connect_ok_time) < HS_SUCCEED_TIME) {
                        switch (wireless_get_current_devs()) {
                            case DEVS_2G4:
                                rgb_matrix_set_color(HS_RGB_BLINK_INDEX_2G4, HS_LBACK_COLOR_2G4);
                                break;
                            case DEVS_BT1:
                                rgb_matrix_set_color(HS_RGB_BLINK_INDEX_BT1, HS_LBACK_COLOR_BT1);
                                break;
                            case DEVS_BT2:
                                rgb_matrix_set_color(HS_RGB_BLINK_INDEX_BT2, HS_LBACK_COLOR_BT2);
                                break;
                            case DEVS_BT3:
                                rgb_matrix_set_color(HS_RGB_BLINK_INDEX_BT3, HS_LBACK_COLOR_BT3);
                                break;
                        }
                    } else {
                        linker_ok       = true;
                        connect_ok_time = timer_read32();
                    }
                    linker_fg = true;
                }
            } break;
            default:
                break;
        }
    }
}
