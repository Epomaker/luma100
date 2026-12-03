// Copyright 2025 Epomaker (@Epomaker)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "luma100_internal.h"

typedef struct {
    bool     active;
    uint32_t timer;
    uint32_t interval;
    uint32_t times;
    uint8_t  index;
    RGB      rgb;
    void (*blink_cb)(uint8_t);
} hs_rgb_indicator_t;

// Side-light mode state.
uint8_t        buff[] = {14, 8, 2, 1, 1, 1, 1, 1, 1, 1, 0};
static uint8_t mode   = 0;

void luma100_rgblight_mark_off(void) {
    mode = 10;
}

// RGB blink table and indicator callbacks.
void        bat_indicators_hook(uint8_t index);
void        ind_indicators_hook(uint8_t index);
void        nkr_indicators_hook(uint8_t index);
blink_rgb_t blink_rgbs[RGB_MATRIX_BLINK_COUNT] = {
    {.index = HS_RGB_BLINK_INDEX_USB, .interval = 250, .times = 3, .color = {.r = 0xFF, .g = 0xFF, .b = 0xFF}, .blink_cb = NULL}, {.index = HS_RGB_BLINK_INDEX_WIN, .interval = 250, .times = 1, .color = {.r = 0xFF, .g = 0xFF, .b = 0xFF}, .blink_cb = NULL}, {.index = HS_RGB_BLINK_INDEX_MAC, .interval = 250, .times = 1, .color = {.r = 0xFF, .g = 0xFF, .b = 0xFF}, .blink_cb = NULL}, {.index = RGB_MATRIX_BLINK_INDEX_BAT, .interval = 250, .times = 3, .color = {.r = 0x00, .g = 0x00, .b = 0x00}, .blink_cb = bat_indicators_hook}, {.index = RGB_MATRIX_BLINK_INDEX_IND, .interval = 250, .times = 3, .color = {.r = 0x00, .g = 0x00, .b = 0x00}, .blink_cb = ind_indicators_hook}, {.index = RGB_MATRIX_BLINK_INDEX_ALL, .interval = 250, .times = 3, .color = {.r = WIITE_B, .g = 0x00, .b = 0x00}, .blink_cb = nkr_indicators_hook},
};

void nkr_indicators_hook(uint8_t index) {
    if (index == RGB_MATRIX_BLINK_INDEX_ALL) {
        if ((blink_rgbs[RGB_MATRIX_BLINK_COUNT - 1].color.r == WIITE_B) && (blink_rgbs[RGB_MATRIX_BLINK_COUNT - 1].color.g == 0x00) && (blink_rgbs[RGB_MATRIX_BLINK_COUNT - 1].color.b == 0x00)) {
            if (rgb_matrix_blink_set_color(index, 0x00, 0x00, WIITE_B) != true) {
                dprintf("RGB_BLUE again\n");
            }
            rgb_matrix_blink_set_times(index, 1);
            rgb_matrix_blink_set(index);
            dprintf("GREEM\r\n");
        } else if ((blink_rgbs[RGB_MATRIX_BLINK_COUNT - 1].color.r == 0x00) && (blink_rgbs[RGB_MATRIX_BLINK_COUNT - 1].color.g == 0x00) && (blink_rgbs[RGB_MATRIX_BLINK_COUNT - 1].color.b == WIITE_B)) {
            if (rgb_matrix_blink_set_color(index, 0x00, WIITE_B, 0x00) != true) {
                dprintf("RGB_GREEN again\n");
            }
            rgb_matrix_blink_set_times(index, 1);
            rgb_matrix_blink_set(index);
            dprintf("BLUE\r\n");
        }
    }
}

