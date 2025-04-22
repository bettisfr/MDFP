#include "algorithms.h"
#include <utility>
#include <vector>
#include <algorithm>
#include <iterator>
#include <iomanip>
#include <thread>

#include "gurobi_c++.h"
#include "../util/util.h"

using namespace std;

algorithms::algorithms(const deployment& m_dep) : dep(m_dep) {
}

// Useless (and stupid) method, but it was nice to use a vector of pointers to methods :-D
solution algorithms::run_experiment(int algorithm) {
    int index = algorithm;
    solution out;

    if (index >= 0 && index <= 2) {
        out = algorithm_functions[index](*this);
    } else {
        cerr << "Invalid algorithm index." << endl;
    }

    return out;
}

solution algorithms::opt() {
    cout << "opt" << endl;
    solution sol;
    return sol;
}

solution algorithms::alg1() {
    cout << "alg1" << endl;
    solution sol;
    return sol;
}

solution algorithms::alg2() {
    cout << "alg2" << endl;
    solution sol;
    return sol;
}
