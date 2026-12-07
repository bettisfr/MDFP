#ifndef INPUT_H
#define INPUT_H

#include <iostream>
#include <ctime>
#include <cstdlib>
#include <map>
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

// Default values
struct input {
    // 0: No prints; 1: Prints
    int log = 1;

    // 0: No save to CSV; 1: Save to CSV
    int save = 0;

    // Application parameters
    int seed = 12;

    // 0: Default values; 1: From cfg file; 2 From command line
    int experiment = 0;

    // opt- OPT - 0
    // e_next_load - 1
    // load_next_e - 2
    // bin_cover - 3
    // bin_cover_mission - 4
    // near_fit - 5
    // e_next_load_decreasing - 6 
    // load_next_e_decreasing - 7
    // bin_cover_decreasing - 8
    // comp_e_next_load - 9
    // ilp_drop - 10 (stub)
    // near_fit_drop - 15 (stub)
    // e_next_load_decreasing_drop - 16 (stub)
    // load_next_e_decreasing_drop - 17 (stub)
    // bin_cover_decreasing_drop - 18 (stub)
    // comp_e_next_load_drop - 19 (stub)
    // bin_cover_opt - 11 (BIN-COVER with exact SCP)
    // bin_cover_opt_next_fit - 12 (BIN-COVER with exact SCP and NEXT-FIT for the BPP)
    // ilp_drop_leftmost - 13 (OPT-D with missions identified by their leftmost pylon)
    // dop_bin - 20
    // bin_cover_opt_drop - 21 (BIN-COVER with exact SCP, drop costs)
    int algorithm = 1;

    // Number or random instances to be performed (when doing plots)
    int iterations = 1;

    // Name of the experiment (just a string to be used when loading/saving)
    string exp_name = "default";

    // Directory where the output CSV is written
    string output_dir = "output";

    // Number of deliveries
    int num_deliveries = 40;

    // Maximum length of the road
    int max_len_road = 100;

    // Maximum weight for a delivery
    int max_weight = 3;

    // Drone's energy drone_battery
    int drone_battery = 3000;

    // Drone's drone_load capacity
    int drone_load = 5;

    // Height of the deliveries
    double height = 0.5;

    // Distance from the road
    double distance = 1;

    // Energy consumption of a drone per distance
    double energy_unit_cost = 50;

    // starting point of deliveries
    double deliveries_starting_point = 0.3;

    int error = 10;

    // Drop-energy cost of every pylon, drawn uniformly from [min_drop_cost, max_drop_cost].
    // max_drop_cost = 0: no drop cost (MDFP-A).
    // min_drop_cost = max_drop_cost > 0: constant drop cost (MDFP-CD).
    // min_drop_cost < max_drop_cost: arbitrary drop costs (MDFP-AD).
    double min_drop_cost = 0;
    double max_drop_cost = 0;

    // Time limit in seconds for the exact SCP of BIN-COVER-OPT (0 = no limit)
    double scp_time_limit = 0;
};

void print_parameters(const input &);

void save_parameters(const input &);

input load_parameters(input &);

input read_parameters(input &, int, char *[]);

#endif //INPUT_H
