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
            &algorithms::bin_cover_mission // 4
    };

public:
    explicit algorithms(const deployment&);

    vector<int> greedy_set_cover(vector<vector<int>>, vector<int>);

    vector<vector<int>> split_using_energy(vector<int>);

    vector<vector<int>> split_using_load(vector<int>);

    solution run_experiment(int);

    solution ilp();

    solution energy_next_load();

    solution load_next_energy();
    
    solution bin_cover();
    
    solution bin_cover_mission();
};

#endif //ALGORITHMS_H
