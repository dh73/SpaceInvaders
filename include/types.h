#ifndef TYPES_H
#define TYPES_H

#include <SDL2/SDL.h>
#include <utility>
#include <cstring>

struct Invader {
    int x, y;
    bool alive;
    int row;
};

struct Bunker {
    int x, y, health;
    int damage_count;
    std::pair<int, int> damage_pixels[50];
};

struct DrawCommand {
    int x, y, w, h;
    Uint32 color;
};

struct TextCommand {
    int x, y;
    Uint32 color;
    char text[50];
};

enum GameState {
    RUNNING,
    GAME_OVER,
    WIN
};

struct InputState {
    bool left;
    bool right;
    bool space;
    bool quit;
};

struct RowMinMax {
    int min_x;
    int max_x;
};

struct AccelTask {
    sc_dt::uint64 invaders_addr;
    sc_dt::uint64 player_bullets_addr;
    sc_dt::uint64 invader_bullets_addr;
    sc_dt::uint64 bunkers_addr;
    sc_dt::uint64 score_addr;
    sc_dt::uint64 minmax_addr;
    sc_dt::uint64 player_bullets_size_addr;
    sc_dt::uint64 invader_bullets_size_addr;
    sc_dt::uint64 bunkers_size_addr;
    size_t invaders_size;
    size_t player_bullets_size;
    size_t invader_bullets_size;
    size_t bunkers_size;
};

#endif