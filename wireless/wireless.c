
// Copyright 2024 Su (@isuua)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "quantum.h"
#include "wireless.h"

#ifndef WLS_INQUIRY_BAT_TIME
#    define WLS_INQUIRY_BAT_TIME 3000
#endif

static uint8_t wls_devs = DEVS_USB;
static bool im_shutdown = false;

void last_matrix_activity_trigger(void);

static void im_board_power_set(bool enable) {
#ifdef HS_LED_BOOSTING_PIN
    gpio_set_pin_output(HS_LED_BOOSTING_PIN);
    if (enable) {
        gpio_write_pin_high(HS_LED_BOOSTING_PIN);
    } else {
        gpio_write_pin_low(HS_LED_BOOSTING_PIN);
    }
#endif

#ifdef LED_POWER_EN_PIN
    gpio_set_pin_output(LED_POWER_EN_PIN);
    if (enable) {
        gpio_write_pin_high(LED_POWER_EN_PIN);
    } else {
        gpio_write_pin_low(LED_POWER_EN_PIN);
    }
#endif

#ifdef POWER_SUPPLY
    gpio_set_pin_output(POWER_SUPPLY);
    if (enable) {
        gpio_write_pin_high(POWER_SUPPLY);
    } else {
        gpio_write_pin_low(POWER_SUPPLY);
    }
#endif
}

bool im_get_shutdown(void) {
    return im_shutdown;
}

bool im_is_allow_sleep_hook(void) __attribute__((weak));
bool im_is_allow_sleep_hook(void) {
    return true;
}

static void im_prepare_sleep(void) {
    lpwr_set_timeout_manual(false);
    lpwr_update_timestamp();
    lpwr_set_state(LPWR_PRESLEEP);
}

static void im_flush_md_tx(uint32_t timeout) {
    uint32_t timer = timer_read32();

    while (smsg_is_busy() && timer_elapsed32(timer) < timeout) {
        md_main_task();
        wait_ms(1);
    }

    if (smsg_is_busy()) {
        smsg_init();
    }
}

static void im_shutdown_task(void) {
    if (!im_is_allow_sleep_hook()) {
        lpwr_set_timeout_manual(false);
        lpwr_update_timestamp();
        lpwr_set_state(LPWR_NORMAL);
        return;
    }

    if (lpwr_get_state() == LPWR_NORMAL) {
        im_prepare_sleep();
        return;
    }

    lpwr_task();
}

void im_set_power_off(void) {
    if (im_shutdown) {
        return;
    }

    clear_keyboard();
#ifdef LED_POWER_EN_PIN
    gpio_set_pin_output(LED_POWER_EN_PIN);
    gpio_write_pin_low(LED_POWER_EN_PIN);
#endif
    md_send_devctrl(MD_SND_CMD_DEVCTRL_USB);
    im_flush_md_tx(500);
    im_shutdown = true;
    im_board_power_set(false);
    im_prepare_sleep();
}

void im_set_power_on(void) {
    const bool was_shutdown = im_shutdown;

    im_board_power_set(true);
    im_shutdown = false;
    lpwr_set_timeout_manual(false);
    lpwr_update_timestamp();
    lpwr_set_state(LPWR_NORMAL);

    if (!was_shutdown) {
        return;
    }

    lpwr_restore_lighting();
    suspend_wakeup_init();
#ifdef LED_POWER_EN_PIN
    gpio_set_pin_output(LED_POWER_EN_PIN);
    gpio_write_pin_high(LED_POWER_EN_PIN);
#endif
    last_matrix_activity_trigger();
    extern matrix_row_t matrix_previous[MATRIX_ROWS];
    memset(matrix_previous, 0, sizeof(matrix_previous));
}

static bool wireless_nkro_has_key(const report_nkro_t *report, uint8_t usageid) {
    uint8_t idx = usageid >> 3;

    return idx < NKRO_REPORT_BITS && (report->bits[idx] & (0x01 << (usageid & 0x07)));
}

uint8_t wireless_keyboard_leds(void);
void wireless_send_keyboard(report_keyboard_t *report);
void wireless_send_nkro(report_nkro_t *report);
void wireless_send_mouse(report_mouse_t *report);
void wireless_send_extra(report_extra_t *report);

host_driver_t wireless_driver = {
    .keyboard_leds = wireless_keyboard_leds,
    .send_keyboard = wireless_send_keyboard,
    .send_nkro     = wireless_send_nkro,
    .send_mouse    = wireless_send_mouse,
    .send_extra    = wireless_send_extra,
};

