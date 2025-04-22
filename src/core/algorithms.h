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
            &algorithms::alg1, // 1
            &algorithms::alg2 // 2
    };

public:
    explicit algorithms(const deployment&);

    solution run_experiment(int);

    solution ilp();

    solution alg1();

    solution alg2();
};

#endif //ALGORITHMS_H
