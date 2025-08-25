#include <systemc.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include "../modules/game_top.h"

int sc_main(int argc, char* argv[]) {
    bool debug = (argc > 1 && std::string(argv[1]) == "-debug");
    
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    
    GameTop top("top");
    top.debug = debug;
    top.cpu.debug = debug;
    
    sc_start();
    return 0;
}