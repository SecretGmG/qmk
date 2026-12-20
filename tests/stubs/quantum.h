// Just enough of QMK for life.c to compile and run on a PC.
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define PROGMEM
#define pgm_read_byte(pointer) (*(pointer))
#define ARRAY_SIZE(array) (sizeof(array) / sizeof(*(array)))

// Screen: 32 x 128 pixels once rotated upright.
#define OLED_FONT_H "glcdfont.c" // the real font, from the QMK checkout
#define OLED_FONT_START 0
#define OLED_FONT_WIDTH 6
#define OLED_FONT_HEIGHT 8
#define OLED_ROTATION_270 3
#define SCREEN_WIDTH 32
#define SCREEN_HEIGHT 128

extern bool screen[SCREEN_HEIGHT][SCREEN_WIDTH];
extern int  pixels_off_screen;

static inline void oled_write_pixel(uint8_t x, uint8_t y, bool on) {
    if (x >= SCREEN_WIDTH || y >= SCREEN_HEIGHT) {
        pixels_off_screen++;
    } else {
        screen[y][x] = on;
    }
}
static inline void oled_init(int rotation) {}
static inline void oled_clear(void) {}
static inline bool is_oled_on(void) { return true; }

// Keycodes and modifiers, with QMK's values.
enum { KC_A = 0x04, KC_R = 0x15, KC_Z = 0x1D, KC_1 = 0x1E, KC_ENT = 0x28, KC_ESC, KC_BSPC, KC_TAB, KC_SPC, KC_MINS, KC_LBRC = 0x2F, KC_BSLS = 0x31, KC_SCLN = 0x33, KC_QUOT, KC_GRV, KC_SLSH = 0x38, KC_F1 = 0x3A, KC_F12 = 0x45, KC_PSCR, KC_DEL = 0x4C, KC_RIGHT = 0x4F, KC_LEFT, KC_DOWN, KC_UP };
#define LSFT(keycode) (0x0200 | (keycode))
#define MO(layer) (0x5220 | (layer))
#define MOD_LSFT 0x02
#define MOD_MASK_SHIFT 0x22
#define IS_QK_MODS(keycode) ((keycode) >= 0x0100 && (keycode) <= 0x1FFF)
#define QK_MODS_GET_MODS(keycode) (((keycode) >> 8) & 0x1F)
#define QK_MODS_GET_BASIC_KEYCODE(keycode) ((keycode) & 0xFF)

typedef struct {
    bool caps_lock;
} led_t;

extern uint8_t  held_mods;
extern bool     caps_lock;
extern uint16_t clock_ms;

static inline uint8_t  get_mods(void) { return held_mods; }
static inline led_t    host_keyboard_led_state(void) { return (led_t){caps_lock}; }
static inline uint16_t timer_read(void) { return clock_ms; }
static inline uint16_t timer_elapsed(uint16_t since) { return clock_ms - since; }

// The link between the halves: a sent message is delivered at once.
enum { USER_SYNC_LIFE };
typedef void (*slave_callback_t)(uint8_t, const void *, uint8_t, void *);
extern slave_callback_t receiver;

static inline bool is_keyboard_master(void) { return true; }
static inline bool is_transport_connected(void) { return true; }
static inline void transaction_register_rpc(int id, slave_callback_t callback) { receiver = callback; }
static inline bool transaction_rpc_send(int id, uint8_t length, const void *data) {
    receiver(length, data, 0, NULL);
    return true;
}
