#include "power_model.h"

PowerModel::PowerModel(sc_module_name name) : sc_module(name), 
    static_power_base(0.5), dynamic_energy_per_op(0.01), leakage_factor(0.001), 
    total_energy(0.0), temperature(25.0), voltage(1.0), volt_dist(0.0, 0.05), 
    heat_coeff(0.0005), cool_coeff(0.005), ambient(25.0), kalman_gain(0.1), 
    energy_decay(0.95) {
    
    socket.register_b_transport(this, &PowerModel::b_transport);
    last_time = SC_ZERO_TIME;
    generator.seed(static_cast<unsigned>(std::time(nullptr)));
}

double PowerModel::get_static_power() {
    return static_power_base * (1.0 + (temperature - ambient) * 0.01 + leakage_factor * std::pow(temperature, 2)) * std::pow(voltage, 2);
}

void PowerModel::update_temperature(double delta_energy) {
    temperature += delta_energy * heat_coeff - cool_coeff * (temperature - ambient);
    temperature = std::clamp(temperature, ambient, 85.0);
}

void PowerModel::predict_voltage() {
    double measurement = volt_dist(generator);
    voltage += kalman_gain * (measurement - voltage);
    voltage = std::clamp(voltage, 0.8, 1.2);
}

void PowerModel::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    tlm::tlm_command cmd = trans.get_command();
    sc_dt::uint64 addr = trans.get_address();
    unsigned char* ptr = trans.get_data_ptr();
    
    if (cmd == tlm::TLM_READ_COMMAND && addr == 0) {
        *(double*)ptr = total_energy;
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else if (cmd == tlm::TLM_WRITE_COMMAND && addr == 4) {
        double ops_d = *(double*)ptr;
        int ops = static_cast<int>(ops_d);
        sc_time current_time = sc_time_stamp();
        double delta_t = (current_time - last_time).to_seconds();
        predict_voltage();
        double delta_energy = get_static_power() * delta_t + ops * dynamic_energy_per_op * voltage;
        total_energy = total_energy * energy_decay + delta_energy;
        update_temperature(delta_energy);
        last_time = current_time;
        double scale = (total_energy > 800.0) ? 0.5 : (temperature > 70.0 ? 0.8 : 1.0);
        *(double*)ptr = scale;
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else if (cmd == tlm::TLM_WRITE_COMMAND && addr == 8) {
        total_energy = 0.0;
        temperature = ambient;
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else {
        trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
    }
    delay += sc_time(5, SC_NS);
}