#ifndef INPUT_H
#define INPUT_H

#include <systemc.h>
#include <tlm_utils/simple_target_socket.h>
#include <SDL2/SDL.h>
#include "../include/types.h"

SC_MODULE(Input) {
    tlm_utils::simple_target_socket<Input> socket;
    sc_out<bool> interrupt_out;
    
    bool left, right, space, quit;
    bool interrupt_flag;
    sc_event flag_changed;
    
    Input(sc_module_name name);
    
    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
    void poll_process();
    void drive_interrupt();
};

#endif