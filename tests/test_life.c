// Checks for firmware/life.c that run on a PC. Run with tests/run.sh.
#include <stdio.h>

#include "../firmware/life.c"

bool             screen[SCREEN_HEIGHT][SCREEN_WIDTH];
int              pixels_off_screen;
uint8_t          held_mods;
bool             caps_lock;
uint16_t         clock_ms;
slave_callback_t receiver;

static int failures;

#define CHECK(condition, ...)     \
    do {                          \
        if (!(condition)) {       \
            failures++;           \
            printf("FAIL: ");     \
            printf(__VA_ARGS__);  \
            printf("\n");         \
        }                         \
    } while (0)

static void clear_world(void) {
    memset(world, 0, sizeof(world));
}

static int population(void) {
    int cells = 0;
    for (int y = 0; y < ROWS; y++) {
        cells += __builtin_popcount(world[y]);
    }
    return cells;
}

static int lit_pixels(void) {
    int lit = 0;
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            lit += screen[y][x];
        }
    }
    return lit;
}

// Let time pass on the half that runs the simulation.
static void wait(uint16_t ms) {
    clock_ms += ms;
    life_task();
}

// Press keys on the USB half and deliver them.
static void press(uint16_t keycode) {
    life_key(keycode);
    life_send();
    wait(1);
}

// Runs the world until it looks like its starting state moved by some offset.
// Returns the number of generations that took, or 0 if it never happened.
static int period(int limit, int *dx, int *dy) {
    uint16_t start[ROWS];
    memcpy(start, world, sizeof(start));
    for (int generation = 1; generation <= limit; generation++) {
        step();
        for (*dy = -8; *dy <= 8; ++*dy) {
            for (*dx = -8; *dx <= 8; ++*dx) {
                bool same  = true;
                int  shift = (*dx + COLS) % COLS;
                for (int y = 0; y < ROWS && same; y++) {
                    uint16_t row = shift ? (uint16_t)(start[y] << shift | start[y] >> (COLS - shift)) : start[y];
                    same         = world[(y + *dy + ROWS) % ROWS] == row;
                }
                if (same) {
                    return generation;
                }
            }
        }
    }
    return 0;
}

static void test_key_mapping(void) {
    static const struct {
        uint16_t keycode;
        uint8_t  mods;
        uint8_t  event;
    } cases[] = {
        {KC_A, 0, 'a'},          {KC_A, MOD_LSFT, 'A'},    {KC_Z, 0, 'z'},          {KC_1, 0, '1'},           {KC_1, 0x20, '!'},     {KC_MINS, 0, '-'},
        {LSFT(KC_MINS), 0, '_'}, {KC_GRV, 0, '`'},         {LSFT(KC_GRV), 0, '~'},  {LSFT(KC_LBRC), 0, '{'},  {LSFT(KC_BSLS), 0, '|'}, {KC_SCLN, MOD_LSFT, ':'},
        {KC_QUOT, 0, '\''},      {KC_SLSH, MOD_LSFT, '?'}, {KC_SPC, 0, ' '},        {KC_BSPC, 0, '\b'},       {KC_ESC, 0, KEY_ESC},  {KC_DEL, 0, KEY_DEL},
        {KC_RIGHT, 0, KEY_RIGHT}, {KC_LEFT, 0, KEY_LEFT},  {KC_DOWN, 0, KEY_DOWN},  {KC_UP, 0, KEY_UP},       {KC_F1, 0, KEY_F1},    {KC_F12, 0, KEY_F1 + 11},
        {KC_PSCR, 0, 0},         {MO(1), 0, 0},
    };
    for (unsigned i = 0; i < ARRAY_SIZE(cases); i++) {
        held_mods     = cases[i].mods;
        uint8_t event = to_event(cases[i].keycode);
        CHECK(event == cases[i].event, "keycode 0x%04x with mods 0x%02x gave event 0x%02x, expected 0x%02x", cases[i].keycode, cases[i].mods, event, cases[i].event);
    }
    held_mods = 0;

    caps_lock = true;
    CHECK(to_event(KC_A) == 'A', "Caps Lock should capitalise letters");
    CHECK(to_event(KC_1) == '1', "Caps Lock should leave digits alone");
    caps_lock = false;
}

static void test_rules(void) {
    clear_world();
    world[5] = 0b1110;
    step();
    CHECK(world[4] == 0b0100 && world[5] == 0b0100 && world[6] == 0b0100, "a blinker should turn upright");
    step();
    CHECK(world[4] == 0 && world[5] == 0b1110 && world[6] == 0, "a blinker should turn back");

    clear_world();
    world[0] = world[ROWS - 1] = 0x8001; // a 2x2 block across all four edges
    step();
    CHECK(world[0] == 0x8001 && world[ROWS - 1] == 0x8001 && population() == 4, "a block across the edges should survive");
}

