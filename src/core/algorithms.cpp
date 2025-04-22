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


solution algorithms::ilp() {
    vector<double> delivery_points = dep.get_delivery_points();
    vector<double> launches = dep.get_launches();
    vector<double> rendezvouses = dep.get_rendezvouses();
    vector<int> weights = dep.get_weights();
    int num_deliveries = dep.get_num_deliveries();
    int num_drones = num_deliveries;
    int drone_load = dep.get_drone_load();
    int drone_battery = dep.get_drone_battery();
    int N = num_deliveries;
    double height = dep.get_height();
    double distance = dep.get_distance();
    double energy_unit_cost = dep.get_energy_unit_cost();
    double available_energy = drone_battery - (2 * energy_unit_cost * sqrt(height * height + distance * distance));

    try {
        GRBEnv env = GRBEnv(true);
        // env.set("LogFile", "mip1.log");
        env.set("OutputFlag", "0");

        int max_threads = static_cast<int>(thread::hardware_concurrency());
        env.set(GRB_IntParam_Threads, max_threads);

        env.start();
        GRBModel model = GRBModel(env);

        // Disable log output
        model.set(GRB_IntParam_OutputFlag, 0);

        // Variables for drones
        GRBVar y[num_deliveries];
        for (int j = 0; j < num_drones; j++) {
            y[j] = model.addVar(0.0, 1.0, 1.0, GRB_BINARY);
        }

        // Variables: if delivery i served by drone j
        vector<vector<GRBVar>> x(num_deliveries, vector<GRBVar>(num_drones));
        for (int i = 0; i < delivery_points.size(); i++) {
            for (int j = 0; j < num_drones; j++){
                x[i][j] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
            }
        }

        model.update();

        // constr (2)
        GRBLinExpr delivery_is_served;
        for (int i = 0; i < num_deliveries; i++) {
            delivery_is_served = 0;
            for (int j = 0; j < num_drones; j++){
                delivery_is_served += x[i][j];
            }
            model.addConstr(delivery_is_served == 1);
        }

        // constr (4)
        GRBLinExpr sum_weight;
        for (int j = 0; j < num_drones; j++){
            sum_weight = 0;
            for (int i = 0; i < num_deliveries; i++){
                sum_weight += weights[i] * x[i][j]; 
            }
            model.addConstr(sum_weight <= drone_load * y[j]);   
        }

        GRBLinExpr sum_lr;
        for (int j = 0; j < num_drones; j++){
            sum_lr = 0;
            for (int i = 0; i < num_deliveries; i++){
                sum_lr += x[i][j];
            }
            model.addConstr(sum_lr <= num_deliveries * y[j]);   
        }

        for (int j = 0; j < num_drones; j++){
            for (int l = 0; l < num_deliveries; l++){
                for (int r = 0; r < num_deliveries; r++){
                    model.addQConstr(energy_unit_cost * x[l][j] * x[r][j] * (abs(launches[l]-rendezvouses[r])) <= available_energy * y[j]);
                }
            }
        }

        // for obj function (1)
        GRBLinExpr sum_used_drones;
        for (int j = 0; j < num_drones; j++) {
            sum_used_drones += y[j];
        }

        model.update();
        model.setObjective(sum_used_drones, GRB_MINIMIZE);
        model.optimize();

        cout << "Obj: " << model.get(GRB_DoubleAttr_ObjVal) << endl;

        // cout << "delivery - drone " <<endl;
        // for (int j = 0; j < num_drones; j++){
        //     for (int i = 0; i < num_deliveries; i++){
        //         if (x[i][j].get(GRB_DoubleAttr_X) == 1){
        //             cout << "i: " << i << " j: " << j <<endl;
        //         }
        //     }
        // }

    } catch (GRBException &e) {
        cout << "Error code = " << e.getErrorCode() << endl;
        cout << e.getMessage() << endl;
    } catch (...) {
        cout << "Exception during optimization" << endl;
    }

    solution sol;
    return sol;
}


// solution algorithms::ilp() {
//     vector<double> delivery_points = dep.get_delivery_points();
//     vector<double> launches = dep.get_launches();
//     vector<double> rendezvouses = dep.get_rendezvouses();
//     vector<int> weights = dep.get_weights();
//     int num_deliveries = dep.get_num_deliveries();
//     int num_drones = num_deliveries;
//     int drone_load = dep.get_drone_load();
//     int drone_battery = dep.get_drone_battery();
//     int N = num_deliveries;
//     double height = dep.get_height();
//     double distance = dep.get_distance();
//     double energy_unit_cost = dep.get_energy_unit_cost();
//     double available_energy = drone_battery - (2 * energy_unit_cost * sqrt(height * height + distance * distance));

//     try {
//         GRBEnv env = GRBEnv(true);
//         // env.set("LogFile", "mip1.log");
//         env.set("OutputFlag", "0");

//         int max_threads = static_cast<int>(thread::hardware_concurrency());
//         env.set(GRB_IntParam_Threads, max_threads);

//         env.start();
//         GRBModel model = GRBModel(env);

//         // Disable log output
//         model.set(GRB_IntParam_OutputFlag, 0);

//         // Variables for drones
//         GRBVar y[num_deliveries];
//         for (int j = 0; j < num_drones; j++) {
//             y[j] = model.addVar(0.0, 1.0, 1.0, GRB_BINARY); ///// 1.0
//         }

//         // Variables: if delivery i served by drone j
//         vector<vector<GRBVar>> x(num_deliveries, vector<GRBVar>(num_drones));
//         for (int i = 0; i < delivery_points.size(); i++) {
//             for (int j = 0; j < num_drones; j++){
//                 x[i][j] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
//             }
//         }

