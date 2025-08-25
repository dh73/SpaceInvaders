#include "cpu.h"
#include <iostream>
#include <string>

CPU::CPU(sc_module_name name) : sc_module(name), 
    dvfs_scale(1.0),
    invaders_addr(MEMORY_BASE_ADDR + 0x000),
    player_bullets_addr(MEMORY_BASE_ADDR + 0x400),
    invader_bullets_addr(MEMORY_BASE_ADDR + 0x600),
    bunkers_addr(MEMORY_BASE_ADDR + 0x800),
    score_addr(MEMORY_BASE_ADDR + 0x900),
    minmax_addr(MEMORY_BASE_ADDR + 0x904),
    player_bullets_size_addr(MEMORY_BASE_ADDR + 0xA00),
    invader_bullets_size_addr(MEMORY_BASE_ADDR + 0xA08),
    bunkers_size_addr(MEMORY_BASE_ADDR + 0xA10),
    have_dmi(false) {
    
    SC_THREAD(game_process);
    curr_left = curr_right = curr_space = curr_quit = false;
    frame_count = 0;
    debug = false;
    invaders.reserve(INVADER_ROWS * INVADER_COLS);
    bunkers.reserve(4);
    player_bullets.reserve(MAX_PLAYER_BULLETS);
    invader_bullets.reserve(MAX_INVADER_BULLETS);
}

void CPU::restart() {
    score = 0;
    player_x = SCREEN_WIDTH / 2;
    invaders.clear();
    
    for (int row = 0; row < INVADER_ROWS; ++row) {
        for (int col = 0; col < INVADER_COLS; ++col) {
            invaders.push_back({col * INVADER_SPACING + INVADER_START_X, row * INVADER_SPACING + INVADER_START_Y, true, row});
        }
    }
    
    bunkers.clear();
    for (int i = 0; i < 4; ++i) {
        Bunker bk = {100 + i * 140, SCREEN_HEIGHT - 100, 100, 0};
        bunkers.push_back(bk);
    }
    
    player_bullets.clear();
    invader_bullets.clear();
    direction_right = true;
    invader_speed = 2.0;
    curr_left = curr_right = curr_space = curr_quit = false;
    
    write_to_mem(invaders_addr, reinterpret_cast<unsigned char*>(invaders.data()), invaders.size() * sizeof(Invader));
    write_to_mem(bunkers_addr, reinterpret_cast<unsigned char*>(bunkers.data()), bunkers.size() * sizeof(Bunker));
    write_to_mem(score_addr, reinterpret_cast<unsigned char*>(&score), sizeof(int));
    
    size_t zero_size = 0;
    write_to_mem(player_bullets_size_addr, reinterpret_cast<unsigned char*>(&zero_size), sizeof(size_t));
    write_to_mem(invader_bullets_size_addr, reinterpret_cast<unsigned char*>(&zero_size), sizeof(size_t));
    size_t bk_size = bunkers.size();
    write_to_mem(bunkers_size_addr, reinterpret_cast<unsigned char*>(&bk_size), sizeof(size_t));
    
    unsigned char dummy = 0;
    send_write(POWER_BASE_ADDR + 8, &dummy, 1);
}

void CPU::send_write(sc_dt::uint64 addr, unsigned char* data, unsigned int len) {
    tlm::tlm_generic_payload trans;
    trans.set_address(addr);
    trans.set_data_ptr(data);
    trans.set_data_length(len);
    trans.set_command(tlm::TLM_WRITE_COMMAND);
    sc_time delay = SC_ZERO_TIME;
    bus_socket->b_transport(trans, delay);
    qk.inc(delay);
    if (qk.need_sync()) qk.sync();
    if (trans.get_response_status() != tlm::TLM_OK_RESPONSE) {
        SC_REPORT_ERROR("CPU", "Write failed");
    }
}

void CPU::send_read(sc_dt::uint64 addr, unsigned char* data, unsigned int len) {
    tlm::tlm_generic_payload trans;
    trans.set_address(addr);
    trans.set_data_ptr(data);
    trans.set_data_length(len);
    trans.set_command(tlm::TLM_READ_COMMAND);
    sc_time delay = SC_ZERO_TIME;
    bus_socket->b_transport(trans, delay);
    qk.inc(delay);
    if (qk.need_sync()) qk.sync();
    if (trans.get_response_status() != tlm::TLM_OK_RESPONSE) {
        SC_REPORT_ERROR("CPU", "Read failed");
    }
}

