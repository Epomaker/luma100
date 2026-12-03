// Copyright 2025 Epomaker (@Epomaker)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "luma100_internal.h"

// Key handling and shared lighting/test state.
bool test_white_light_flag = false;
HSV  start_hsv;
bool no_record_fg;
bool hs_color_test;
bool hs_frequency_test;
bool Mode_Query      = false;
bool hs_rgb_tog_flag = false;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (test_white_light_flag && record->event.pressed) {
        test_white_light_flag = false;
        rgb_matrix_set_color_all(0x00, 0x00, 0x00);
    }

    if (*md_getp_state() == MD_STATE_CONNECTED && record->event.pressed) {
        hs_rgb_blink_set_timer(timer_read32());
    }

    switch (keycode) {
        case MO(_FL):
        case MO(_MFL): {
            if (!record->event.pressed) {
                if (rgbrec_is_started()) {
                    if (no_record_fg == true) {
                        no_record_fg = false;
                        rgbrec_register_record(keycode, record);
                    }
                    no_record_fg = true;
                }
                Mode_Query      = false;
                hs_rgb_tog_flag = false;
            } else {
                Mode_Query = true;
            }
            break;
        }
        case RP_END:
        case RP_P0:
        case RP_P1:
        case RP_P2:
        case RGB_MOD:
            break;
        default: {
            if (rgbrec_is_started()) {
                if (!IS_QK_MOMENTARY(keycode) && record->event.pressed) {
                    rgbrec_register_record(keycode, record);

                    return false;
                }
            }
        } break;
    }

    if (rgbrec_is_started() && (!(keycode == RP_P0 || keycode == RP_P1 || keycode == RP_P2 || keycode == RP_END || keycode == RGB_MOD || keycode == MO(_FL) || keycode == MO(_MFL)))) {
        return false;
    }

    return true;
}

RGB  rgb_test_open;
bool im_test_rate_flag;
bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (process_record_user(keycode, record) != true) {
        return false;
    }

#ifdef WIRELESS_ENABLE
    if (process_record_wls(keycode, record) != true) {
        return false;
    }
