#ifndef CPU_H
#define CPU_H

#include <systemc.h>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/tlm_quantumkeeper.h>
#include <vector>
#include <utility>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <SDL2/SDL.h>
#include "../include/constants.h"
#include "../include/types.h"
#include "../include/utils.h"

SC_MODULE(CPU) {
    tlm_utils::simple_initiator_socket<CPU> bus_socket;
    sc_in<bool> interrupt_in;
    
    int player_x, player_y;
    std::vector<Invader> invaders;
    std::vector<Bunker> bunkers;
    std::vector<std::pair<int, int>> player_bullets;
    std::vector<std::pair<int, int>> invader_bullets;
    bool direction_right;
    double invader_speed;
    int score;
    GameState state;
    int restart_counter;
    bool prev_space;
    bool curr_left, curr_right, curr_space, curr_quit;
    tlm_utils::tlm_quantumkeeper qk;
    unsigned long frame_count;
    Uint32 start_ticks;
    bool debug;
    RowMinMax row_minmax[INVADER_ROWS];
    double dvfs_scale;
    QRNG qrng;
    
    sc_dt::uint64 invaders_addr;
    sc_dt::uint64 player_bullets_addr;
    sc_dt::uint64 invader_bullets_addr;
    sc_dt::uint64 bunkers_addr;
    sc_dt::uint64 score_addr;
    sc_dt::uint64 minmax_addr;
    sc_dt::uint64 player_bullets_size_addr;
    sc_dt::uint64 invader_bullets_size_addr;
    sc_dt::uint64 bunkers_size_addr;
    
    tlm::tlm_dmi dmi_data;
    bool have_dmi;
    
    CPU(sc_module_name name);
    
    void restart();
    void send_write(sc_dt::uint64 addr, unsigned char* data, unsigned int len);
    void send_read(sc_dt::uint64 addr, unsigned char* data, unsigned int len);
    double read_power();
    void update_power(int ops, double* scale);
    void read_inputs(InputState* is);
    void clear_interrupt();
    void write_to_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len);
    void read_from_mem(sc_dt::uint64 addr, unsigned char* data, unsigned int len);
    void collect_draw_commands(std::vector<DrawCommand>& cmds);
    void collect_text_commands(std::vector<TextCommand>& tcmds);
    void move_invaders_row(int row, double speed, bool right, int move_down, bool do_lateral);
    void move_player_bullets();
    void move_invader_bullets();
    void offload_to_accel();
    double nn_predict(double in1, double in2);
    void nn_train(double in1, double in2, double target, double lr);
    void game_process();
};

#endif