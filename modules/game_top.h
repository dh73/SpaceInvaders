#ifndef GAME_TOP_H
#define GAME_TOP_H

#include <systemc.h>
#include "cpu.h"
#include "bus.h"
#include "display.h"
#include "input.h"
#include "power_model.h"
#include "accelerator.h"
#include "memory.h"
#include "nn_accelerator.h"

SC_MODULE(GameTop) {
    CPU cpu;
    Bus bus;
    Display display;
    Input input;
    PowerModel power;
    Accelerator accel;
    Memory memory;
    NNAccelerator nn_accel;
    
    sc_signal<bool> interrupt_sig;
    bool debug;
    
    GameTop(sc_module_name name);
};

#endif