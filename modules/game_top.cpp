#include "game_top.h"

GameTop::GameTop(sc_module_name name) : sc_module(name),
    cpu("cpu"), bus("bus"), display("display"), input("input"), 
    power("power"), accel("accel"), memory("memory"), nn_accel("nn_accel") {
    
    cpu.bus_socket.bind(bus.cpu_socket);
    bus.input_socket.bind(input.socket);
    bus.display_socket.bind(display.socket);
    bus.power_socket.bind(power.socket);
    bus.accel_socket.bind(accel.socket);
    bus.memory_socket.bind(memory.socket);
    bus.nn_accel_socket.bind(nn_accel.socket);
    
    accel.mem_socket.bind(bus.accel_master_socket);
    
    input.interrupt_out.bind(interrupt_sig);
    cpu.interrupt_in.bind(interrupt_sig);
    
    debug = false;
    cpu.debug = debug;
}