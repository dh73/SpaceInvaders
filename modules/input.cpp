#include "input.h"

Input::Input(sc_module_name name) : sc_module(name) {
    socket.register_b_transport(this, &Input::b_transport);
    SC_THREAD(poll_process);
    SC_METHOD(drive_interrupt);
    sensitive << flag_changed;
    dont_initialize();
    left = right = space = quit = false;
    interrupt_flag = false;
    flag_changed.notify(SC_ZERO_TIME);
}

void Input::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    tlm::tlm_command cmd = trans.get_command();
    sc_dt::uint64 addr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    unsigned int len = trans.get_data_length();
    
    if (cmd == tlm::TLM_READ_COMMAND) {
        if (addr == 0 && len == sizeof(InputState)) {
            unsigned char* p = ptr;
            memcpy(p, &left, sizeof(bool)); p += sizeof(bool);
            memcpy(p, &right, sizeof(bool)); p += sizeof(bool);
            memcpy(p, &space, sizeof(bool)); p += sizeof(bool);
            memcpy(p, &quit, sizeof(bool)); p += sizeof(bool);
            trans.set_response_status(tlm::TLM_OK_RESPONSE);
        } else {
            trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
        }
    } else if (cmd == tlm::TLM_WRITE_COMMAND && addr == 8) {
        interrupt_flag = false;
        flag_changed.notify(SC_ZERO_TIME);
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else {
        trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
    }
    delay += sc_time(5, SC_NS);
}

void Input::poll_process() {
    while (true) {
        SDL_Event e;
        bool changed = false;
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
                changed = true;
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_LEFT: left = true; changed = true; break;
                    case SDLK_RIGHT: right = true; changed = true; break;
                    case SDLK_SPACE: space = true; changed = true; break;
                }
            } else if (e.type == SDL_KEYUP) {
                switch (e.key.keysym.sym) {
                    case SDLK_LEFT: left = false; changed = true; break;
                    case SDLK_RIGHT: right = false; changed = true; break;
                    case SDLK_SPACE: space = false; changed = true; break;
                }
            }
        }
        if (changed) {
            interrupt_flag = true;
            flag_changed.notify(SC_ZERO_TIME);
        }
        wait(1, SC_MS);
    }
}

void Input::drive_interrupt() {
    interrupt_out.write(interrupt_flag);
}