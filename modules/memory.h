#ifndef MEMORY_H
#define MEMORY_H

#include <systemc.h>
#include <tlm.h>
#include <tlm_utils/simple_target_socket.h>
#include <cstring>
#include "../include/constants.h"

struct Memory : public sc_module, public tlm::tlm_fw_transport_if<tlm::tlm_base_protocol_types> {
    SC_HAS_PROCESS(Memory);
    
    tlm::tlm_target_socket<32> socket;
    unsigned char mem_data[MEM_SIZE];
    
    Memory(sc_module_name name);
    
    virtual void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
    virtual tlm::tlm_sync_enum nb_transport_fw(tlm::tlm_generic_payload& trans, tlm::tlm_phase& phase, sc_time& delay);
    virtual bool get_direct_mem_ptr(tlm::tlm_generic_payload& trans, tlm::tlm_dmi& dmi_data);
    virtual unsigned int transport_dbg(tlm::tlm_generic_payload& trans);
};

#endif