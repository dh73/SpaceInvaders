#include "bus.h"

Bus::Bus(sc_module_name name) : sc_module(name), cpu_socket("cpu_socket"), accel_master_socket("accel_master_socket") {
    cpu_socket.bind(*this);
    accel_master_socket.bind(*this);
}

void Bus::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    sc_dt::uint64 addr = trans.get_address();
    
    if (addr >= INPUT_BASE_ADDR && addr < DISPLAY_BASE_ADDR) {
        trans.set_address(addr - INPUT_BASE_ADDR);
        input_socket->b_transport(trans, delay);
    } else if (addr >= DISPLAY_BASE_ADDR && addr < POWER_BASE_ADDR) {
        trans.set_address(addr - DISPLAY_BASE_ADDR);
        display_socket->b_transport(trans, delay);
    } else if (addr >= POWER_BASE_ADDR && addr < ACCEL_BASE_ADDR) {
        trans.set_address(addr - POWER_BASE_ADDR);
        power_socket->b_transport(trans, delay);
    } else if (addr >= ACCEL_BASE_ADDR && addr < MEMORY_BASE_ADDR) {
        trans.set_address(addr - ACCEL_BASE_ADDR);
        accel_socket->b_transport(trans, delay);
    } else if (addr >= MEMORY_BASE_ADDR && addr < NN_ACCEL_BASE_ADDR) {
        trans.set_address(addr - MEMORY_BASE_ADDR);
        memory_socket->b_transport(trans, delay);
    } else if (addr >= NN_ACCEL_BASE_ADDR) {
        trans.set_address(addr - NN_ACCEL_BASE_ADDR);
        nn_accel_socket->b_transport(trans, delay);
    } else {
        trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
    }
}

tlm::tlm_sync_enum Bus::nb_transport_fw(tlm::tlm_generic_payload& trans, tlm::tlm_phase& phase, sc_time& delay) {
    return tlm::TLM_ACCEPTED;
}

bool Bus::get_direct_mem_ptr(tlm::tlm_generic_payload& trans, tlm::tlm_dmi& dmi_data) {
    sc_dt::uint64 addr = trans.get_address();
    
    if (addr >= MEMORY_BASE_ADDR && addr < NN_ACCEL_BASE_ADDR) {
        trans.set_address(addr - MEMORY_BASE_ADDR);
        bool ok = memory_socket->get_direct_mem_ptr(trans, dmi_data);
        if (ok) {
            dmi_data.set_start_address(dmi_data.get_start_address() + MEMORY_BASE_ADDR);
            dmi_data.set_end_address(dmi_data.get_end_address() + MEMORY_BASE_ADDR);
        }
        return ok;
    }
    return false;
}

unsigned int Bus::transport_dbg(tlm::tlm_generic_payload& trans) {
    return 0;
}