void wireless_init(void) {

    md_init();
}

uint8_t wireless_keyboard_leds(void) {

    if (im_get_shutdown()) {
        return 0;
    }

    if (*md_getp_state() == MD_STATE_CONNECTED) {
        return *md_getp_indicator();
    }

    return 0;
}

void wireless_send_keyboard(report_keyboard_t *report) {
    if (im_get_shutdown()) {
        return;
    }

    if(MD_STATE_PAIRING == *md_getp_state()){
        return;
    }
    uint8_t wls_report_kb[MD_SND_CMD_KB_LEN] = {0};

    if (*md_getp_state() != MD_STATE_CONNECTED) {
        wireless_devs_change(wls_devs, wls_devs, false);
        return;
    }

    if (report != NULL) {
        memcpy(wls_report_kb, (uint8_t *)report, sizeof(wls_report_kb));
    }
    md_send_kb(wls_report_kb);
}

void wireless_send_nkro(report_nkro_t *report) {
    if (im_get_shutdown()) {
        return;
    }

    static report_keyboard_t temp_report_keyboard = {0};
    static uint8_t wls_report_nkro[MD_SND_CMD_NKRO_LEN] = {0};

    if(MD_STATE_PAIRING == *md_getp_state()){
        return;
    }

    if (*md_getp_state() != MD_STATE_CONNECTED) {
        wireless_devs_change(wls_devs, wls_devs, false);
        return;
    }

    if (report != NULL) {
        report_nkro_t temp_report_nkro = *report;
        temp_report_keyboard.mods = temp_report_nkro.mods;

        // Keep held keys in their original report until they are released.
        for (uint8_t i = 0; i < KEYBOARD_REPORT_KEYS; i++) {
            uint8_t usageid = temp_report_keyboard.keys[i];

            if (usageid && wireless_nkro_has_key(&temp_report_nkro, usageid)) {
                del_key_bit(&temp_report_nkro, usageid);
            } else {
                temp_report_keyboard.keys[i] = 0x00;
            }
        }

        /*
         * A1 and A2 become separate HID reports at the receiver. Moving a held
         * key from A2 into a free A1 slot would release it when A2 is cleared.
         */
        for (uint8_t i = 0; i < MD_SND_CMD_NKRO_LEN; i++) {
            wls_report_nkro[i] &= (i < NKRO_REPORT_BITS) ? temp_report_nkro.bits[i] : 0;
            if (i < NKRO_REPORT_BITS) {
                temp_report_nkro.bits[i] &= ~wls_report_nkro[i];
            }
        }

        // Only new presses remain, so filling a hole cannot duplicate a held key.
        for (uint8_t i = 0; i < NKRO_REPORT_BITS; i++) {
            while (temp_report_nkro.bits[i]) {
                uint8_t usageid = (i << 3) | biton(temp_report_nkro.bits[i]);
                uint8_t idx;

                del_key_bit(&temp_report_nkro, usageid);
                for (idx = 0; idx < KEYBOARD_REPORT_KEYS; idx++) {
                    if (temp_report_keyboard.keys[idx] == 0x00) {
                        temp_report_keyboard.keys[idx] = usageid;
                        break;
                    }
                }

                if (idx == KEYBOARD_REPORT_KEYS && (usageid < (MD_SND_CMD_NKRO_LEN * 8))) {
                    wls_report_nkro[usageid / 8] |= 0x01 << (usageid % 8);
                }
            }
        }
    } else {
        memset(&temp_report_keyboard, 0, sizeof(temp_report_keyboard));
        memset(wls_report_nkro, 0, sizeof(wls_report_nkro));
    }

    while(smsg_is_busy()) wireless_task();
    host_keyboard_send(&temp_report_keyboard);
    // wireless_driver.send_keyboard(&temp_report_keyboard);
    md_send_nkro(wls_report_nkro);
}

void wireless_send_mouse(report_mouse_t *report) {
    if (im_get_shutdown()) {
        return;
    }
    
    if(MD_STATE_PAIRING == *md_getp_state()){
        return;
    }

    typedef struct {
        uint8_t buttons;
        int8_t x;
        int8_t y;
        int8_t z;
        int8_t h;
    } __attribute__((packed)) wls_report_mouse_t;

    wls_report_mouse_t wls_report_mouse = {0};

    if (*md_getp_state() != MD_STATE_CONNECTED) {
        wireless_devs_change(wls_devs, wls_devs, false);
        return;
    }

    if (report != NULL) {
        wls_report_mouse.buttons = report->buttons;
        wls_report_mouse.x       = report->x;
        wls_report_mouse.y       = report->y;
        wls_report_mouse.z       = report->h;
        wls_report_mouse.h       = report->v;
    }

    md_send_mouse((uint8_t *)&wls_report_mouse);
}

