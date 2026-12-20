// Conway's Game of Life on the screen of the half that is not plugged into USB.
// The USB half sees every key press and forwards it; the other half turns each
// one into cells and runs the simulation.
#pragma once

#include <stdint.h>

void life_init(void);            // both halves, once at startup
void life_key(uint16_t keycode); // USB half: a key was pressed
void life_gaming(void);         // USB half: gaming mode was entered
void life_send(void);            // USB half: forward pressed keys to the other half
void life_task(void);            // other half: simulate and draw
