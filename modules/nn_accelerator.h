#ifndef NN_ACCELERATOR_H
#define NN_ACCELERATOR_H

#include <systemc.h>
#include <tlm_utils/simple_target_socket.h>
#include <cstring>
#include "../include/utils.h"

SC_MODULE(NNAccelerator) {
    tlm_utils::simple_target_socket<NNAccelerator> socket;
    
    MLP mlp;
    sc_mutex mlp_mutex;
    
    NNAccelerator(sc_module_name name);
    
    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
};

#endif