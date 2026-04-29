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
            &algorithms::non_overlap, // 5
            &algorithms::energy_next_load_decreasing, // 6
            &algorithms::load_next_energy_decreasing, // 7
            &algorithms::bin_cover_decreasing, // 8
            &algorithms::bin_cover_mission_decreasing, // 9
            &algorithms::non_overlap_cost, // 10
            &algorithms::energy_next_load_cost, // 11
            &algorithms::load_next_energy_cost, // 12
            &algorithms::bin_cover_cost, // 13
            &algorithms::bin_cover_mission_cost, // 14
            &algorithms::energy_next_load_decreasing_cost, // 15
            &algorithms::load_next_energy_decreasing_cost, // 16
            &algorithms::bin_cover_decreasing_cost, // 17
            &algorithms::bin_cover_mission_decreasing_cost, // 18
            &algorithms::ilp_cost // 19
    };

public:
    explicit algorithms(const deployment&);    

    solution run_experiment(int);

    solution ilp();

    solution energy_next_load();

    solution load_next_energy();
    
    solution bin_cover();
    
    solution bin_cover_mission();

    solution non_overlap();

    solution energy_next_load_decreasing();

    solution load_next_energy_decreasing();
    
    solution bin_cover_decreasing();
    
    solution bin_cover_mission_decreasing();

    solution non_overlap_cost();

    solution energy_next_load_cost();

    solution load_next_energy_cost();

    solution bin_cover_cost();

    solution bin_cover_mission_cost();

    solution energy_next_load_decreasing_cost();

    solution load_next_energy_decreasing_cost();

    solution bin_cover_decreasing_cost();

    solution bin_cover_mission_decreasing_cost();

    solution ilp_cost();
};

#endif //ALGORITHMS_H