void bat_indicators_hook(uint8_t index) {
    static uint32_t battery_process_time = 0;
    static bool     bat_flip             = true;
    static uint32_t low_power_time       = 0;
    static uint32_t charge_time          = 0;
    bool            low_power_flag       = true;
    bool            charge_flag          = true;

    if (charging_state && ((bat_full_flag))) { // power full
        low_power_time       = timer_read32();
        charge_time          = timer_read32();
        charge_flag          = true;
        low_power_flag       = true;
        battery_process_time = 0;
        bat_flip             = true;
        rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
        rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
    } else if (charging_state) { // charing...
        low_power_time       = timer_read32();
        low_power_flag       = true;
        battery_process_time = 0;
        bat_flip             = true;
        if (charge_flag == true) {
            if (timer_elapsed32(charge_time) > 5000) {
                charge_flag = false;
                rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
                rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
            } else {
                rgb_matrix_blink_set_color(index, 0xFF, 0x00, 0x00);
                rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
            }
        } else {
            rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
            rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
        }

    } else if (*md_getp_bat() <= BATTERY_CAPACITY_LOW) { // low power
        charge_time = timer_read32();
        charge_flag = true;
        if (low_power_flag == true) {
            if (timer_elapsed32(low_power_time) > 5000) {
                low_power_flag = false;
                rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
                rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
            } else {
                if (bat_flip) {
                    rgb_matrix_blink_set_color(index, 0xFF, 0x00, 0x00);
                    rgb_matrix_blink_set_interval_times(index, 500, 1);
                } else {
                    rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
                    rgb_matrix_blink_set_interval_times(index, 500, 0xFF);
                }
            }
        } else {
            rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
            rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
        }

        // bat_flip = !bat_flip;

        if (*md_getp_bat() <= BATTERY_CAPACITY_STOP) {
            if (!battery_process_time) {
                battery_process_time = timer_read32();
            }

            if (battery_process_time && timer_elapsed32(battery_process_time) > 20000) {
                battery_process_time = 0;
                lower_sleep          = true;
                md_send_devctrl(MD_SND_CMD_DEVCTRL_USB);
                lpwr_set_timeout_manual(true);
            }
        }
    } else {
        charge_time          = timer_read32();
        low_power_time       = timer_read32();
        charge_flag          = true;
        low_power_flag       = true;
        battery_process_time = 0;
        bat_flip             = true;
        rgb_matrix_blink_set_color(index, 0x00, 0x00, 0x00);
        rgb_matrix_blink_set_interval_times(index, 300, 0xFF);
    }

    rgb_matrix_blink_set(index);
}

ind_status_t ind_status = ind_state_none;

void ind_indicators_hook(uint8_t index) {
    switch (ind_status) {
        case ind_state_none: {
            rgb_matrix_blink_set_color(index, host_keyboard_led_state().caps_lock, !keymap_is_mac_system() ? keymap_config.no_gui : 0, 0x00);
            rgb_matrix_blink_set_interval_times(index, 50, 0xFF);
        } break;
        case ind_state_blink3: {
            rgb_matrix_blink_set_color(index, 0xFF, 0xFF, 0xFF);
            rgb_matrix_blink_set_interval_times(index, 200, 3);
            ind_status = ind_state_exec;
        } break;
        case ind_state_blinkon: {
            rgb_matrix_blink_set_color(index, 0xFF, 0xFF, 0xFF);
            rgb_matrix_blink_set_interval_times(index, 200, 1);
        } break;
        case ind_state_blinkoff: {
            ind_status = ind_state_none;
            ind_indicators_hook(index);
        } break;
        case ind_state_exec: {
            ind_status = ind_state_none;
            ind_indicators_hook(index);
        } break;
        default:
            break;
    }

    rgb_matrix_blink_set(index);
}

void ind_set_blink(ind_status_t status) {
    ind_status = status;
    rgb_matrix_blink_set_remain_time(RGB_MATRIX_BLINK_INDEX_IND, 0x00);
    ind_indicators_hook(RGB_MATRIX_BLINK_INDEX_IND);
}