double CPU::read_power() {
    double energy = 0.0;
    send_read(POWER_BASE_ADDR + 0, reinterpret_cast<unsigned char*>(&energy), sizeof(double));
    return energy;
}

void CPU::update_power(int ops, double* scale) {
    double buf = static_cast<double>(ops);
    send_write(POWER_BASE_ADDR + 4, reinterpret_cast<unsigned char*>(&buf), sizeof(double));
    *scale = buf;
}

void CPU::read_inputs(InputState* is) {
    send_read(INPUT_BASE_ADDR + 0, reinterpret_cast<unsigned char*>(is), sizeof(InputState));
}

void CPU::clear_interrupt() {
    unsigned char dummy = 0;
    send_write(INPUT_BASE_ADDR + 8, &dummy, 1);
}

void CPU::write_to_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len) {
    if (!have_dmi) {
        tlm::tlm_generic_payload gp;
        gp.set_address(MEMORY_BASE_ADDR);
        have_dmi = bus_socket->get_direct_mem_ptr(gp, dmi_data);
    }
    
    if (have_dmi && addr >= dmi_data.get_start_address() && (addr + len - 1) <= dmi_data.get_end_address() && dmi_data.is_write_allowed()) {
        memcpy(dmi_data.get_dmi_ptr() + (addr - dmi_data.get_start_address()), data, len);
        qk.inc(dmi_data.get_write_latency() * (len / 4));
        if (qk.need_sync()) qk.sync();
    } else {
        send_write(addr, data, len);
    }
}

void CPU::read_from_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len) {
    if (!have_dmi) {
        tlm::tlm_generic_payload gp;
        gp.set_address(MEMORY_BASE_ADDR);
        have_dmi = bus_socket->get_direct_mem_ptr(gp, dmi_data);
    }
    
    if (have_dmi && addr >= dmi_data.get_start_address() && (addr + len - 1) <= dmi_data.get_end_address() && dmi_data.is_read_allowed()) {
        memcpy(data, dmi_data.get_dmi_ptr() + (addr - dmi_data.get_start_address()), len);
        qk.inc(dmi_data.get_read_latency() * (len / 4));
        if (qk.need_sync()) qk.sync();
    } else {
        send_read(addr, data, len);
    }
}

void CPU::collect_draw_commands(std::vector<DrawCommand>& cmds) {
    Uint32 p_color = 0x00FF00;
    cmds.push_back({player_x - 20, player_y + 5, 40, 5, p_color});
    cmds.push_back({player_x - 15, player_y, 30, 5, p_color});
    cmds.push_back({player_x - 10, player_y - 5, 20, 5, p_color});
    cmds.push_back({player_x - 5, player_y - 10, 10, 5, p_color});
    
    for (const auto& inv : invaders) {
        if (inv.alive) {
            Uint32 color;
            switch (inv.row) {
                case 0: color = 0xFF0000; break;
                case 1: color = 0xFF7F00; break;
                case 2: color = 0xFFFF00; break;
                case 3: color = 0x00FF00; break;
                case 4: color = 0x0000FF; break;
                default: color = 0xFFFFFF;
            }
            cmds.push_back({inv.x - 5, inv.y - 10, 10, 5, color});
            cmds.push_back({inv.x - 10, inv.y - 5, 20, 5, color});
            cmds.push_back({inv.x - 15, inv.y, 30, 5, color});
            cmds.push_back({inv.x - 15, inv.y + 5, 5, 5, color});
            cmds.push_back({inv.x - 5, inv.y + 5, 5, 5, color});
            cmds.push_back({inv.x + 5, inv.y + 5, 5, 5, color});
            cmds.push_back({inv.x + 10, inv.y + 5, 5, 5, color});
        }
    }
    
    for (const auto& bunker : bunkers) {
        if (bunker.health > 0) {
            Uint32 b_color = 0x808080;
            cmds.push_back({bunker.x - 20, bunker.y - 10, 40, 20, b_color});
            for (int i = 0; i < bunker.damage_count; ++i) {
                const auto& dp = bunker.damage_pixels[i];
                cmds.push_back({bunker.x + dp.first, bunker.y + dp.second, 2, 2, 0x000000});
            }
        }
    }
    
    for (const auto& b : player_bullets) {
        cmds.push_back({b.first - 2, b.second - 5, 4, 10, 0x00FF00});
    }
    for (const auto& b : invader_bullets) {
        cmds.push_back({b.first - 2, b.second - 5, 4, 10, 0xFF0000});
    }
}

