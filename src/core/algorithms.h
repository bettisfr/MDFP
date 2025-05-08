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
            &algorithms::bin_cover_mission_decreasing // 9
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
};

#endif //ALGORITHMS_H
