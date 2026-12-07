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

    // Time limit (seconds, 0 = none) for the exact SCP of BIN-COVER-OPT.
    double scp_time_limit;

    solution comp_e_next_load_impl(bool with_drop);

    solution bin_cover_impl(bool with_drop, bool exact_scp, bool next_fit_bpp = false);

    vector<function<solution(algorithms &)>> algorithm_functions = {
            &algorithms::ilp, // 0
            &algorithms::e_next_load, // 1
            &algorithms::load_next_e, // 2
            &algorithms::bin_cover, // 3 
            &algorithms::bin_cover_mission, // 4
            &algorithms::near_fit, // 5
            &algorithms::e_next_load_decreasing, // 6
            &algorithms::load_next_e_decreasing, // 7
            &algorithms::bin_cover_decreasing, // 8
            &algorithms::comp_e_next_load // 9
    };

public:
    explicit algorithms(const deployment&, double scp_time_limit = 0);

    solution run_experiment(int);

    solution ilp();
    solution ilp_drop();

    // OPT-D with missions identified by their leftmost pylon (same optimum as ilp_drop, smaller model).
    solution ilp_drop_leftmost();

    solution e_next_load();

    solution load_next_e();
    
    solution bin_cover();
    
    solution bin_cover_mission();

    solution near_fit();

    solution e_next_load_decreasing();

    solution load_next_e_decreasing();
    
    solution bin_cover_decreasing();

    // Kept as internal legacy implementation; not exposed in public algorithm ids.
    solution bin_cover_mission_decreasing();

    solution comp_e_next_load();

    solution near_fit_drop();

    solution e_next_load_decreasing_drop();

    solution load_next_e_decreasing_drop();

    solution bin_cover_decreasing_drop();

    solution comp_e_next_load_drop();

    solution dop_bin();

    solution bin_cover_opt();

    solution bin_cover_opt_next_fit();

    solution bin_cover_opt_drop();
};

#endif //ALGORITHMS_H