bool rgb_matrix_blink_user(blink_rgb_t *blink_rgb) {
    static uint32_t test_breath_time = 0;
    static uint8_t  test_breath      = 0;
    static bool     test_breath_flag = false;
    switch (blink_rgb->index) {
        case RGB_MATRIX_BLINK_INDEX_BAT: {
            if (test_white_light_flag == true) {
                return false;
            }

            if (blink_rgb->flip) {
                if (blink_rgb->color.r) {
                    if (!test_breath_flag) {
                        if (timer_elapsed32(test_breath_time) > 2) {
                            test_breath_time = timer_read32();
                            test_breath++;
                        }
                        if (test_breath >= 200) {
                            test_breath_flag = true;
                        }
                    } else {
                        if (timer_elapsed32(test_breath_time) > 2) {
                            test_breath_time = timer_read32();
                            test_breath--;
                        }
                        if (test_breath <= 0) {
                            test_breath_flag = false;
                        }
                    }
                    rgb_matrix_set_color(HS_MATRIX_BLINK_INDEX_BAT, test_breath, 0x00, 0x00);
                }
            } else {
                rgb_matrix_set_color(HS_MATRIX_BLINK_INDEX_BAT, 0x00, 0x00, 0x00);
            }
            return false;
        } break;

        case RGB_MATRIX_BLINK_INDEX_IND: {
            switch (ind_status) {
                case ind_state_none: {
                    return false;
                } break;
                case ind_state_blinkon:
                case ind_state_blinkoff: {
                    if (!blink_rgb->flip) {
                        // rgb_matrix_set_color(HS_RGB_BLINK_INDEX_REC, blink_rgb->color.r, blink_rgb->color.g, blink_rgb->color.b);
                    }
                } break;
                case ind_state_exec: {
                    if (rgbrec_is_started()) {
                        return false;
                    }

                    if (blink_rgb->flip) {
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_VAI, blink_rgb->color.r, blink_rgb->color.g, blink_rgb->color.b);
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_VAD, blink_rgb->color.r, blink_rgb->color.g, blink_rgb->color.b);
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_SPI, blink_rgb->color.r, blink_rgb->color.g, blink_rgb->color.b);
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_SPD, blink_rgb->color.r, blink_rgb->color.g, blink_rgb->color.b);
                    } else {
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_VAI, 0x00, 0x00, 0x00);
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_VAD, 0x00, 0x00, 0x00);
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_SPI, 0x00, 0x00, 0x00);
                        rgb_matrix_set_color(HS_RGB_BLINK_INDEX_SPD, 0x00, 0x00, 0x00);
                    }
                } break;
                default:
                    break;
            }

            return false;
        } break;
#undef HS_RGB_BLINK_INDEX_REC
#ifdef HS_RGB_BLINK_INDEX_REC
        case HS_RGB_BLINK_INDEX_REC: {
        } break;
#endif
        default: {
            if (test_white_light_flag) {
                return false;
            }
            if (rgbrec_is_started()) {
                return false;
            }
        } break;
    }

    return true;
}