void wireless_send_extra(report_extra_t *report) {
    if (im_get_shutdown()) {
        return;
    }

    if(MD_STATE_PAIRING == *md_getp_state()){
        return;
    }

    uint16_t usage = 0;

    if (*md_getp_state() != MD_STATE_CONNECTED) {
        wireless_devs_change(wls_devs, wls_devs, false);
        return;
    }

    if (report != NULL) {
        usage = report->usage;

        switch (usage) {
            case 0x81:
            case 0x82:
            case 0x83: { // system usage
                usage = 0x01 << (usage - 0x81);
                md_send_system((uint8_t *)&usage);
            } break;
            default: {
                md_send_consumer((uint8_t *)&usage);
            } break;
        }
    }
}

void wireless_devs_change_user(uint8_t old_devs, uint8_t new_devs, bool reset) __attribute__((weak));
void wireless_devs_change_user(uint8_t old_devs, uint8_t new_devs, bool reset) {}

void wireless_devs_change_kb(uint8_t old_devs, uint8_t new_devs, bool reset) __attribute__((weak));
void wireless_devs_change_kb(uint8_t old_devs, uint8_t new_devs, bool reset) {}

void wireless_devs_change(uint8_t old_devs, uint8_t new_devs, bool reset) {
    bool changed = (old_devs == DEVS_USB) ? (new_devs != DEVS_USB) : (new_devs == DEVS_USB);

    if (changed) {
        set_transport((new_devs != DEVS_USB) ? TRANSPORT_WLS : TRANSPORT_USB);
    }

    if ((wls_devs != new_devs) || reset) {
        *md_getp_state()     = MD_STATE_DISCONNECTED;
        *md_getp_indicator() = 0;
    }

    wls_devs = new_devs;
    last_matrix_activity_trigger();

    md_devs_change(new_devs, reset);
    wireless_devs_change_kb(old_devs, new_devs, reset);
    wireless_devs_change_user(old_devs, new_devs, reset);
}

uint8_t wireless_get_current_devs(void) {
    return wls_devs;
}

void usb_mode_test_report_task(void) {
    extern void host_mouse_send(report_mouse_t * report);

    static uint8_t flip                = 0;
    static report_mouse_t mouse_format = {0};

    switch (flip) {
        case 0: { 
            mouse_format.x = 10;
            mouse_format.y = 0;
            host_mouse_send(&mouse_format);
            flip = 1;
        } break;
        case 1: { 
            mouse_format.x = 0;
            mouse_format.y = -10;
            host_mouse_send(&mouse_format);
            flip = 2;
        } break;
        case 2: { 
            mouse_format.x = -10;
            mouse_format.y = 0;
            host_mouse_send(&mouse_format);
            flip = 3;
        } break;
        case 3: { 
            mouse_format.x = 0;
            mouse_format.y = 10;
            host_mouse_send(&mouse_format);
            flip = 0;
        } break;
        default: {
            flip = 0;
        } break;
    }
}

void wireless_pre_task(void) __attribute__((weak));
void wireless_pre_task(void) {}

void wireless_post_task(void) __attribute__((weak));
void wireless_post_task(void) {}

void wireless_task(void) {

    if (im_get_shutdown()) {
        im_shutdown_task();
        return;
    }

    wireless_pre_task();
    lpwr_task();
    md_main_task();
    wireless_post_task();

    /* usb_remote_wakeup() should be invoked last so that we have chance
     * to switch to wireless after start-up when usb is not connected
     */
    if (get_transport() == TRANSPORT_USB) {
        usb_remote_wakeup();
    } else if (lpwr_get_state() == LPWR_NORMAL) {
        static uint32_t inqtimer = 0x00;

        if (sync_timer_elapsed32(inqtimer) >= (WLS_INQUIRY_BAT_TIME)) {
            if (md_inquire_bat()) {
                inqtimer = sync_timer_read32();
            }
        }
    }
}

void housekeeping_task_kb(void) {
    extern bool im_test_rate_flag;
    if (!im_get_shutdown() && wireless_get_current_devs() == DEVS_USB && im_test_rate_flag) usb_mode_test_report_task();
    wireless_task();
}
