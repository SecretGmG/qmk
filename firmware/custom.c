// Hand-written behaviour on top of the generated keymap.c: gaming mode and the
// screens.
#include QMK_KEYBOARD_H
#include "life.h"

// The layers, in the order they appear in keymap.json.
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

    uint8_t layer = get_highest_layer(layer_state);
    oled_set_cursor(0, LAYER_LINE);
    oled_write_ln(layer < ARRAY_SIZE(layer_names) ? layer_names[layer] : "?", false);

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
