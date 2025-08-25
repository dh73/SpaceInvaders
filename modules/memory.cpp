#include "memory.h"

Memory::Memory(sc_module_name name) : sc_module(name), socket("socket") {
    socket.bind(*this);
    memset(mem_data, 0, MEM_SIZE);
}

void Memory::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    sc_dt::uint64 addr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    unsigned int len = trans.get_data_length();
    tlm::tlm_command cmd = trans.get_command();
    
    if (cmd == tlm::TLM_READ_COMMAND || cmd == tlm::TLM_WRITE_COMMAND) {
        if (addr + len > MEM_SIZE) {
            trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }
        
        unsigned char* base = mem_data + addr;
        if (cmd == tlm::TLM_READ_COMMAND) {
            memcpy(ptr, base, len);
        } else {
            memcpy(base, ptr, len);
        }
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else {
        trans.set_response_status(tlm::TLM_COMMAND_ERROR_RESPONSE);
    }
    delay += sc_time(10, SC_NS) * (len / 4);
}

tlm::tlm_sync_enum Memory::nb_transport_fw(tlm::tlm_generic_payload& trans, tlm::tlm_phase& phase, sc_time& delay) {
    return tlm::TLM_ACCEPTED;
}

bool Memory::get_direct_mem_ptr(tlm::tlm_generic_payload& trans, tlm::tlm_dmi& dmi_data) {
    sc_dt::uint64 addr = trans.get_address();
    if (addr >= MEM_SIZE) return false;
    
    dmi_data.allow_read_write();
    dmi_data.set_dmi_ptr(mem_data);
    dmi_data.set_start_address(0);
    dmi_data.set_end_address(MEM_SIZE - 1);
    dmi_data.set_read_latency(sc_time(10, SC_NS));
    dmi_data.set_write_latency(sc_time(10, SC_NS));
    return true;
}

unsigned int Memory::transport_dbg(tlm::tlm_generic_payload& trans) {
    return 0;
}