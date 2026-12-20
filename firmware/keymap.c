// Copyright 2025 Dasky (@daskygit)
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "life.h"

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(KC_ESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_RALT, KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_QUOT, KC_LSFT, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_RSFT, KC_LCTL, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_F13, KC_F14, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RCTL, KC_LGUI, KC_LALT, MO(1), KC_SPC, KC_ENT, MO(2), KC_BSPC, KC_DEL),
    [1] = LAYOUT(KC_F12, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_TRNS, KC_NO, KC_TILD, KC_EQL, KC_NO, KC_GRV, KC_NO, KC_UNDS, KC_PIPE, KC_NO, KC_CIRC, KC_TRNS, KC_TRNS, KC_AT, KC_DLR, KC_NO, KC_QUES, TG(4), KC_HASH, KC_ESC, KC_INS, KC_CAPS, KC_PSCR, KC_TRNS, KC_TRNS, KC_NO, KC_ASTR, KC_PERC, KC_NO, KC_EXLM, KC_TRNS, KC_TRNS, KC_AMPR, KC_MINS, KC_PLUS, KC_LALT, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, MO(3), KC_TRNS, KC_TRNS),
    [2] = LAYOUT(KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_MPRV, KC_MNXT, KC_TRNS, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_HOME, KC_PGDN, KC_PGUP, KC_END, KC_BRIU, KC_VOLU, KC_TRNS, KC_SLSH, KC_LT, KC_LBRC, KC_LPRN, KC_LCBR, KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, KC_BRID, KC_VOLD, KC_TRNS, KC_BSLS, KC_GT, KC_RBRC, KC_RPRN, KC_RCBR, KC_TRNS, KC_TRNS, MS_WHLL, MS_WHLD, MS_WHLU, MS_WHLR, KC_MPLY, KC_MUTE, KC_TRNS, KC_TRNS, MO(3), KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS),
    [3] = LAYOUT(KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, QK_BOOT, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, MS_BTN4, MS_BTN2, MS_BTN3, MS_BTN1, MS_BTN5, MS_LEFT, MS_DOWN, MS_UP, MS_RGHT, KC_NO, KC_TRNS, KC_TRNS, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, MS_WHLL, MS_WHLD, MS_WHLU, MS_WHLR, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS),
    [4] = LAYOUT(KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_DEL, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_I, KC_TRNS, KC_M, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS)
};
// clang-format on

// ---- Everything below is hand-written; the block above is generated. --------

enum layers { BASE, SYM, NAV, MOUSE, GAMING };

// Gaming mode (entered with L1 + G) remaps only left-hand keys. Any key press
// on the right half leaves the mode; the key still does its normal job,
// because the right half of that layer is transparent.
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (!IS_KEYEVENT(record->event) || !record->event.pressed) {
        return true;
    }
    bool right_half = record->event.key.row >= MATRIX_ROWS / 2;
    if (right_half && layer_state_is(GAMING)) {
        layer_off(GAMING);
    }
    life_key(keycode);
    return true;
}

layer_state_t layer_state_set_user(layer_state_t state) {
    static bool was_gaming;
    bool        gaming = layer_state_cmp(state, GAMING);
    if (gaming && !was_gaming) {
        life_gaming();
    }
    was_gaming = gaming;
    return state;
}

// ---- Screens ----------------------------------------------------------------
// The board's own code draws the status screen on the USB half: layer, last
// key, operating system, scan rate. We rename the layers, show typing speed in
// place of the operating system and Caps Lock in place of the scan rate. The
// other half runs Game of Life (life.c).

#define LAYER_LINE 2
#define WPM_LINE 10
#define CAPS_LINE 14

void keyboard_post_init_user(void) {
    life_init();
    if (is_keyboard_master()) {
        // Relabel the "OS" heading and extend its two-letter underline.
        oled_set_cursor(0, WPM_LINE - 2);
        oled_write("WPM", false);
        for (uint8_t x = 0; x < 3 * OLED_FONT_WIDTH + 1; x++) {
            oled_write_pixel(x, (WPM_LINE - 1) * OLED_FONT_HEIGHT + 3, true);
        }
        // Relabel the "Rate" heading; its underline already fits.
        oled_set_cursor(0, CAPS_LINE - 2);
        oled_write("Caps", false);
    }
}

// Returning false stops the board from printing the operating system.
bool process_detected_host_os_user(os_variant_t os) {
    return false;
}

bool oled_task_user(void) {
    static const char *const layer_names[] = {[BASE] = "Base", [SYM] = "Sym", [NAV] = "Nav", [MOUSE] = "Mouse", [GAMING] = "Game"};

    if (!is_keyboard_master()) {
        life_task();
        return false; // the board draws nothing on this half
    }

    oled_set_cursor(0, LAYER_LINE);
    oled_write_ln(layer_names[get_highest_layer(layer_state)], false);

    const char *wpm = get_u8_str(get_current_wpm(), ' ');
    while (*wpm == ' ') {
        wpm++;
    }
    oled_set_cursor(0, WPM_LINE);
    oled_write_ln(wpm, false);

    // The board rewrites its scan rate here once a second; this lands on top
    // of it before the screen is redrawn.
    bool caps = host_keyboard_led_state().caps_lock;
    oled_set_cursor(0, CAPS_LINE);
    oled_write_ln(caps ? "On" : "Off", caps); // highlighted while on
    return true; // the board draws the rest
}

void housekeeping_task_user(void) {
    life_send();
}
