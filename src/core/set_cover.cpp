#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <thread>

#include "gurobi_c++.h"
#include "set_cover.h"

set_cover_result exact_set_cover(const vector<vector<int>> &family,
                                 int num_elements,
                                 const vector<int> &warm_start,
                                 double time_limit) {
    // Merge identical sets: unique[k] is the index in family of the k-th distinct set.
    map<vector<int>, int> distinct;
    vector<int> unique;
    vector<int> unique_of(family.size());
    for (int s = 0; s < (int)family.size(); s++) {
        vector<int> key = family[s];
        sort(key.begin(), key.end());
        auto [it, inserted] = distinct.emplace(key, (int)unique.size());
        if (inserted) {
            unique.push_back(s);
        }
        unique_of[s] = it->second;
    }

    // Sets containing each element.
    vector<vector<int>> containing(num_elements);
    for (int k = 0; k < (int)unique.size(); k++) {
        for (int e: family[unique[k]]) {
            containing[e].push_back(k);
        }
    }

    set_cover_result result;
    try {
        GRBEnv env(true);
        env.set(GRB_IntParam_OutputFlag, 0);
        env.set(GRB_IntParam_Threads, static_cast<int>(thread::hardware_concurrency()));
        if (time_limit > 0) {
            env.set(GRB_DoubleParam_TimeLimit, time_limit);
        }
        env.start();
        GRBModel model(env);

        vector<GRBVar> y(unique.size());
        for (auto &var: y) {
            var = model.addVar(0.0, 1.0, 1.0, GRB_BINARY);
        }
        for (int e = 0; e < num_elements; e++) {
            if (containing[e].empty()) {
                cerr << "Set cover: element " << e << " belongs to no set." << endl;
                exit(EXIT_FAILURE);
            }
            GRBLinExpr covered = 0;
            for (int k: containing[e]) {
                covered += y[k];
            }
            model.addConstr(covered >= 1);
        }

        for (int s: warm_start) {
            y[unique_of[s]].set(GRB_DoubleAttr_Start, 1.0);
        }

        model.set(GRB_IntAttr_ModelSense, GRB_MINIMIZE);
        model.optimize();

        const int status = model.get(GRB_IntAttr_Status);
        if (model.get(GRB_IntAttr_SolCount) == 0) {
            cerr << "Set cover: Gurobi found no cover (status " << status << ")." << endl;
            exit(EXIT_FAILURE);
        }
        result.optimal = (status == GRB_OPTIMAL);
        for (int k = 0; k < (int)unique.size(); k++) {
            if (y[k].get(GRB_DoubleAttr_X) > 0.5) {
                result.selected.push_back(unique[k]);
            }
        }
    } catch (GRBException &e) {
        cerr << "Set cover: Gurobi error " << e.getErrorCode() << ": " << e.getMessage() << endl;
        exit(EXIT_FAILURE);
    }
    return result;
}
