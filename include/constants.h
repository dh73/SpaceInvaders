#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <systemc.h>

const int SCREEN_WIDTH = 640;
const int SCREEN_HEIGHT = 480;
const int INVADER_ROWS = 5;
const int INVADER_COLS = 11;
const int INVADER_SPACING = 40;
const int INVADER_START_X = 50;
const int INVADER_START_Y = 50;

const sc_dt::uint64 INPUT_BASE_ADDR = 0x1000;
const sc_dt::uint64 DISPLAY_BASE_ADDR = 0x2000;
const sc_dt::uint64 POWER_BASE_ADDR = 0x3000;
const sc_dt::uint64 ACCEL_BASE_ADDR = 0x4000;
const sc_dt::uint64 MEMORY_BASE_ADDR = 0x5000;
const sc_dt::uint64 NN_ACCEL_BASE_ADDR = 0x6000;
const sc_dt::uint64 MEM_SIZE = 0x2000;

const int MAX_DAMAGE_PIXELS = 50;
const int MAX_PLAYER_BULLETS = 100;
const int MAX_INVADER_BULLETS = 200;

#endif