void CPU::collect_text_commands(std::vector<TextCommand>& tcmds) {
    std::string score_str = "Score: " + std::to_string(score) + " Energy: " + std::to_string(static_cast<int>(read_power())) + " mJ";
    TextCommand tc_score = {10, 10, 0xFFFFFF};
    std::strncpy(tc_score.text, score_str.c_str(), 49);
    tc_score.text[49] = '\0';
    tcmds.push_back(tc_score);
    
    if (state == WIN) {
        std::string msg = "You Win! Restarting...";
        TextCommand tc_msg = {180, 200, 0xFFFFFF};
        std::strncpy(tc_msg.text, msg.c_str(), 49);
        tc_msg.text[49] = '\0';
        tcmds.push_back(tc_msg);
    } else if (state == GAME_OVER) {
        std::string msg = "Game Over. Press Space to Restart";
        TextCommand tc_msg = {120, 200, 0xFFFFFF};
        std::strncpy(tc_msg.text, msg.c_str(), 49);
        tc_msg.text[49] = '\0';
        tcmds.push_back(tc_msg);
    }
}

void CPU::move_invaders_row(int row, double speed, bool right, int move_down, bool do_lateral) {
    size_t start = row * INVADER_COLS;
    size_t end = start + INVADER_COLS;
    for (size_t i = start; i < end && i < invaders.size(); ++i) {
        auto& inv = invaders[i];
        if (inv.alive) {
            if (do_lateral) {
                inv.x += right ? static_cast<int>(speed) : -static_cast<int>(speed);
            }
            inv.y += move_down;
        }
    }
    write_to_mem(invaders_addr, reinterpret_cast<unsigned char*>(invaders.data()), invaders.size() * sizeof(Invader));
}

void CPU::move_player_bullets() {
    for (auto& b : player_bullets) {
        b.second -= 5;
        if (qrng.measure()) {
            b.first += (rand() % 3 - 1);
        }
    }
    player_bullets.erase(std::remove_if(player_bullets.begin(), player_bullets.end(), [](const auto& b){ return b.second < 0; }), player_bullets.end());
    size_t current_size = player_bullets.size();
    write_to_mem(player_bullets_addr, reinterpret_cast<unsigned char*>(player_bullets.data()), current_size * sizeof(std::pair<int, int>));
    write_to_mem(player_bullets_size_addr, reinterpret_cast<unsigned char*>(&current_size), sizeof(size_t));
}

void CPU::move_invader_bullets() {
    for (auto& b : invader_bullets) {
        b.second += 3;
        if (qrng.measure()) {
            b.first += (rand() % 3 - 1);
        }
    }
    invader_bullets.erase(std::remove_if(invader_bullets.begin(), invader_bullets.end(), [](const auto& b){ return b.second > SCREEN_HEIGHT; }), invader_bullets.end());
    size_t current_size = invader_bullets.size();
    write_to_mem(invader_bullets_addr, reinterpret_cast<unsigned char*>(invader_bullets.data()), current_size * sizeof(std::pair<int, int>));
    write_to_mem(invader_bullets_size_addr, reinterpret_cast<unsigned char*>(&current_size), sizeof(size_t));
}

void CPU::offload_to_accel() {
    size_t pb_size = player_bullets.size();
    size_t ib_size = invader_bullets.size();
    size_t bk_size = bunkers.size();
    AccelTask task = {invaders_addr, player_bullets_addr, invader_bullets_addr, bunkers_addr, score_addr, minmax_addr, player_bullets_size_addr, invader_bullets_size_addr, bunkers_size_addr, invaders.size(), pb_size, ib_size, bk_size};
    send_write(ACCEL_BASE_ADDR, reinterpret_cast<unsigned char*>(&task), sizeof(AccelTask));
}

double CPU::nn_predict(double in1, double in2) {
    struct { double in1, in2, pred; } data = {in1, in2};
    send_read(NN_ACCEL_BASE_ADDR + 4, reinterpret_cast<unsigned char*>(&data), sizeof(data));
    return data.pred;
}

void CPU::nn_train(double in1, double in2, double target, double lr) {
    struct { double in1, in2, target, lr; } params = {in1, in2, target, lr};
    send_write(NN_ACCEL_BASE_ADDR + 0, reinterpret_cast<unsigned char*>(&params), sizeof(params));
}

