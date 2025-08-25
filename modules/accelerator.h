#ifndef ACCELERATOR_H
#define ACCELERATOR_H

#include <systemc.h>
#include <tlm_utils/simple_target_socket.h>
#include <tlm_utils/simple_initiator_socket.h>
#include <vector>
#include <algorithm>
#include <climits>
#include "../include/constants.h"
#include "../include/types.h"

SC_MODULE(Accelerator) {
    tlm_utils::simple_target_socket<Accelerator> socket;
    tlm_utils::simple_initiator_socket<Accelerator> mem_socket;
    
    sc_event accel_trigger[INVADER_ROWS];
    sc_event all_done;
    int completed_rows;
    AccelTask task;
    sc_mutex data_mutex;
    
    enum State { IDLE, COMPUTE_MINMAX, COLLISION_INV, COLLISION_BUNK, DONE };
    State state[INVADER_ROWS];
    
    tlm::tlm_dmi dmi_data;
    bool have_dmi;
    
    Accelerator(sc_module_name name);
    
    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
    void row_process(int row);
    void compute_minmax(int row);
    void collision_check(int row);
    void bunker_collision(int row);
    void read_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len);
    void write_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len);
};

#endif