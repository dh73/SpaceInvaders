#ifndef BUS_H
#define BUS_H

#include <systemc.h>
#include <tlm.h>
#include <tlm_utils/simple_initiator_socket.h>
#include "../include/constants.h"

struct Bus : public sc_module, public tlm::tlm_fw_transport_if<tlm::tlm_base_protocol_types> {
    SC_HAS_PROCESS(Bus);
    
    tlm::tlm_target_socket<32> cpu_socket;
    tlm::tlm_target_socket<32> accel_master_socket;
    tlm_utils::simple_initiator_socket<Bus> input_socket;
    tlm_utils::simple_initiator_socket<Bus> display_socket;
    tlm_utils::simple_initiator_socket<Bus> power_socket;
    tlm_utils::simple_initiator_socket<Bus> accel_socket;
    tlm_utils::simple_initiator_socket<Bus> memory_socket;
    tlm_utils::simple_initiator_socket<Bus> nn_accel_socket;
    
    Bus(sc_module_name name);
    
    virtual void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
    virtual tlm::tlm_sync_enum nb_transport_fw(tlm::tlm_generic_payload& trans, tlm::tlm_phase& phase, sc_time& delay);
    virtual bool get_direct_mem_ptr(tlm::tlm_generic_payload& trans, tlm::tlm_dmi& dmi_data);
    virtual unsigned int transport_dbg(tlm::tlm_generic_payload& trans);
};

#endif