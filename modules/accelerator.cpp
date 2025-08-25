#include "accelerator.h"
#include <cstdlib>

Accelerator::Accelerator(sc_module_name name) : sc_module(name), mem_socket("mem_socket") {
    socket.register_b_transport(this, &Accelerator::b_transport);
    for (int row = 0; row < INVADER_ROWS; ++row) {
        sc_core::sc_spawn(sc_core::sc_bind(&Accelerator::row_process, this, row));
        state[row] = IDLE;
    }
    completed_rows = 0;
    have_dmi = false;
}

void Accelerator::b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
    if (trans.get_command() == tlm::TLM_WRITE_COMMAND) {
        memcpy(&task, trans.get_data_ptr(), sizeof(AccelTask));
        completed_rows = 0;
        for (int row = 0; row < INVADER_ROWS; ++row) {
            state[row] = COMPUTE_MINMAX;
            accel_trigger[row].notify(SC_ZERO_TIME);
        }
        wait(all_done);
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    } else {
        trans.set_response_status(tlm::TLM_COMMAND_ERROR_RESPONSE);
    }
    delay += sc_time(3, SC_NS);
}

void Accelerator::row_process(int row) {
    while (true) {
        wait(accel_trigger[row]);
        data_mutex.lock();
        switch (state[row]) {
            case COMPUTE_MINMAX:
                compute_minmax(row);
                state[row] = COLLISION_INV;
                accel_trigger[row].notify(sc_time(2, SC_NS));
                break;
            case COLLISION_INV:
                collision_check(row);
                state[row] = COLLISION_BUNK;
                accel_trigger[row].notify(sc_time(2, SC_NS));
                break;
            case COLLISION_BUNK:
                bunker_collision(row);
                state[row] = DONE;
                completed_rows++;
                if (completed_rows == INVADER_ROWS) {
                    all_done.notify(SC_ZERO_TIME);
                }
                break;
            default: break;
        }
        data_mutex.unlock();
    }
}

void Accelerator::compute_minmax(int row) {
    std::vector<Invader> invaders(task.invaders_size);
    read_mem(task.invaders_addr, reinterpret_cast<unsigned char*>(invaders.data()), task.invaders_size * sizeof(Invader));
    
    RowMinMax mm;
    mm.min_x = INT_MAX;
    mm.max_x = INT_MIN;
    size_t start = row * INVADER_COLS;
    size_t end = start + INVADER_COLS;
    
    for (size_t i = start; i < end && i < task.invaders_size; ++i) {
        const auto& inv = invaders[i];
        if (inv.alive) {
            mm.min_x = std::min(mm.min_x, inv.x);
            mm.max_x = std::max(mm.max_x, inv.x);
        }
    }
    write_mem(task.minmax_addr + row * sizeof(RowMinMax), reinterpret_cast<unsigned char*>(&mm), sizeof(RowMinMax));
}

void Accelerator::collision_check(int row) {
    std::vector<Invader> invaders(task.invaders_size);
    read_mem(task.invaders_addr, reinterpret_cast<unsigned char*>(invaders.data()), task.invaders_size * sizeof(Invader));
    std::vector<std::pair<int, int>> player_bullets(task.player_bullets_size);
    read_mem(task.player_bullets_addr, reinterpret_cast<unsigned char*>(player_bullets.data()), task.player_bullets_size * sizeof(std::pair<int, int>));
    
    int score;
    read_mem(task.score_addr, reinterpret_cast<unsigned char*>(&score), sizeof(int));
    
    size_t start = row * INVADER_COLS;
    size_t end = start + INVADER_COLS;
    auto it = player_bullets.begin();
    
    while (it != player_bullets.end()) {
        bool hit = false;
        for (size_t i = start; i < end && i < task.invaders_size; ++i) {
            auto& inv = invaders[i];
            if (inv.alive && std::abs(inv.x - it->first) < 15 && std::abs(inv.y - it->second) < 15) {
                inv.alive = false;
                score += 10 + row * 5;
                hit = true;
                break;
            }
        }
        if (hit) it = player_bullets.erase(it); else ++it;
    }
    
    write_mem(task.invaders_addr, reinterpret_cast<unsigned char*>(invaders.data()), task.invaders_size * sizeof(Invader));
    task.player_bullets_size = player_bullets.size();
    write_mem(task.player_bullets_addr, reinterpret_cast<unsigned char*>(player_bullets.data()), task.player_bullets_size * sizeof(std::pair<int, int>));
    write_mem(task.player_bullets_size_addr, reinterpret_cast<unsigned char*>(&task.player_bullets_size), sizeof(size_t));
    write_mem(task.score_addr, reinterpret_cast<unsigned char*>(&score), sizeof(int));
}