// Side-light mode cycling.
void im_rgblight_increase(void) {
    HSV     rgb;
    uint8_t moude;
    moude = rgblight_get_mode();

    if (moude == 1) {
        rgb = rgblight_get_hsv();
        if (rgb.h == 0 && rgb.s != 0)
            mode = 3;
        else
            mode = 9;
        switch (rgb.h) {
            case 40:
                mode = 4;
                break;
            case 80:
                mode = 5;
                break;
            case 120:
                mode = 6;
                break;
            case 160:
                mode = 7;
                break;
            case 200:
                mode = 8;
                break;
            default:
                break;
        }
    }
    mode++;
    dprintf("mode = %d\r\n", mode);
    if (mode == 11) mode = 0;
    if (mode == 10) {
        rgb = rgblight_get_hsv();
        rgblight_sethsv(0, 255, rgb.v);
        rgblight_disable();
        confinfo.rgblight_flag = false;
    } else {
        rgblight_enable();

        rgblight_mode(buff[mode]);
        confinfo.rgblight_flag = true;
    }
    rgb = rgblight_get_hsv();
    switch (mode) {
        case 3:
            rgblight_sethsv(0, 255, rgb.v);
            break;
        case 4:
            rgblight_sethsv(40, 255, rgb.v);
            break;
        case 5:
            rgblight_sethsv(80, 255, rgb.v);
            break;
        case 6:
            rgblight_sethsv(120, 255, rgb.v);
            break;
        case 7:
            rgblight_sethsv(160, 255, rgb.v);
            break;
        case 8:
            rgblight_sethsv(200, 255, rgb.v);
            break;
        case 9:
            rgblight_sethsv(0, 0, rgb.v);
            break;
        case 0:
            rgblight_set_speed(255);
            break;
        default:
            rgblight_set_speed(200);
            break;
    }
}

// Rendering, factory test and reset feedback.
bool hs_reset_settings_user(void) {
    rgb_matrix_blink_set_color(RGB_MATRIX_BLINK_INDEX_ALL, WIITE_B, WIITE_B, WIITE_B);
    rgb_matrix_blink_set_interval_times(RGB_MATRIX_BLINK_INDEX_ALL, 250, 3);
    rgb_matrix_blink_set(RGB_MATRIX_BLINK_INDEX_ALL);

    return true;
}

uint8_t  hs_color_flag;
uint32_t hs_color_time;

void hs_blink_rgb_matrix(uint8_t r, uint8_t g, uint8_t b) {
    int i;
    for (i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        rgb_matrix_set_color(i, r, g, b);
    }
}

