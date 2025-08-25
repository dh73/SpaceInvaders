#include "display.h"

Display::Display(sc_module_name name) : sc_module(name), fault_injection(false) {
    socket.register_b_transport(this, &Display::b_transport);
    SC_THREAD(render_process);
    window = nullptr;
    renderer = nullptr;
    font = nullptr;
    render_count = 0;
}

Display::~Display() {
    std::cout << "Total renders: " << render_count << std::endl;
    if (font) TTF_CloseFont(font);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
}

void Display::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    tlm::tlm_command cmd = trans.get_command();
    sc_dt::uint64 addr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    unsigned int len = trans.get_data_length();
    
    if (cmd == tlm::TLM_WRITE_COMMAND) {
        if (addr == 0) {
            draw_queue.clear();
            text_queue.clear();
        } else if (addr == 4) {
            int num_cmds = len / sizeof(DrawCommand);
            DrawCommand* dcs = reinterpret_cast<DrawCommand*>(ptr);
            draw_queue.insert(draw_queue.end(), dcs, dcs + num_cmds);
        } else if (addr == 12) {
            int num_texts = len / sizeof(TextCommand);
            TextCommand* tcs = reinterpret_cast<TextCommand*>(ptr);
            text_queue.insert(text_queue.end(), tcs, tcs + num_texts);
        } else if (addr == 8) {
            render_event.notify(SC_ZERO_TIME);
        } else if (addr == 16) {
            emulate_dma_burst();
        }
    }
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
    delay += sc_time(2, SC_NS);
}

void Display::emulate_dma_burst() {
    render_event.notify(SC_ZERO_TIME);
}

void Display::render_process() {
    window = SDL_CreateWindow("Space Invaders", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    font = TTF_OpenFont("/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf", 24);
    sc_assert(font != nullptr && "Font loading failed");
    
    std::default_random_engine gen(std::time(nullptr));
    std::uniform_int_distribution<int> dist(0, 255);
    
    while (true) {
        wait(render_event);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        
        for (const auto& dc : draw_queue) {
            Uint8 r = (dc.color >> 16) & 0xFF;
            Uint8 g = (dc.color >> 8) & 0xFF;
            Uint8 b = dc.color & 0xFF;
            if (fault_injection && (rand() % 100 < 5)) r = dist(gen);
            SDL_SetRenderDrawColor(renderer, r, g, b, 255);
            SDL_Rect rect = {dc.x, dc.y, dc.w, dc.h};
            SDL_RenderFillRect(renderer, &rect);
        }
        
        if (font) {
            for (const auto& tc : text_queue) {
                std::string txt(tc.text);
                Uint8 rr = (tc.color >> 16) & 0xFF;
                Uint8 gg = (tc.color >> 8) & 0xFF;
                Uint8 bb = tc.color & 0xFF;
                SDL_Color col = {rr, gg, bb};
                SDL_Surface* surf = TTF_RenderText_Solid(font, txt.c_str(), col);
                if (surf) {
                    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
                    if (tex) {
                        int tw, th;
                        SDL_QueryTexture(tex, NULL, NULL, &tw, &th);
                        SDL_Rect dst = {tc.x, tc.y, tw, th};
                        SDL_RenderCopy(renderer, tex, NULL, &dst);
                        SDL_DestroyTexture(tex);
                    }
                    SDL_FreeSurface(surf);
                }
            }
        }
        
        SDL_RenderPresent(renderer);
        render_count++;
        draw_queue.clear();
        text_queue.clear();
    }
}