static void test_letters(void) {
    clear_world();
    stamp_letter('R');
    static const char *const expected[] = {"####..", "#...#.", "#...#.", "####..", "#.#...", "#..#..", "#...#.", "......"};
    for (int row = 0; row < 8; row++) {
        for (int column = 0; column < 6; column++) {
            bool alive = world[(letter_y + row) % ROWS] >> ((letter_x + column) % COLS) & 1;
            CHECK(alive == (expected[row][column] == '#'), "letter R is wrong at row %d, column %d", row, column);
        }
    }
    erase_letter();
    CHECK(population() == 0, "Backspace should wipe the last letter");
}

static void test_glider(void) {
    for (int launch = 0; launch < 16; launch++) {
        clear_world();
        launch_glider();
        bool intact = true;
        for (int generation = 0; generation < 400; generation++) {
            step();
            intact = intact && population() == 5;
        }
        int dx, dy;
        CHECK(intact && period(4, &dx, &dy) == 4 && dx && dy, "glider %d should fly diagonally forever", launch);
    }
}

static void test_patterns(void) {
    static const struct {
        const char *name;
        int         cells, period, dx, dy;
    } expected[12] = {
        {"R-pentomino", 5},       {"acorn", 7},          {"diehard", 7},          {"pi-heptomino", 7},      {"lightweight spaceship", 9, 4, 0, -2}, {"middleweight spaceship", 11, 4, 0, -2},
        {"heavyweight spaceship", 13, 4, 0, -2}, {"copperhead", 28, 10, 0, -1}, {"pulsar", 48, 3}, {"pentadecathlon", 12, 15}, {"Kok's galaxy", 48, 8}, {"figure eight", 18, 8},
    };
    for (int i = 0; i < 12; i++) {
        clear_world();
        stamp_pattern(patterns[i]);
        CHECK(population() == expected[i].cells, "%s has %d cells, expected %d", expected[i].name, population(), expected[i].cells);
        if (expected[i].period) {
            int dx, dy, found = period(40, &dx, &dy);
            CHECK(found == expected[i].period && dx == expected[i].dx && dy == expected[i].dy, "%s: period %d moving (%d, %d), expected period %d moving (%d, %d)", expected[i].name, found, dx, dy, expected[i].period, expected[i].dx, expected[i].dy);
        }
    }
}

static void test_slide(void) {
    clear_world();
    world[0]      = 0x8001;
    world[ROWS - 1] = 0x0100;
    uint16_t start[ROWS];
    memcpy(start, world, sizeof(start));

    slide(1, 0);
    CHECK(world[0] == 0x0003, "sliding right should wrap the last column to the first");
    slide(0, 1);
    CHECK(world[1] == 0x0003 && world[0] == 0x0200, "sliding down should wrap the last row to the first");
    slide(-1, 0);
    slide(0, -1);
    CHECK(!memcmp(start, world, sizeof(start)), "sliding there and back should change nothing");
}

static void test_events(void) {
    life_init();

    clear_world();
    press(KC_A);
    held_mods = MOD_LSFT;
    press(KC_R);
    held_mods = 0;
    CHECK(population() > 20, "typed letters should land in the world");

    clear_world();
    world[10] = 1;
    press(KC_RIGHT);
    press(KC_UP);
    CHECK(world[9] == 2, "arrows should slide the world");

    clear_world();
    press(KC_F1 + 8);
    CHECK(population() == 48, "F9 should drop a pulsar");

    press(KC_ESC);
    CHECK(population() > 300, "Esc should fill the world");
    for (int generation = 0; generation < 50; generation++) {
        wait(STEP_MS);
    }
    CHECK(lit_pixels() == CELL * CELL * population(), "the screen should show exactly the living cells");
    CHECK(pixels_off_screen == 0, "nothing should be drawn off the screen");

    press(KC_DEL);
    CHECK(population() == 0 && lit_pixels() == 0, "Del should empty the world and the screen");

    for (int i = 0; i < 100; i++) {
        life_key(KC_A); // far more than fits in one message
    }
    life_send();
    wait(1);
    CHECK(population() > 0, "a burst of keys should still deliver some");
}

static void test_timing(void) {
    clear_world();
    wait(STEP_MS); // start from a fresh generation
    clear_world();
    world[5] = 0b1110;
    wait(STEP_MS / 2);
    CHECK(world[5] == 0b1110, "no generation should pass before its time");
    wait(STEP_MS / 2);
    CHECK(world[5] == 0b0100, "a generation should pass after STEP_MS");
}

static void test_gaming(void) {
    life_gaming();
    life_send();
    wait(1);
    uint16_t word[ROWS];
    memcpy(word, world, sizeof(word));
    CHECK(population() > 40, "entering gaming mode should write GAME");

    wait(HOLD_MS - 100);
    CHECK(!memcmp(word, world, sizeof(word)), "GAME should hold still while it is readable");
    wait(200);
    CHECK(memcmp(word, world, sizeof(word)), "GAME should start to fall apart after the hold");
    memcpy(word, world, sizeof(word));
    wait(STEP_MS);
    CHECK(memcmp(word, world, sizeof(word)), "the world should run at normal speed again");
}

int main(void) {
    test_key_mapping();
    test_rules();
    test_letters();
    test_glider();
    test_patterns();
    test_slide();
    test_events();
    test_timing();
    test_gaming();

    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("All Game of Life checks passed.\n");
    return 0;
}