bool rgb_matrix_indicators_advanced_kb(uint8_t led_min, uint8_t led_max) {
    if (test_white_light_flag) {
        RGB rgb_test_open = hsv_to_rgb((HSV){.h = 4, .s = 80, .v = RGB_MATRIX_VAL_STEP * 6});
        rgb_matrix_set_color_all(rgb_test_open.r, rgb_test_open.g, rgb_test_open.b);

        return false;
    }

    if (hs_rgb_tog_flag) {
        for (uint8_t i = RGBLED_NUM; i < RGB_MATRIX_LED_COUNT; i++) {
            rgb_matrix_set_color(i, 0x00, 0x00, 0x00);
        }
    }

    if (confinfo.hs_rgb_tog) {
        rgb_matrix_set_color_all(0x00, 0x00, 0x00);
    } else {
        rgb_matrix_blink_task(led_min, led_max);
    }

    luma100_reset_hold_task();

#ifdef RGBLIGHT_ENABLE
    if (rgb_matrix_indicators_advanced_rgblight(led_min, led_max) != true) {
        return false;
    }
#endif

#ifdef WIRELESS_ENABLE
    rgb_matrix_wls_indicator();

#endif

    if (hs_color_test == true && hs_frequency_test == false) {
        if ((timer_elapsed32(hs_color_time) > 4000)) {
            hs_color_time = timer_read32();
            hs_color_flag++;
        }

        switch (hs_color_flag) {
            case 0:
                hs_blink_rgb_matrix(WIITE_B, 0x00, 0x00);
                break;
            case 1:
                hs_blink_rgb_matrix(0x00, WIITE_B, 0x00);
                break;
            case 2:
                hs_blink_rgb_matrix(0x00, 0x00, WIITE_B);
                break;
            case 3:
                hs_blink_rgb_matrix(WIITE_B, WIITE_B, WIITE_B);
                break;

            default:
                hs_color_test = false;
                break;
        }
    }

    uint8_t hs_wir_index = 0;
    switch (wireless_get_current_devs()) { // 当前是在未连接的情况下指示灯白光呼吸状态，连接成功是亮白色
        case DEVS_BT1:
            hs_wir_index = HS_RGB_BLINK_INDEX_BT1;
            break;
        case DEVS_BT2:
            hs_wir_index = HS_RGB_BLINK_INDEX_BT2;
            break;
        case DEVS_BT3:
            hs_wir_index = HS_RGB_BLINK_INDEX_BT3;
            break;
        case DEVS_2G4:
            hs_wir_index = HS_RGB_BLINK_INDEX_2G4;
            break;
        case DEVS_USB:
            hs_wir_index = HS_RGB_BLINK_INDEX_USB;
            break;
    }

    if (wireless_get_current_devs() != DEVS_USB) {    // 在关灯状态
        if (*md_getp_state() == MD_STATE_CONNECTED) { // 设备连接成功常亮白色

        } else if (*md_getp_state() == MD_STATE_PAIRING) { // 正在配对
            rgb_matrix_blink_task(led_min, led_max);
        } else { // 未连接成功呼吸模式
            static uint16_t hs_b_timer         = 0;
            static uint8_t  breathe_brightness = 0;    // 当前亮度
            static bool     breathe_direction  = true; // 1=变亮, -1=变暗
            uint8_t         step               = 1;    // 每次变化步进值

            if (timer_elapsed32(hs_b_timer) > 3) {
                hs_b_timer = timer_read32();

                // 边界处理：到达亮度上下限后反向
                if (breathe_direction) {
                    breathe_brightness += step;
                    if (breathe_brightness >= 255) {
                        breathe_brightness = 255;
                        breathe_direction  = false;
                    }
                } else {
                    breathe_brightness -= step;
                    if (breathe_brightness <= 0) {
                        breathe_brightness = 0;
                        breathe_direction  = true;
                    }
                }
            }
            rgb_matrix_set_color(hs_wir_index, breathe_brightness, breathe_brightness, breathe_brightness);
        }
    }

    if (Mode_Query) {
        if (wireless_get_current_devs() != DEVS_USB) {    //
            if (*md_getp_state() == MD_STATE_CONNECTED) { // 设备连接成功常亮白色
                rgb_matrix_set_color(hs_wir_index, 0xff, 0xff, 0xff);
            }
        }

        if (keymap_is_mac_system()) {
            rgb_matrix_set_color(HS_RGB_BLINK_INDEX_MAC, 0xff, 0xff, 0xff);
        } else {
            rgb_matrix_set_color(HS_RGB_BLINK_INDEX_WIN, 0xff, 0xff, 0xff);
        }

        if (!rgbrec_is_started() && host_keyboard_led_state().caps_lock) {
            rgb_matrix_set_color(HS_RGB_INDEX_CAP_LOCK, 0xff, 0xff, 0xff);
        }

        if (!rgbrec_is_started() && host_keyboard_led_state().num_lock) {
            rgb_matrix_set_color(HS_RGB_INDEX_NUM_LOCK, 0xff, 0xff, 0xff);
        }

        if (!rgbrec_is_started() && !keymap_is_mac_system() && keymap_config.no_gui) {
            rgb_matrix_set_color(HS_RGB_INDEX_WIN_LOCK, 0xff, 0xff, 0xff);
        }

        query();
    } else {
        if (!rgbrec_is_started() && host_keyboard_led_state().caps_lock) {
            rgb_matrix_set_color(HS_RGB_INDEX_CAP_LOCK, 0xff, 0xff, 0xff);
        }

        if (!rgbrec_is_started() && host_keyboard_led_state().num_lock) {
            rgb_matrix_set_color(HS_RGB_INDEX_NUM_LOCK, 0xff, 0xff, 0xff);
        }

        if (!rgbrec_is_started() && !keymap_is_mac_system() && keymap_config.no_gui) {
            rgb_matrix_set_color(HS_RGB_INDEX_WIN_LOCK, 0xff, 0xff, 0xff);
        }
    }

    hs_rgb_blink_hook_user();

    return true;
}
