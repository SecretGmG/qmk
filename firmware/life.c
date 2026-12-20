#include "life.h"

#include "quantum.h"
#include "split_util.h"
#include "transactions.h"
#include OLED_FONT_H // the screen driver's 6x8 font, as `font`

#define COLS 16     // cells across; one bit each in a uint16_t
#define ROWS 64     // cells down
#define CELL 2      // pixels per cell
#define STEP_MS 100 // time per generation

#define HOLD_MS 1000 // how long the word "GAME" stays readable

// An event travels between the halves as one byte: the ASCII character for
// keys that have one, and these codes for the rest.
enum {
    KEY_GAME  = 0x01, // gaming mode was entered
    KEY_RIGHT = 0x11,
    KEY_LEFT,
    KEY_DOWN,
    KEY_UP,
    KEY_ESC = 0x1B,
    KEY_DEL = 0x7F,
    KEY_F1  = 0x80, // F1 to F12
};

// ---- USB half: turn key presses into events and send them over -------------

static uint8_t outbox[16];
static uint8_t outbox_count;

static uint8_t to_event(uint16_t keycode) {
    // Indexed by keycode, KC_A to KC_SLSH.
    static const char plain[]   = "abcdefghijklmnopqrstuvwxyz1234567890\n\033\b\t -=[]\\#;'`,./";
    static const char shifted[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()\n\033\b\t _+{}|~:\"~<>?";

    bool shift = get_mods() & MOD_MASK_SHIFT;
    if (IS_QK_MODS(keycode)) { // keys like KC_TILD carry their own Shift
        shift |= QK_MODS_GET_MODS(keycode) & MOD_LSFT;
        keycode = QK_MODS_GET_BASIC_KEYCODE(keycode);
    }
    if (keycode == KC_DEL) {
        return KEY_DEL;
    }
    if (keycode >= KC_RIGHT && keycode <= KC_UP) {
        return KEY_RIGHT + (keycode - KC_RIGHT);
    }
    if (keycode >= KC_F1 && keycode <= KC_F12) {
        return KEY_F1 + (keycode - KC_F1);
    }
    if (keycode < KC_A || keycode > KC_SLSH) {
        return 0;
    }
    if (keycode <= KC_Z && host_keyboard_led_state().caps_lock) {
        shift = !shift;
    }
    return (shift ? shifted : plain)[keycode - KC_A];
}

static void queue(uint8_t event) {
    if (event && outbox_count < sizeof(outbox)) {
        outbox[outbox_count++] = event;
    }
}

void life_key(uint16_t keycode) {
    queue(to_event(keycode));
}

void life_gaming(void) {
    queue(KEY_GAME);
}

void life_send(void) {
    if (!outbox_count) {
        return;
    }
    // A lost message only costs a few cells, so never retry.
    if (is_keyboard_master() && is_transport_connected()) {
        transaction_rpc_send(USER_SYNC_LIFE, outbox_count, outbox);
    }
    outbox_count = 0;
}

// ---- Other half: receive the events ----------------------------------------

static uint8_t          inbox[32];
static volatile uint8_t inbox_in;
static uint8_t          inbox_out;

static void receive(uint8_t length, const void *data, uint8_t reply_length, void *reply) {
    for (uint8_t i = 0; i < length; i++) {
        inbox[inbox_in++ % sizeof(inbox)] = ((const uint8_t *)data)[i];
    }
}

void life_init(void) {
    transaction_register_rpc(USER_SYNC_LIFE, receive);
}

// ---- The world --------------------------------------------------------------

static uint16_t world[ROWS]; // the cells; edges wrap around
static uint16_t shown[ROWS]; // what the screen shows
static uint8_t  letter_x, letter_y;
static uint16_t last_step, step_delay = STEP_MS;

// Classic patterns for F1 to F12; '/' starts a new row.
static const char *const patterns[12] = {
    // F1 to F4, small seeds that churn for ten seconds or so:
    ".##/##./.#.", // R-pentomino
    ".#...../...#.../##..###", // acorn
    "......#./##....../.#...###", // diehard
    "###/#.#/#.#", // pi-heptomino
    // F5 to F8, spaceships, flying along the length of the screen:
    ".###/#..#/...#/...#/#.#.", // lightweight
    "..###/.#..#/....#/#...#/....#/.#.#.", // middleweight
    "..###/.#..#/....#/#...#/#...#/....#/.#.#.", // heavyweight
    ".##..##./...##.../...##.../#.#..#.#/#......#//#......#/.##..##./..####..//...##.../...##...", // copperhead
    // F9 to F12, oscillators:
    "..###...###..//#....#.#....#/#....#.#....#/#....#.#....#/..###...###..//..###...###../#....#.#....#/#....#.#....#/#....#.#....#//..###...###..", // pulsar
    ".#./.#./#.#/.#./.#./.#./.#./#.#/.#./.#.", // pentadecathlon
    "######.##/######.##/.......##/##.....##/##.....##/##.....##/##......./##.######/##.######", // Kok's galaxy
    "###.../###.../###.../...###/...###/...###", // figure eight
};

static uint16_t rng = 1;

static uint16_t random16(void) {
    rng ^= rng << 7;
    rng ^= rng >> 9;
    rng ^= rng << 8;
    return rng;
}

static void set_cell(uint8_t x, uint8_t y, bool alive) {
    uint16_t bit = 1 << (x % COLS);
    if (alive) {
        world[y % ROWS] |= bit;
    } else {
        world[y % ROWS] &= ~bit;
    }
}

// A letter, drawn in the screen font.
static void place_letter(char letter, uint8_t x, uint8_t y) {
    const unsigned char *glyph = &font[(letter - OLED_FONT_START) * OLED_FONT_WIDTH];
    for (uint8_t column = 0; column < OLED_FONT_WIDTH; column++) {
        for (uint8_t row = 0; row < OLED_FONT_HEIGHT; row++) {
            if (pgm_read_byte(&glyph[column]) >> row & 1) {
                set_cell(x + column, y + row, true);
            }
        }
    }
}

// A typed letter lands at a random place.
static void stamp_letter(char letter) {
    letter_x = random16() % COLS;
    letter_y = random16() % ROWS;
    place_letter(letter, letter_x, letter_y);
}

// F-keys drop a classic pattern at a random place.
static void stamp_pattern(const char *pattern) {
    uint8_t left = random16(), x = left, y = random16();
    for (; *pattern; pattern++) {
        if (*pattern == '/') {
            x = left;
            y++;
        } else {
            set_cell(x++, y, *pattern == '#');
        }
    }
}

// Arrows slide the whole world one cell; the edges wrap, so nothing is lost.
static void slide(int8_t dx, int8_t dy) {
    uint16_t moved[ROWS];
    for (uint8_t y = 0; y < ROWS; y++) {
        uint16_t row = world[y];
        if (dx > 0) {
            row = row << 1 | row >> (COLS - 1);
        } else if (dx < 0) {
            row = row >> 1 | row << (COLS - 1);
        }
        moved[(y + ROWS + dy) % ROWS] = row;
    }
    memcpy(world, moved, sizeof(world));
    letter_x = (letter_x + COLS + dx) % COLS;
    letter_y = (letter_y + ROWS + dy) % ROWS;
}

// Entering gaming mode clears the world and writes GAME, which stays readable
// for a moment before the rules tear it apart.
static void announce_game(void) {
    memset(world, 0, sizeof(world));
    place_letter('G', 2, ROWS / 2 - 9);
    place_letter('A', 8, ROWS / 2 - 9);
    place_letter('M', 2, ROWS / 2 + 1);
    place_letter('E', 8, ROWS / 2 + 1);
    last_step  = timer_read();
    step_delay = HOLD_MS;
}

// Backspace wipes the spot where the last letter landed.
static void erase_letter(void) {
    for (uint8_t column = 0; column < OLED_FONT_WIDTH; column++) {
        for (uint8_t row = 0; row < OLED_FONT_HEIGHT; row++) {
            set_cell(letter_x + column, letter_y + row, false);
        }
    }
}

// Space launches a spaceship: a glider, flying in one of four directions.
static void launch_glider(void) {
    static const uint8_t glider[3] = {0b010, 0b001, 0b111};
    uint8_t              x = random16(), y = random16(), flip = random16();
    for (uint8_t row = 0; row < 3; row++) {
        for (uint8_t column = 0; column < 3; column++) {
            if (glider[row] >> column & 1) {
                set_cell(x + (flip & 1 ? 2 - column : column), y + (flip & 2 ? 2 - row : row), true);
            }
        }
    }
}

// Esc escapes to a new universe: random soup everywhere.
static void big_bang(void) {
    for (uint8_t y = 0; y < ROWS; y++) {
        world[y] = random16();
    }
}

static void apply(uint8_t key) {
    rng ^= timer_read(); // typing rhythm is the source of randomness
    if (!rng) {
        rng = 1;
    }
    switch (key) {
        case ' ':
            launch_glider();
            break;
        case '\b':
            erase_letter();
            break;
        case KEY_ESC:
            big_bang();
            break;
        case KEY_DEL: // Del deletes everything
            memset(world, 0, sizeof(world));
            break;
        case KEY_RIGHT:
            slide(1, 0);
            break;
        case KEY_LEFT:
            slide(-1, 0);
            break;
        case KEY_DOWN:
            slide(0, 1);
            break;
        case KEY_UP:
            slide(0, -1);
            break;
        case KEY_GAME:
            announce_game();
            break;
        default:
            if (key > ' ' && key < KEY_DEL) {
                stamp_letter(key);
            } else if (key >= KEY_F1 && key < KEY_F1 + ARRAY_SIZE(patterns)) {
                stamp_pattern(patterns[key - KEY_F1]);
            }
    }
}

static void step(void) {
    uint16_t next[ROWS];
    for (uint8_t y = 0; y < ROWS; y++) {
        uint16_t above = world[(y + ROWS - 1) % ROWS], here = world[y], below = world[(y + 1) % ROWS];
        next[y] = 0;
        for (uint8_t x = 0; x < COLS; x++) {
            uint8_t left = (x + COLS - 1) % COLS, right = (x + 1) % COLS;
            uint8_t neighbours = (above >> left & 1) + (above >> x & 1) + (above >> right & 1) + (here >> left & 1) + (here >> right & 1) + (below >> left & 1) + (below >> x & 1) + (below >> right & 1);
            if (neighbours == 3 || (neighbours == 2 && (here >> x & 1))) {
                next[y] |= 1 << x;
            }
        }
    }
    memcpy(world, next, sizeof(world));
}

// Only cells that changed are redrawn.
static void draw(void) {
    for (uint8_t y = 0; y < ROWS; y++) {
        uint16_t changed = world[y] ^ shown[y];
        for (uint8_t x = 0; changed; x++, changed >>= 1) {
            if (changed & 1) {
                for (uint8_t pixel = 0; pixel < CELL * CELL; pixel++) {
                    oled_write_pixel(x * CELL + pixel % CELL, y * CELL + pixel / CELL, world[y] >> x & 1);
                }
            }
        }
        shown[y] = world[y];
    }
}

void life_task(void) {
    static bool started;

    if (!started) {
        oled_init(OLED_ROTATION_270); // upright, as on the other half
        oled_clear();
        started = true;
    }
    while (inbox_out != inbox_in) {
        apply(inbox[inbox_out++ % sizeof(inbox)]);
    }
    if (!is_oled_on()) { // the screen sleeps with the keyboard; so does the world
        return;
    }
    if (timer_elapsed(last_step) >= step_delay) {
        last_step  = timer_read();
        step_delay = STEP_MS;
        step();
    }
    draw();
}
