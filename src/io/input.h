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
    int seed = 10;

    // 0: Default values; 1: From cfg file; 2 From command line
    int experiment = 0;

    // opt- OPT - 0
    // energy_next_load - 1
    // load_next_energy - 2
    // bin_cover - 3
    // bin_cover_mission - 4
    int algorithm = 4;

    // Number or random instances to be performed (when doing plots)
    int iterations = 1;

    // Name of the experiment (just a string to be used when loading/saving)
    string exp_name = "default";

    // Number of deliveries
    int num_deliveries = 30;

    // Maximum length of the road
    int max_len_road = 100;

    // Maximum weight for a delivery
    int max_weight = 5;

    // Drone's energy drone_battery
    int drone_battery = 5000;

    // Drone's drone_load capacity
    int drone_load = 8;

    // Height of the deliveries
    double height = 0.5;

    // Distance from the road
    double distance = 0.5;

    // Energy consumption of a drone per distance
    double energy_unit_cost = 200;
};

void print_parameters(const input &);

void save_parameters(const input &);

input load_parameters(input &);

input read_parameters(input &, int, char *[]);

#endif //INPUT_H
