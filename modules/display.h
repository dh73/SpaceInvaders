#ifndef DISPLAY_H
#define DISPLAY_H

#include <systemc.h>
#include <tlm_utils/simple_target_socket.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <random>
#include <iostream>
#include "../include/constants.h"
#include "../include/types.h"

SC_MODULE(Display) {
    tlm_utils::simple_target_socket<Display> socket;
    
    SDL_Window* window;
    SDL_Renderer* renderer;
    TTF_Font* font;
    std::vector<DrawCommand> draw_queue;
    std::vector<TextCommand> text_queue;
    sc_event render_event;
    unsigned long render_count;
    bool fault_injection;
    
    Display(sc_module_name name);
    ~Display();
    
    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
    void emulate_dma_burst();
    void render_process();
};

#endif