#endif

    if ((confinfo.devs != DEVS_USB && *md_getp_state() == MD_STATE_DISCONNECTED)) {
        if (IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode)) {
            return false;
        }
    }

    if (hs_frequency_test && hs_color_test) {
        if (!(keycode >= KC_1 && keycode <= KC_4)) return false;
    }

    switch (keycode) {
        case EX_RATE: {
            if (record->event.pressed) {
                im_test_rate_flag = true;
            } else {
                im_test_rate_flag = false;
            }
            return false;
        } break;
        case KC_CUT: {
            if (record->event.pressed) {
                register_code16(KC_LCTL);
                register_code16(KC_X);
            } else {
                unregister_code16(KC_LCTL);
                unregister_code16(KC_X);
            }
            return false;
        } break;
        case KC_COPY: {
            if (record->event.pressed) {
                register_code16(KC_LCTL);
                register_code16(KC_C);
            } else {
                unregister_code16(KC_LCTL);
                unregister_code16(KC_C);
            }
            return false;
        } break;
        case KC_PASTE: {
            if (record->event.pressed) {
                register_code16(KC_LCTL);
                register_code16(KC_V);
            } else {
                unregister_code16(KC_LCTL);
                unregister_code16(KC_V);
            }
            return false;
        } break;
        case KC_FIND: {
            if (record->event.pressed) {
                register_code16(KC_LCTL);
                register_code16(KC_F);
            } else {
                unregister_code16(KC_LCTL);
                unregister_code16(KC_F);
            }
            return false;
        } break;
        case KC_1: {
            if (hs_frequency_test && hs_color_test) {
                if (record->event.pressed) {
                    md_send_devctrl(0x60);
                    md_rf_send_carrier(0, 5, 0x01);
                }
                return false;
            }
        } break;
        case KC_2: {
            if (hs_frequency_test && hs_color_test) {
                if (record->event.pressed) {
                    md_send_devctrl(0x60);
                    md_rf_send_carrier(19, 5, 0x01);
                }
                return false;
            }
        } break;
        case KC_3: {
            if (hs_frequency_test && hs_color_test) {
                if (record->event.pressed) {
                    md_send_devctrl(0x60);
                    md_rf_send_carrier(39, 5, 0x01);
                }
                return false;
            }
        } break;
        case KC_4: {
            if (hs_frequency_test && hs_color_test) {
                if (record->event.pressed) {
                    md_rf_send_stop();
                }
                return false;
            }
        } break;

        case KC_ENCW: {
            if (record->event.pressed) {
                test_white_light_flag = !test_white_light_flag;
            }
            return false;

        } break;
        case QK_BOOT: {
            if (record->event.pressed) {
                dprintf("into boot!!!\r\n");
                eeconfig_disable();
                bootloader_jump();
            }
        } break;
        case BT_TEST: {
            if (record->event.pressed) {
                md_send_devctrl(0x62);
            }
            return false;
        } break;
        case NK_TOGG: {
            if (record->event.pressed) {
                rgb_matrix_blink_set_color(RGB_MATRIX_BLINK_INDEX_ALL, WIITE_B, 0x00, 0x00);
                rgb_matrix_blink_set_times(RGB_MATRIX_BLINK_INDEX_ALL, 1);
                rgb_matrix_blink_set(RGB_MATRIX_BLINK_INDEX_ALL);
            }
        } break;
        case RL_MOD: {
            if (record->event.pressed) {
                if (confinfo.rgblight_flag == false) {
                    luma100_rgblight_mark_off();
                }
                im_rgblight_increase();
                eeconfig_confinfo_update();
            }

            return false;
        } break;
        case EE_CLR: {
            luma100_reset_hold_set(record->event.pressed);

            return false;
        } break;
        case RGB_SPI: {
            if (record->event.pressed) {
                if (rgb_matrix_get_speed() >= (RGB_MATRIX_SPD_STEP * 5)) {
                    ind_set_blink(ind_state_blink3);
                }
            }
        } break;
        case RGB_SPD: {
            if (record->event.pressed) {
                if (rgb_matrix_get_speed() <= (55 + (RGB_MATRIX_SPD_STEP * 1))) {
                    ind_set_blink(ind_state_blink3);
                    rgb_matrix_set_speed(55 + (RGB_MATRIX_SPD_STEP * 0));
                    return false;
                }
            }
        } break;
        case RGB_VAI: {
            if (hs_rgb_tog_flag) hs_rgb_tog_flag = false;
            if (confinfo.hs_rgb_tog) {
                confinfo.hs_rgb_tog = false;
                return false;
            }

            if (record->event.pressed) {
                eeconfig_confinfo_update();
                if (rgb_matrix_get_val() >= (RGB_MATRIX_MAXIMUM_BRIGHTNESS - RGB_MATRIX_VAL_STEP)) {
                    ind_set_blink(ind_state_blink3);
                }
            }
        } break;
        case RGB_VAD: {
            if (record->event.pressed) {
                if (rgb_matrix_get_val() <= RGB_MATRIX_VAL_STEP) {
                    ind_set_blink(ind_state_blink3);
                    hs_rgb_tog_flag = true;
                    rgb_matrix_set_color_all(0x00, 0x00, 0x00);
                }
            }
        } break;
        case TO(_BL): {
            if (record->event.pressed) {
                if (keymap_is_mac_system()) {
                    rgb_matrix_blink_set_remain_time(HS_RGB_BLINK_INDEX_MAC, 0);
                    rgb_matrix_blink_set_interval_times(HS_RGB_BLINK_INDEX_WIN, 250, 3);
                    rgb_matrix_blink_set(HS_RGB_BLINK_INDEX_WIN);
                    set_single_persistent_default_layer(_BL);
                    layer_move(0);
                    confinfo.system_flag = true;
                    eeconfig_confinfo_update();
                }
            }

            return false;
        } break;
        case TO(_MBL): {
            if (record->event.pressed) {
                if (!keymap_is_mac_system()) {
                    rgb_matrix_blink_set_remain_time(HS_RGB_BLINK_INDEX_WIN, 0);
                    rgb_matrix_blink_set_interval_times(HS_RGB_BLINK_INDEX_MAC, 250, 3);
                    rgb_matrix_blink_set(HS_RGB_BLINK_INDEX_MAC);
                    set_single_persistent_default_layer(_MBL);
                    layer_move(0);
                    confinfo.system_flag = true;
                    eeconfig_confinfo_update();
                }
            }

            return false;
        } break;
        case RP_P1: {
            if (record->event.pressed) {
                rgbrec_end(confinfo.record_channel);
                confinfo.record_channel = 1;
                rgbrec_read_current_channel(confinfo.record_channel);
                eeconfig_confinfo_update();
                rgbrec_show(confinfo.record_channel);
                ind_set_blink(ind_state_none);
            }

            return false;
        } break;
        case RP_P2: {
            if (record->event.pressed) {
                rgbrec_end(confinfo.record_channel);
                confinfo.record_channel = 2;
                rgbrec_read_current_channel(confinfo.record_channel);
                eeconfig_confinfo_update();
                rgbrec_show(confinfo.record_channel);
                ind_set_blink(ind_state_none);
            }

            return false;
        } break;
        case RP_END: {
            if (record->event.pressed) {
                if (rgb_matrix_get_mode() != RGB_MATRIX_CUSTOM_RGBR_PLAY) {
                    return false;
                }
                if (!rgbrec_is_started()) {
                    rgbrec_start(confinfo.record_channel);
                    no_record_fg = false;
                    rgbrec_set_close_all(HSV_BLACK);
                    ind_set_blink(ind_state_blinkon);
                } else {
                    rgbrec_end(confinfo.record_channel);
                    ind_set_blink(ind_state_none);
                }
                dprintf("confinfo.record_last_mode = %d\r\n", confinfo.record_last_mode);
            }

            return false;
        } break;
        case RGB_MOD: {
            if (record->event.pressed) {
                if (rgb_matrix_get_mode() == RGB_MATRIX_CUSTOM_RGBR_PLAY) {
                    if (rgbrec_is_started()) {
                        rgbrec_read_current_channel(confinfo.record_channel);
                        rgbrec_end(confinfo.record_channel);
                        no_record_fg = false;
                    }
                    if (confinfo.record_last_mode != 0xFF)
                        rgb_matrix_mode(confinfo.record_last_mode);
                    else
                        rgb_matrix_mode(RGB_MATRIX_DEFAULT_MODE);
                    eeconfig_confinfo_update();
                    dprintf("confinfo.record_last_mode = %d\r\n", confinfo.record_last_mode);
                    start_hsv = rgb_matrix_get_hsv();
                    return false;
                }
                record_rgbmatrix_increase(&(confinfo.record_last_mode));
                eeconfig_confinfo_update();
                start_hsv = rgb_matrix_get_hsv();
            }

            return false;
        } break;
        case RGB_HUI: {
            if (record->event.pressed) {
                record_color_hsv(true);
            }

            return false;
        } break;
        case KC_LCMD: {
            if (keymap_is_mac_system()) {
                if (keymap_config.no_gui && !rgbrec_is_started()) {
                    if (record->event.pressed) {
                        register_code16(KC_LCMD);
                    } else {
                        unregister_code16(KC_LCMD);
                    }
                }
            }

            return true;
        } break;
        case KC_RCMD: {
            if (keymap_is_mac_system()) {
                if (keymap_config.no_gui && !rgbrec_is_started()) {
                    if (record->event.pressed) {
                        register_code16(KC_RCMD);
                    } else {
                        unregister_code16(KC_RCMD);
                    }
                }
            }

            return true;
        } break;
        case HS_BATQ: {
            extern bool rk_bat_req_flag;
            rk_bat_req_flag = record->event.pressed;
            return false;
        } break;
        case HS_SIRI: {
            if (record->event.pressed) {
                register_code(KC_LCMD);
                register_code(KC_SPC);
                wait_ms(20);
            } else {
                unregister_code(KC_SPC);
                unregister_code(KC_LCMD);
            }
            return false;
        } break;
        case HS_TASK: {
            if (record->event.pressed) {
                register_code16(KC_LALT);
                register_code16(KC_TAB);
            } else {
                unregister_code16(KC_LALT);
                unregister_code16(KC_TAB);
            }
            return false;
        } break;
        case HS_DKT: {
            if (record->event.pressed) {
                register_code16(KC_LGUI);
                register_code16(KC_D);
            } else {
                unregister_code16(KC_LGUI);
                unregister_code16(KC_D);
            }
            return false;
        } break;
        case KC_MCTL: {
            if (record->event.pressed) {
                register_code16(KC_LCMD);
                register_code16(KC_TAB);
                wait_ms(20);
            } else {
                unregister_code(KC_LCMD);
                unregister_code(KC_TAB);
            }
            return false;
        } break;
        case KC_APP: {
            if ((!keymap_is_mac_system() && keymap_config.no_gui)) return false;
        } break;
        case RGB_TOG: {
            if (record->event.pressed) {
                confinfo.hs_rgb_tog = !confinfo.hs_rgb_tog;
                if (confinfo.hs_rgb_tog) {
                    hs_rgb_tog_flag = true;
                } else {
                    hs_rgb_tog_flag = false;
                }
                eeconfig_confinfo_update();
            }
            return false;
        } break;

        default:
            break;
    }

    return true;
}

// Factory-test selection from the startup matrix.
void matrix_init_user(void) {
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            if (matrix_is_on(row, col)) {
                if (row == 5 && col == 0) {
                    hs_color_test = true;
                }

                if (row == 0 && col == 0) {
                    hs_frequency_test = true;
                }
            }
        }
    }
}