//         // Variables: if point i is used by drone j as launch point
//         vector<vector<GRBVar>> z(launches.size(), vector<GRBVar>(num_drones));
//         for (int i = 0; i < launches.size(); i++) {
//             for (int j = 0; j < num_drones; j++){
//                 z[i][j] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
//             }
//         }

//         // Variables: if point i is used by drone j as ending point
//         vector<vector<GRBVar>> w(rendezvouses.size(), vector<GRBVar>(num_drones));
//         for (int i = 0; i < rendezvouses.size(); i++) {
//             for (int j = 0; j < num_drones; j++){
//                 w[i][j] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
//             }
//         }

//         model.update();

//         // constr (2)
//         GRBLinExpr delivery_is_served;
//         for (int i = 0; i < num_deliveries; i++) {
//             delivery_is_served = 0;
//             for (int j = 0; j < num_drones; j++){
//                 delivery_is_served += x[i][j];
//             }
//             model.addConstr(delivery_is_served == 1);
//         }

//         // // constr (3): It think it can be removed

//         // constr (4)
//         GRBLinExpr sum_weight;
//         for (int j = 0; j < num_drones; j++){
//             sum_weight = 0;
//             for (int i = 0; i < num_deliveries; i++){
//                 sum_weight += weights[i] * x[i][j]; 
//             }
//             model.addConstr(sum_weight <= drone_load * y[j]);   
//         }

//         // constr (5)
//         GRBLinExpr sum_launches;
//         for (int j = 0; j < num_drones; j++){
//             sum_launches = 0;
//             for (int i = 0; i < launches.size(); i++){
//                 sum_launches += z[i][j];
//             }
//             model.addConstr(sum_launches == y[j]);   
//         }

//         // constr (6)
//         GRBLinExpr sum_rendezvouses;
//         for (int j = 0; j < num_drones; j++){
//             sum_rendezvouses = 0;
//             for (int i = 0; i < rendezvouses.size(); i++){
//                 sum_rendezvouses += w[i][j];
//             }
//             model.addConstr(sum_rendezvouses == y[j]);   
//         }

//         ///////////////////////
//         // for (int j = 0; j < num_drones; j++){
//         //     for (int l = 0; l < num_deliveries; l++){
//         //         for (int r = 0; r < num_deliveries; r++){
//         //             model.addQConstr(energy_unit_cost * x[l][j] * x[r][j] * (abs(launches[l]-rendezvouses[r])) <= available_energy * y[j]);
//         //         }
//         //     }
//         // }

//         ///////////////////////

//         // // constr (7)
//         // for (int j = 0; j < num_drones; j++){
//         //     for (int l = 0; l < launches.size(); l++){
//         //         for (int k = 0; k < rendezvouses.size(); k++){
//         //             model.addQConstr(energy_unit_cost * w[k][j] * z[l][j] * (abs(launches[l]-rendezvouses[k])) <= available_energy * y[j]);         
//         //         }
//         //     }
//         // }

//         // // constr (8)
//         // GRBLinExpr sum_l;
//         // for (int j = 0; j < num_drones; j++){
//         //     sum_l = 0;
//         //     for (int l = 0; l < launches.size(); l++){
//         //         sum_l += z[l][j] * launches[l];
//         //     }

//         //     for (int i = 0; i < num_deliveries; i++){
//         //         model.addQConstr(y[j] * sum_l <= delivery_points[i] + N * (1-x[i][j])); 
//         //     }
//         // }

//         // // constr (9)
//         // GRBLinExpr sum_r;
//         // for (int j = 0; j < num_drones; j++){
//         //     sum_r = 0;
//         //     for (int k = 0; k < rendezvouses.size(); k++){
//         //         sum_r += w[k][j] * rendezvouses[k];
//         //     }

//         //     for (int i = 0; i < num_deliveries; i++){
//         //         model.addQConstr(y[j] * sum_r <= delivery_points[i] - N * (1-x[i][j])); 
//         //     }
//         // }

//         // for obj function (1)
//         GRBLinExpr sum_used_drones;
//         for (int j = 0; j < num_drones; j++) {
//             sum_used_drones += y[j];
//         }

//         model.update();
//         model.setObjective(sum_used_drones, GRB_MINIMIZE);
//         model.optimize();

//         cout << "Obj: " << model.get(GRB_DoubleAttr_ObjVal) << endl;

//         cout << "delivery - drone " <<endl;
//         for (int j = 0; j < num_drones; j++){
//             for (int i = 0; i < num_deliveries; i++){
//                 if (x[i][j].get(GRB_DoubleAttr_X) == 1){
//                     cout << "i: " << i << " j: " << j <<endl;
//                 }
                
//             }
//         }

//         cout << endl;
//         cout << "zzzzz " << endl;
//         for (int i = 0; i < launches.size(); i++) {
//             for (int j = 0; j < num_drones; j++){
//                 if (z[i][j].get(GRB_DoubleAttr_X) == 1){
//                     cout << "i: " << i << " j: " << j <<endl;
//                 }
//             }
//         }

//         cout << endl;
//         cout << "wwwww " << endl;
//         for (int i = 0; i < launches.size(); i++) {
//             for (int j = 0; j < num_drones; j++){
//                 if (w[i][j].get(GRB_DoubleAttr_X) == 1){
//                     cout << "i: " << i << " j: " << j <<endl;
//                 }
//             }
//         }

    
//     } catch (GRBException &e) {
//         cout << "Error code = " << e.getErrorCode() << endl;
//         cout << e.getMessage() << endl;
//     } catch (...) {
//         cout << "Exception during optimization" << endl;
//     }

//     solution sol;
//     return sol;
// }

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
