#pragma once

// RGB is switched off in rules.mk, but the board's screen code still asks for
// the RGB settings. Answer with zeros so it builds.
#define rgb_matrix_get_hue() 0
#define rgb_matrix_get_sat() 0
#define rgb_matrix_get_val() 0
#define rgb_matrix_get_mode() 0

// The message that carries key presses to the other half for Game of Life.
#define SPLIT_TRANSACTION_IDS_USER USER_SYNC_LIFE

// Run the screen hooks on every pass of the main loop, so our text always
// lands before the board's is drawn.
#define OLED_UPDATE_INTERVAL 0