void Accelerator::bunker_collision(int row) {
    std::vector<Bunker> bunkers(task.bunkers_size);
    read_mem(task.bunkers_addr, reinterpret_cast<unsigned char*>(bunkers.data()), task.bunkers_size * sizeof(Bunker));
    std::vector<std::pair<int, int>> invader_bullets(task.invader_bullets_size);
    read_mem(task.invader_bullets_addr, reinterpret_cast<unsigned char*>(invader_bullets.data()), task.invader_bullets_size * sizeof(std::pair<int, int>));
    
    auto it = invader_bullets.begin();
    while (it != invader_bullets.end()) {
        bool hit = false;
        for (auto& bunker : bunkers) {
            if (bunker.health > 0 && std::abs(it->first - bunker.x) < 20 && std::abs(it->second - bunker.y) < 20) {
                bunker.health -= 10;
                if (bunker.damage_count < MAX_DAMAGE_PIXELS) {
                    bunker.damage_pixels[bunker.damage_count++] = {rand() % 40 - 20, rand() % 20 - 10};
                }
                hit = true;
                break;
            }
        }
        if (hit) it = invader_bullets.erase(it); else ++it;
    }
    
    for (auto& bunker : bunkers) {
        if (bunker.health <= 0) bunker.health = 0;
    }
    
    write_mem(task.bunkers_addr, reinterpret_cast<unsigned char*>(bunkers.data()), task.bunkers_size * sizeof(Bunker));
    task.invader_bullets_size = invader_bullets.size();
    write_mem(task.invader_bullets_addr, reinterpret_cast<unsigned char*>(invader_bullets.data()), task.invader_bullets_size * sizeof(std::pair<int, int>));
    write_mem(task.invader_bullets_size_addr, reinterpret_cast<unsigned char*>(&task.invader_bullets_size), sizeof(size_t));
}

void Accelerator::read_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len) {
    if (!have_dmi) {
        tlm::tlm_generic_payload gp;
        gp.set_address(addr);
        have_dmi = mem_socket->get_direct_mem_ptr(gp, dmi_data);
    }
    
    if (have_dmi && addr >= dmi_data.get_start_address() && (addr + len - 1) <= dmi_data.get_end_address() && dmi_data.is_read_allowed()) {
        memcpy(data, dmi_data.get_dmi_ptr() + (addr - dmi_data.get_start_address()), len);
        sc_time local_delay = dmi_data.get_read_latency() * (len / 4);
        wait(local_delay);
    } else {
        tlm::tlm_generic_payload trans;
        trans.set_address(addr);
        trans.set_data_ptr(data);
        trans.set_data_length(len);
        trans.set_command(tlm::TLM_READ_COMMAND);
        sc_time delay = SC_ZERO_TIME;
        mem_socket->b_transport(trans, delay);
        if (trans.get_response_status() != tlm::TLM_OK_RESPONSE) {
            SC_REPORT_ERROR("Accelerator", "Memory read failed");
        }
        wait(delay);
    }
}

void Accelerator::write_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len) {
    if (!have_dmi) {
        tlm::tlm_generic_payload gp;
        gp.set_address(addr);
        have_dmi = mem_socket->get_direct_mem_ptr(gp, dmi_data);
    }
    
    if (have_dmi && addr >= dmi_data.get_start_address() && (addr + len - 1) <= dmi_data.get_end_address() && dmi_data.is_write_allowed()) {
        memcpy(dmi_data.get_dmi_ptr() + (addr - dmi_data.get_start_address()), data, len);
        sc_time local_delay = dmi_data.get_write_latency() * (len / 4);
        wait(local_delay);
    } else {
        tlm::tlm_generic_payload trans;
        trans.set_address(addr);
        trans.set_data_ptr(data);
        trans.set_data_length(len);
        trans.set_command(tlm::TLM_WRITE_COMMAND);
        sc_time delay = SC_ZERO_TIME;
        mem_socket->b_transport(trans, delay);
        if (trans.get_response_status() != tlm::TLM_OK_RESPONSE) {
            SC_REPORT_ERROR("Accelerator", "Memory write failed");
        }
        wait(delay);
    }
}