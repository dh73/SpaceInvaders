#ifndef POWER_MODEL_H
#define POWER_MODEL_H

#include <systemc.h>
#include <tlm_utils/simple_target_socket.h>
#include <random>
#include <ctime>
#include <algorithm>
#include <cmath>

SC_MODULE(PowerModel) {
    tlm_utils::simple_target_socket<PowerModel> socket;
    
    double static_power_base;
    double dynamic_energy_per_op;
    double leakage_factor;
    double total_energy;
    sc_time last_time;
    double temperature;
    double voltage;
    std::default_random_engine generator;
    std::normal_distribution<double> volt_dist;
    double heat_coeff;
    double cool_coeff;
    double ambient;
    double kalman_gain;
    double energy_decay;
    
    PowerModel(sc_module_name name);
    
    double get_static_power();
    void update_temperature(double delta_energy);
    void predict_voltage();
    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay);
};

#endif