void CPU::game_process() {
    qk.set_global_quantum(sc_time(20, SC_MS));
    qk.reset();
    srand(time(NULL));
    player_y = SCREEN_HEIGHT - 30;
    restart();
    state = RUNNING;
    restart_counter = 0;
    prev_space = false;
    start_ticks = SDL_GetTicks();
    frame_count = 0;
    Uint32 frame_start;
    Uint32 frame_time;
    const Uint32 target_frame_time = 16;
    have_dmi = false;
    
    while (true) {
        frame_start = SDL_GetTicks();
        
        if (interrupt_in.read()) {
            clear_interrupt();
            InputState is;
            read_inputs(&is);
            curr_left = is.left;
            curr_right = is.right;
            curr_space = is.space;
            curr_quit = is.quit;
        }
        
        if (curr_quit) break;
        
        int ops = 200;
        update_power(ops, &dvfs_scale);
        
        if (state == RUNNING) {
            if (curr_left) player_x -= 10;
            if (curr_right) player_x += 10;
            
            if (curr_space && !prev_space && player_bullets.size() < MAX_PLAYER_BULLETS) {
                player_bullets.push_back({player_x, player_y - 10});
                write_to_mem(player_bullets_addr, reinterpret_cast<unsigned char*>(player_bullets.data()), player_bullets.size() * sizeof(std::pair<int, int>));
                size_t new_size = player_bullets.size();
                write_to_mem(player_bullets_size_addr, reinterpret_cast<unsigned char*>(&new_size), sizeof(size_t));
            }
            prev_space = curr_space;
            player_x = std::clamp(player_x, 20, SCREEN_WIDTH - 20);
            
            offload_to_accel();
            
            size_t new_pb_size, new_ib_size, new_bk_size;
            read_from_mem(player_bullets_size_addr, reinterpret_cast<unsigned char*>(&new_pb_size), sizeof(size_t));
            player_bullets.resize(new_pb_size);
            read_from_mem(player_bullets_addr, reinterpret_cast<unsigned char*>(player_bullets.data()), player_bullets.size() * sizeof(std::pair<int, int>));
            
            read_from_mem(invader_bullets_size_addr, reinterpret_cast<unsigned char*>(&new_ib_size), sizeof(size_t));
            invader_bullets.resize(new_ib_size);
            read_from_mem(invader_bullets_addr, reinterpret_cast<unsigned char*>(invader_bullets.data()), invader_bullets.size() * sizeof(std::pair<int, int>));
            
            read_from_mem(bunkers_size_addr, reinterpret_cast<unsigned char*>(&new_bk_size), sizeof(size_t));
            bunkers.resize(new_bk_size);
            read_from_mem(bunkers_addr, reinterpret_cast<unsigned char*>(bunkers.data()), bunkers.size() * sizeof(Bunker));
            
            read_from_mem(invaders_addr, reinterpret_cast<unsigned char*>(invaders.data()), invaders.size() * sizeof(Invader));
            read_from_mem(score_addr, reinterpret_cast<unsigned char*>(&score), sizeof(int));
            read_from_mem(minmax_addr, reinterpret_cast<unsigned char*>(row_minmax), sizeof(row_minmax));
            
            int min_x = INT_MAX, max_x = INT_MIN;
            for (int row = 0; row < INVADER_ROWS; ++row) {
                if (row_minmax[row].min_x != INT_MAX) {
                    min_x = std::min(min_x, row_minmax[row].min_x);
                    max_x = std::max(max_x, row_minmax[row].max_x);
                }
            }
            
            if (min_x != INT_MAX) {
                int move_down = 0;
                bool do_lateral = true;
                double effective_speed = std::max(1.0, invader_speed * dvfs_scale);
                
                if (direction_right) {
                    if (max_x + 20 + effective_speed > SCREEN_WIDTH) {
                        direction_right = false;
                        move_down = 20;
                        do_lateral = false;
                    }
                } else {
                    if (min_x - effective_speed < 0) {
                        direction_right = true;
                        move_down = 20;
                        do_lateral = false;
                    }
                }
                
                for (int row = 0; row < INVADER_ROWS; ++row) {
                    move_invaders_row(row, effective_speed, direction_right, move_down, do_lateral);
                }
            }
            
            double player_fire_rate = static_cast<double>(player_bullets.size()) / 10.0;
            double invader_density = static_cast<double>(std::count_if(invaders.begin(), invaders.end(), [](const auto& inv){ return inv.alive; })) / (INVADER_ROWS * INVADER_COLS);
            double ai_pred = nn_predict(player_fire_rate, invader_density);
            
            if (ai_pred > 0.7) {
                invader_speed *= 1.2;
            }
            nn_train(player_fire_rate, invader_density, (score > 50 ? 1.0 : 0.0), 0.01);
            
            if ((rand() % 20 == 0) && invader_bullets.size() < MAX_INVADER_BULLETS) {
                size_t rand_idx = rand() % invaders.size();
                int attempts = 0;
                while (!invaders[rand_idx].alive && attempts < 10) {
                    rand_idx = rand() % invaders.size();
                    attempts++;
                }
                if (invaders[rand_idx].alive) {
                    invader_bullets.push_back({invaders[rand_idx].x, invaders[rand_idx].y + 20});
                    write_to_mem(invader_bullets_addr, reinterpret_cast<unsigned char*>(invader_bullets.data()), invader_bullets.size() * sizeof(std::pair<int, int>));
                    size_t new_size = invader_bullets.size();
                    write_to_mem(invader_bullets_size_addr, reinterpret_cast<unsigned char*>(&new_size), sizeof(size_t));
                }
            }
            
            move_player_bullets();
            move_invader_bullets();
            
            bool player_hit = false;
            for (const auto& b : invader_bullets) {
                if (std::abs(b.first - player_x) < 15 && std::abs(b.second - player_y) < 15) {
                    player_hit = true;
                    break;
                }
            }
            
            bool invaders_reached = false;
            for (const auto& inv : invaders) {
                if (inv.alive && inv.y + 20 > player_y) {
                    invaders_reached = true;
                    break;
                }
            }
            
            if (player_hit || invaders_reached) state = GAME_OVER;
            bool all_dead = std::all_of(invaders.begin(), invaders.end(), [](const auto& inv){ return !inv.alive; });
            if (all_dead) state = WIN;
            
            if (read_power() > 1000) invader_speed = std::max(1.0, invader_speed * 0.8);
            
        } else if (state == WIN) {
            restart_counter++;
            if (restart_counter > 100) {
                restart();
                state = RUNNING;
                restart_counter = 0;
            }
        } else if (state == GAME_OVER) {
            if (curr_space && !prev_space) {
                restart();
                state = RUNNING;
            }
            prev_space = curr_space;
        }
        
        unsigned char dummy = 0;
        send_write(DISPLAY_BASE_ADDR + 0, &dummy, 1);
        
        if (state == RUNNING || state == WIN || state == GAME_OVER) {
            std::vector<DrawCommand> draw_cmds;
            collect_draw_commands(draw_cmds);
            if (!draw_cmds.empty()) {
                send_write(DISPLAY_BASE_ADDR + 4, reinterpret_cast<unsigned char*>(draw_cmds.data()), draw_cmds.size() * sizeof(DrawCommand));
            }
            
            std::vector<TextCommand> text_cmds;
            collect_text_commands(text_cmds);
            if (!text_cmds.empty()) {
                send_write(DISPLAY_BASE_ADDR + 12, reinterpret_cast<unsigned char*>(text_cmds.data()), text_cmds.size() * sizeof(TextCommand));
            }
            send_write(DISPLAY_BASE_ADDR + 16, &dummy, 1);
        }
        
        send_write(DISPLAY_BASE_ADDR + 8, &dummy, 1);
        
        frame_time = SDL_GetTicks() - frame_start;
        if (frame_time < target_frame_time) {
            SDL_Delay(target_frame_time - frame_time);
        }
        
        qk.inc(sc_time(target_frame_time, SC_MS));
        if (qk.need_sync()) qk.sync();
        frame_count++;
    }
    
    Uint32 total_ticks = SDL_GetTicks() - start_ticks;
    std::cout << "Total frames: " << frame_count << std::endl;
    std::cout << "Total real time: " << total_ticks / 1000.0 << " seconds" << std::endl;
    std::cout << "Average FPS: " << (frame_count / (total_ticks / 1000.0)) << std::endl;
    std::cout << "Total simulation time: " << sc_time_stamp().to_seconds() << " seconds" << std::endl;
    sc_stop();
}