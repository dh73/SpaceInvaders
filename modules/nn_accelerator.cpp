#include "nn_accelerator.h"

NNAccelerator::NNAccelerator(sc_module_name name) : sc_module(name) {
    socket.register_b_transport(this, &NNAccelerator::b_transport);
}

void NNAccelerator::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    tlm::tlm_command cmd = trans.get_command();
    sc_dt::uint64 addr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    
    if (cmd == tlm::TLM_WRITE_COMMAND && addr == 0) {
        struct { double in1, in2, target, lr; } params;
        memcpy(&params, ptr, sizeof(params));
        mlp_mutex.lock();
        mlp.train(params.in1, params.in2, params.target, params.lr);
        mlp_mutex.unlock();
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else if (cmd == tlm::TLM_READ_COMMAND && addr == 4) {
        struct { double in1, in2; } inputs;
        memcpy(&inputs, ptr, sizeof(inputs));
        mlp_mutex.lock();
        double pred = mlp.predict(inputs.in1, inputs.in2);
        mlp_mutex.unlock();
        memcpy(ptr, &pred, sizeof(double));
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else {
        trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
    }
    delay += sc_time(10, SC_NS);
}