#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <iostream>
#include <vector>
#include <tuple>
#include <functional>
#include <cmath>
#include <unordered_set>

#include "../io/input.h"
#include "../io/output.h"
#include "deployment.h"

using namespace std;

class algorithms {

private:
    deployment dep;
    solution sol;

    vector<function<solution(algorithms &)>> algorithm_functions = {
            &algorithms::ilp, // 0
            &algorithms::energy_next_load, // 1
            &algorithms::load_next_energy, // 2
            &algorithms::bin_cover, // 3
            &algorithms::bin_cover_mission, // 4
            &algorithms::near_fit, // 5
            &algorithms::energy_next_load_decreasing, // 6
            &algorithms::load_next_energy_decreasing, // 7
            &algorithms::bin_cover_decreasing, // 8
            &algorithms::bin_cover_mission_decreasing, // 9
            &algorithms::near_fit_drop, // 10
            &algorithms::energy_next_load_drop, // 11
            &algorithms::load_next_energy_drop, // 12
            &algorithms::bin_cover_drop, // 13
            &algorithms::bin_cover_mission_drop, // 14
            &algorithms::energy_next_load_decreasing_drop, // 15
            &algorithms::load_next_energy_decreasing_drop, // 16
            &algorithms::bin_cover_decreasing_drop, // 17
            &algorithms::bin_cover_mission_decreasing_drop, // 18
            &algorithms::ilp_drop, // 19
            &algorithms::comp_e_next_load, // 20
            &algorithms::comp_e_next_load_drop, // 21
            &algorithms::dop_bin, // 22
            &algorithms::dop_bin_drop // 23
    };

public:
    explicit algorithms(const deployment&);    

    solution run_experiment(int);

    solution ilp();

    solution energy_next_load();

    solution load_next_energy();
    
    solution bin_cover();
    
    solution bin_cover_mission();

    solution near_fit();

    solution energy_next_load_decreasing();

    solution load_next_energy_decreasing();
    
    solution bin_cover_decreasing();
    
    solution bin_cover_mission_decreasing();

    solution near_fit_drop();

    solution energy_next_load_drop();

    solution load_next_energy_drop();

    solution bin_cover_drop();

    solution bin_cover_mission_drop();

    solution energy_next_load_decreasing_drop();

    solution load_next_energy_decreasing_drop();

    solution bin_cover_decreasing_drop();

    solution bin_cover_mission_decreasing_drop();

    solution ilp_drop();

    solution comp_e_next_load();

    solution comp_e_next_load_drop();

    solution dop_bin();

    solution dop_bin_drop();
};

#endif //ALGORITHMS_H
