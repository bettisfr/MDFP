#include "algorithms.h"
#include <utility>
#include <vector>
#include <algorithm>
#include <iterator>
#include <iomanip>
#include <thread>
#include <cstdlib>
#include <numeric>
#include <optional>

#include "gurobi_c++.h"
#include "orienteering.h"
#include "set_cover.h"
#include "../util/util.h"

using namespace std;

algorithms::algorithms(const deployment& m_dep, double m_scp_time_limit)
        : dep(m_dep), scp_time_limit(m_scp_time_limit) {
}

// Useless (and stupid) method, but it was nice to use a vector of pointers to methods :-D
solution algorithms::run_experiment(int algorithm) {
    if (algorithm >= 0 && algorithm <= 9) {
        return algorithm_functions[algorithm](*this);
    }

    if (algorithm == 15) {
        return near_fit_drop();
    }
    if (algorithm == 16) {
        return e_next_load_decreasing_drop();
    }
    if (algorithm == 17) {
        return load_next_e_decreasing_drop();
    }
    if (algorithm == 18) {
        return bin_cover_decreasing_drop();
    }
    if (algorithm == 19) {
        return comp_e_next_load_drop();
    }

    if (algorithm == 10) {
        return ilp_drop();
    }
    if (algorithm == 13) {
        return ilp_drop_leftmost();
    }
    if (algorithm == 11) {
        return bin_cover_opt();
    }
    if (algorithm == 12) {
        return bin_cover_opt_next_fit();
    }
    if (algorithm == 20) {
        return dop_bin();
    }
    if (algorithm == 21) {
        return bin_cover_opt_drop();
    }

    cerr << "Invalid algorithm index." << endl;
    return solution{};
}


solution algorithms::ilp() {
    vector<double> delivery_points = dep.get_delivery_points();
    vector<int> weights = dep.get_weights();
    int num_deliveries = dep.get_num_deliveries();
    int num_drones = num_deliveries;
    int drone_load = dep.get_drone_load();
    int drone_battery = dep.get_drone_battery();
    double energy_unit_cost = dep.get_energy_unit_cost();
    double available_energy = dep.compute_remaining_energy();

    solution sol;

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

        // Variables: if locations i, k used by drone j to perform deliveries
        vector<vector<vector<GRBVar>>> h(num_drones, vector<vector<GRBVar>>(delivery_points.size(), vector<GRBVar>(delivery_points.size())));
        for (int j = 0; j < num_drones; j++) {
            for (int i = 0; i < delivery_points.size(); i++){
                for (int k = 0; k < delivery_points.size(); k++){
                    h[j][i][k] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
                }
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

        // constr (5)
        ////////////////////////
        // for (int j = 0; j < num_drones; j++){
        //     for (int i = 0; i < num_deliveries; i++){
        //         for (int k = 0; k < num_deliveries; k++){
        //             model.addQConstr(energy_unit_cost * x[i][j] * x[k][j] * (abs(delivery_points[i]-delivery_points[k])) <= available_energy * y[j]);
        //         }
        //     }
        // }
        ///////////////////////
        ////////////////////// new
        for (int j = 0; j < num_drones; j++){
            for (int i = 0; i < delivery_points.size(); i++) {
                for (int k = 0; k < delivery_points.size(); k++){
                    model.addConstr(h[j][i][k] <= x[i][j]);
                    model.addConstr(h[j][i][k] <= x[k][j]);
                }
            }
        }

        for (int j = 0; j < num_drones; j++){
            for (int i = 0; i < delivery_points.size(); i++) {
                for (int k = 0; k < delivery_points.size(); k++){
                    model.addConstr(x[i][j] + x[k][j] - 1 <= h[j][i][k]);
                }
            }
        }

        for (int j = 0; j < num_drones; j++){
            for (int i = 0; i < num_deliveries; i++){
                for (int k = 0; k < num_deliveries; k++){
                    model.addConstr(energy_unit_cost * h[j][i][k] * (abs(delivery_points[i]-delivery_points[k])) <= available_energy * y[j]);
                }
            }
        }
        // //////////////////////

        // for obj function (1)
        GRBLinExpr sum_used_drones;
        for (int j = 0; j < num_drones; j++) {
            sum_used_drones += y[j];
        }

        model.update();
        model.setObjective(sum_used_drones, GRB_MINIMIZE);
        model.optimize();

        const int status = model.get(GRB_IntAttr_Status);
        if (status != GRB_OPTIMAL) {
            cerr << "OPT: Gurobi did not certify optimality (status " << status << ")." << endl;
            std::exit(EXIT_FAILURE);
        }

        vector<vector<int>> flights;
        for (int j = 0; j < num_drones; j++){
            vector<int> m;
            for (int i = 0; i < num_deliveries; i++){
                if (x[i][j].get(GRB_DoubleAttr_X) > 0.5){
                    m.push_back(i);
                }
            }
            if (!m.empty()){
                flights.push_back(m);
            }
        }

        vector<int> loads;
        vector<double> costs;
        for (auto m:flights){
            loads.push_back(dep.compute_load(m));
            costs.push_back(dep.compute_energy(m));
        }
        
        sol.energies = costs;
        sol.weights = loads;
        sol.total_flights = flights;
        sol.proven_optimal = true;

    } catch (GRBException &e) {
        cout << "Error code = " << e.getErrorCode() << endl;
        cout << e.getMessage() << endl;
    } catch (...) {
        cout << "Exception during optimization" << endl;
    }

    return sol;
}

solution algorithms::ilp_drop() {
    vector<double> delivery_points = dep.get_delivery_points();
    vector<int> weights = dep.get_weights();
    vector<double> drop_costs = dep.get_drop_costs();
    int num_deliveries = dep.get_num_deliveries();
    int num_drones = num_deliveries;
    int drone_load = dep.get_drone_load();
    int drone_battery = dep.get_drone_battery();
    double energy_unit_cost = dep.get_energy_unit_cost();
    double available_energy = dep.compute_remaining_energy();

    solution sol;

    try {
        GRBEnv env = GRBEnv(true);
        env.set("OutputFlag", "0");

        int max_threads = static_cast<int>(thread::hardware_concurrency());
        env.set(GRB_IntParam_Threads, max_threads);

        env.start();
        GRBModel model = GRBModel(env);
        model.set(GRB_IntParam_OutputFlag, 0);

        vector<GRBVar> y(num_drones);
        for (int j = 0; j < num_drones; j++) {
            y[j] = model.addVar(0.0, 1.0, 1.0, GRB_BINARY);
        }

        vector<vector<GRBVar>> x(num_deliveries, vector<GRBVar>(num_drones));
        for (int i = 0; i < num_deliveries; i++) {
            for (int j = 0; j < num_drones; j++) {
                x[i][j] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
            }
        }

        vector<vector<vector<GRBVar>>> h(
                num_drones,
                vector<vector<GRBVar>>(num_deliveries, vector<GRBVar>(num_deliveries))
        );
        for (int j = 0; j < num_drones; j++) {
            for (int i = 0; i < num_deliveries; i++) {
                for (int k = 0; k < num_deliveries; k++) {
                    h[j][i][k] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
                }
            }
        }

        model.update();

        for (int i = 0; i < num_deliveries; i++) {
            GRBLinExpr served = 0;
            for (int j = 0; j < num_drones; j++) {
                served += x[i][j];
            }
            model.addConstr(served == 1);
        }

        for (int j = 0; j < num_drones; j++) {
            GRBLinExpr load_expr = 0;
            for (int i = 0; i < num_deliveries; i++) {
                load_expr += weights[i] * x[i][j];
            }
            model.addConstr(load_expr <= drone_load * y[j]);
        }

        for (int j = 0; j < num_drones; j++) {
            for (int i = 0; i < num_deliveries; i++) {
                for (int k = 0; k < num_deliveries; k++) {
                    model.addConstr(h[j][i][k] <= x[i][j]);
                    model.addConstr(h[j][i][k] <= x[k][j]);
                    model.addConstr(x[i][j] + x[k][j] - 1 <= h[j][i][k]);
                }
            }
        }

        for (int j = 0; j < num_drones; j++) {
            GRBLinExpr drop_expr = 0;
            for (int l = 0; l < num_deliveries; l++) {
                drop_expr += drop_costs[l] * x[l][j];
            }

            for (int i = 0; i < num_deliveries; i++) {
                for (int k = 0; k < num_deliveries; k++) {
                    double dist = abs(delivery_points[i] - delivery_points[k]);
                    GRBLinExpr mission_energy = energy_unit_cost * dist * h[j][i][k] + drop_expr;
                    model.addConstr(mission_energy <= available_energy * y[j]);
                }
            }
        }

        GRBLinExpr used_drones = 0;
        for (int j = 0; j < num_drones; j++) {
            used_drones += y[j];
        }

        model.setObjective(used_drones, GRB_MINIMIZE);
        model.optimize();

        const int status = model.get(GRB_IntAttr_Status);
        if (status != GRB_OPTIMAL) {
            cerr << "OPT-D: Gurobi did not certify optimality (status " << status << ")." << endl;
            std::exit(EXIT_FAILURE);
        }

        vector<vector<int>> flights;
        for (int j = 0; j < num_drones; j++) {
            vector<int> mission;
            for (int i = 0; i < num_deliveries; i++) {
                if (x[i][j].get(GRB_DoubleAttr_X) > 0.5) {
                    mission.push_back(i);
                }
            }
            if (!mission.empty()) {
                flights.push_back(mission);
            }
        }

        vector<int> loads;
        vector<double> costs;
        for (const auto &m : flights) {
            loads.push_back(dep.compute_load(m));
            costs.push_back(dep.compute_energy_cost(m));
        }

        sol.energies = costs;
        sol.weights = loads;
        sol.total_flights = flights;
        sol.proven_optimal = true;
    } catch (GRBException &e) {
        cout << "Error code = " << e.getErrorCode() << endl;
        cout << e.getMessage() << endl;
    } catch (...) {
        cout << "Exception during optimization" << endl;
    }

    return sol;
}

// OPT-D with an equivalent ILP in which every mission is identified by its leftmost pylon.
// With the pylons sorted by x, z[p][q] = 1 if pylon p is served by the mission whose leftmost pylon is q
// (so q <= p), and z[q][q] = 1 if that mission exists. The span of the mission led by q is x_p - x_q
// for every pylon p it serves, so the energy constraint is linear without pair variables, and missions
// cannot be relabeled (no symmetry between drones). Pairs (p, q) that exceed the payload capacity or the
// energy budget even on their own are not created. The optimum equals that of ilp_drop().
solution algorithms::ilp_drop_leftmost() {
    const vector<double> &x = dep.get_delivery_points();
    const vector<int> &weights = dep.get_weights();
    const vector<double> &drop = dep.get_drop_costs();
    const int n = dep.get_num_deliveries();
    const int drone_load = dep.get_drone_load();
    const double alpha = dep.get_energy_unit_cost();
    const double available_energy = dep.compute_remaining_energy();

    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int a, int b) { return x[a] < x[b]; });

    solution sol;
    try {
        GRBEnv env = GRBEnv(true);
        env.set("OutputFlag", "0");
        env.set(GRB_IntParam_Threads, static_cast<int>(thread::hardware_concurrency()));
        env.start();
        GRBModel model = GRBModel(env);

        // z[p][q] for q <= p, or nullopt if the pair cannot share a mission.
        vector<vector<optional<GRBVar>>> z(n, vector<optional<GRBVar>>(n));
        for (int q = 0; q < n; q++) {
            const int lead = order[q];
            if (weights[lead] > drone_load || drop[lead] > available_energy) {
                continue;
            }
            z[q][q] = model.addVar(0.0, 1.0, 1.0, GRB_BINARY);
            for (int p = q + 1; p < n; p++) {
                const int last = order[p];
                const double energy = alpha * (x[last] - x[lead]) + drop[lead] + drop[last];
                if (weights[lead] + weights[last] <= drone_load && energy <= available_energy) {
                    z[p][q] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
                }
            }
        }
        model.update();

        // Every pylon is served by exactly one mission.
        for (int p = 0; p < n; p++) {
            GRBLinExpr served = 0;
            bool any = false;
            for (int q = 0; q <= p; q++) {
                if (z[p][q]) {
                    served += *z[p][q];
                    any = true;
                }
            }
            if (!any) {
                cerr << "OPT-D (leftmost): pylon " << order[p] << " cannot be served." << endl;
                std::exit(EXIT_FAILURE);
            }
            model.addConstr(served == 1);
        }

        for (int q = 0; q < n; q++) {
            if (!z[q][q]) {
                continue;
            }
            const GRBVar &open = *z[q][q];
            GRBLinExpr load = 0, drop_energy = 0;
            for (int p = q; p < n; p++) {
                if (z[p][q]) {
                    load += weights[order[p]] * *z[p][q];
                    drop_energy += drop[order[p]] * *z[p][q];
                }
            }
            model.addConstr(load <= drone_load * open);
            for (int p = q; p < n; p++) {
                if (!z[p][q]) {
                    continue;
                }
                if (p > q) {
                    // A pylon is served by the mission led by q only if that mission exists.
                    model.addConstr(*z[p][q] <= open);
                }
                // Span up to pylon p plus the drop costs of the whole mission.
                const double span = alpha * (x[order[p]] - x[order[q]]);
                model.addConstr(span * *z[p][q] + drop_energy <= available_energy * open);
            }
        }

        model.set(GRB_IntAttr_ModelSense, GRB_MINIMIZE);
        model.optimize();

        const int status = model.get(GRB_IntAttr_Status);
        if (status != GRB_OPTIMAL) {
            cerr << "OPT-D (leftmost): Gurobi did not certify optimality (status " << status << ")." << endl;
            std::exit(EXIT_FAILURE);
        }

        vector<vector<int>> flights;
        for (int q = 0; q < n; q++) {
            if (!z[q][q] || z[q][q]->get(GRB_DoubleAttr_X) < 0.5) {
                continue;
            }
            vector<int> mission;
            for (int p = q; p < n; p++) {
                if (z[p][q] && z[p][q]->get(GRB_DoubleAttr_X) > 0.5) {
                    mission.push_back(order[p]);
                }
            }
            flights.push_back(mission);
        }

        for (const auto &m : flights) {
            sol.weights.push_back(dep.compute_load(m));
            sol.energies.push_back(dep.compute_energy_cost(m));
        }
        sol.total_flights = flights;
        sol.proven_optimal = true;
    } catch (GRBException &e) {
        cout << "Error code = " << e.getErrorCode() << endl;
        cout << e.getMessage() << endl;
    }

    return sol;
}

solution algorithms::e_next_load() {
    vector<vector<int>> flights_energy = dep.split_using_energy(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m:flights_energy){
        vector<vector<int>> bins = dep.next_fit(m);
        for (auto b:bins){
            flights.push_back(b);
        }
    }
    
    vector<int> loads;
    vector<double> costs;
    for (auto m:flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    
    return sol;
}

solution algorithms::load_next_e() {
    vector<vector<int>> flights_load = dep.next_fit(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m:flights_load){
        vector<vector<int>> bins = dep.split_using_energy(m);
        for (auto b:bins){
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m:flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}


solution algorithms::bin_cover() {
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights();
    
    vector<vector<int>> all_flights;
    for (auto m : energy_feasible_flights){
        vector<vector<int>> bins = dep.next_fit(m);
        for (auto b:bins){  
            all_flights.push_back(b);
        }
    }

    vector<int> ids = dep.greedy_set_cover(all_flights, dep.get_all_ids());
    
    vector<vector<int>> flights;
    for (int id: ids){
        flights.push_back(all_flights[id]);
    }
    flights = dep.remove_duplicates(flights);

    vector<int> loads;
    vector<double> costs;
    for (auto m:flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;

    return sol;
}


solution algorithms::bin_cover_mission() {
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights();
    vector<vector<vector<int>>> all_flights;
    vector<vector<int>> flights_set_cover;

    for (auto m : energy_feasible_flights){
        vector<vector<int>> bins = dep.next_fit(m);
        all_flights.push_back(bins);

        set<int> uniqueSet;
        for (auto b:bins){ 
            uniqueSet.insert(b.begin(), b.end());
        }            
        flights_set_cover.push_back(vector<int>(uniqueSet.begin(), uniqueSet.end()));
    }

    vector<int> ids = dep.greedy_set_cover(flights_set_cover, dep.get_all_ids());
    
    vector<vector<int>> final_flights;
    for (int id : ids){
        for (auto bin : all_flights[id]){
            final_flights.push_back(bin);
        }
    }
    final_flights = dep.remove_duplicates(final_flights);
    
    vector<int> loads;
    vector<double> costs;
    for (auto m:final_flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = final_flights;

    return sol;
}

solution algorithms::near_fit() {
    // sort based on x
    vector<double> delivery_locations = dep.get_delivery_points();
    vector<pair<double, int>> delivery_point_id;
    for (int i = 0; i < delivery_locations.size(); i++){
        delivery_point_id.push_back(make_pair(delivery_locations[i], i));
    }

    vector<int> delivery_ids;
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }

    double available_energy = dep.compute_remaining_energy();
    double energy_unit_cost = dep.get_energy_unit_cost();
    vector<int> weights = dep.get_weights();
    int drone_load = dep.get_drone_load();
    vector<vector<int>> flights;

    vector<int> m;
    m.push_back(delivery_ids[0]);
    int used_load = weights[delivery_ids[0]];
    double used_energy = 0;

    for (int i = 1; i < delivery_ids.size(); i++){
        double energy = (delivery_locations[delivery_ids[i]] - delivery_locations[delivery_ids[i-1]]) * energy_unit_cost;

        if ( (energy + used_energy <= available_energy) and (weights[delivery_ids[i]] + used_load <= drone_load) ){
            m.push_back(delivery_ids[i]);
            used_energy += energy;
            used_load += weights[delivery_ids[i]];
        } else {
            flights.push_back(m);
            m.clear();
            m.push_back(delivery_ids[i]);
            used_load = weights[delivery_ids[i]];
            used_energy = 0;
        }
    }
    flights.push_back(m);

    vector<int> loads;
    vector<double> costs;
    for (auto m:flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    
    return sol;
}



///////////////////////////////////////////
//////// there are duplications
solution algorithms::e_next_load_decreasing() {
    vector<vector<int>> flights_energy = dep.split_using_energy(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m:flights_energy){
        // vector<vector<int>> bins = dep.next_fit_decreasing(m);
        vector<vector<int>> bins = dep.first_fit_decreasing(m);
        for (auto b:bins){
            flights.push_back(b);
        }
    }
    
    vector<int> loads;
    vector<double> costs;
    for (auto m:flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    
    return sol;
}

solution algorithms::load_next_e_decreasing() {
    // vector<vector<int>> flights_load = dep.next_fit_decreasing(dep.get_all_ids());
    vector<vector<int>> flights_load = dep.first_fit_decreasing(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m:flights_load){
        vector<vector<int>> bins = dep.split_using_energy(m);
        for (auto b:bins){
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m:flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}


solution algorithms::bin_cover_decreasing() {
    return bin_cover_impl(false, false);
}


solution algorithms::bin_cover_mission_decreasing() {
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights();
    vector<vector<vector<int>>> all_flights;
    vector<vector<int>> flights_set_cover;

    for (auto m : energy_feasible_flights){
        // vector<vector<int>> bins = dep.next_fit_decreasing(m);
        vector<vector<int>> bins = dep.first_fit_decreasing(m);
        all_flights.push_back(bins);

        set<int> uniqueSet;
        for (auto b:bins){ 
            uniqueSet.insert(b.begin(), b.end());
        }            
        flights_set_cover.push_back(vector<int>(uniqueSet.begin(), uniqueSet.end()));
    }

    vector<int> ids = dep.greedy_set_cover(flights_set_cover, dep.get_all_ids());
    
    vector<vector<int>> final_flights;
    for (int id : ids){
        for (auto bin : all_flights[id]){
            final_flights.push_back(bin);
        }
    }
    final_flights = dep.remove_duplicates(final_flights);
    
    vector<int> loads;
    vector<double> costs;
    for (auto m:final_flights){
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }
    
    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = final_flights;

    return sol;
}

// COMP-E-NEXT-LOAD (Algorithm 3 of the paper). with_drop selects E^+ instead of E.
// 1. Split the pylons into energy-feasible missions M_1, ..., M_Delta with NEAR-FIT
//    on the energy only.
// 2. For every pair (M_{2j-1}, M_{2j}), apply NEXT-FIT on the load to M_{2j-1} from left
//    to right and to M_{2j} from right to left. The two last bins contain adjacent
//    pylons; replace them by their union if it is load- and energy-feasible.
// 3. If Delta is odd, apply NEXT-FIT to M_Delta.
solution algorithms::comp_e_next_load_impl(bool with_drop) {
    auto energy = [&](const vector<int> &m) {
        return with_drop ? dep.compute_energy_cost(m) : dep.compute_energy(m);
    };

    vector<vector<int>> energy_missions = with_drop ? dep.split_using_energy_cost(dep.get_all_ids())
                                                    : dep.split_using_energy(dep.get_all_ids());
    const vector<double> &x = dep.get_delivery_points();
    vector<vector<int>> flights;

    for (int p = 0; p < (int)energy_missions.size(); p += 2) {
        vector<vector<int>> bins_left = dep.next_fit(energy_missions[p]);
        vector<vector<int>> bins_right;

        if (p + 1 < (int)energy_missions.size()) {
            vector<int> right_ids = energy_missions[p + 1];
            sort(right_ids.begin(), right_ids.end(), [&](int a, int b) { return x[a] > x[b]; });
            bins_right = dep.next_fit_helper(right_ids);
        }

        if (!bins_left.empty() && !bins_right.empty()) {
            vector<int> merged = bins_left.back();
            merged.insert(merged.end(), bins_right.back().rbegin(), bins_right.back().rend());
            if (dep.compute_load(merged) <= dep.get_drone_load() && energy(merged) <= dep.get_drone_battery()) {
                bins_left.back() = std::move(merged);
                bins_right.pop_back();
            }
        }

        flights.insert(flights.end(), bins_left.begin(), bins_left.end());
        flights.insert(flights.end(), bins_right.begin(), bins_right.end());
    }

    solution sol;
    for (const auto &m: flights) {
        sol.weights.push_back(dep.compute_load(m));
        sol.energies.push_back(energy(m));
    }
    sol.total_flights = flights;
    return sol;
}

solution algorithms::comp_e_next_load() {
    return comp_e_next_load_impl(false);
}

solution algorithms::near_fit_drop() {
    vector<double> delivery_locations = dep.get_delivery_points();
    vector<double> drop_costs = dep.get_drop_costs();
    vector<pair<double, int>> delivery_point_id;
    for (int i = 0; i < (int)delivery_locations.size(); i++) {
        delivery_point_id.push_back({delivery_locations[i], i});
    }
    vector<int> delivery_ids;
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id : delivery_point_id) {
        delivery_ids.push_back(get<1>(del_id));
    }

    double available_energy = dep.compute_remaining_energy();
    double energy_unit_cost = dep.get_energy_unit_cost();
    vector<int> weights = dep.get_weights();
    int drone_load = dep.get_drone_load();
    vector<vector<int>> flights;

    vector<int> m;
    m.push_back(delivery_ids[0]);
    int used_load = weights[delivery_ids[0]];
    double used_energy = drop_costs[delivery_ids[0]];

    for (int i = 1; i < (int)delivery_ids.size(); i++) {
        double span_inc = (delivery_locations[delivery_ids[i]] - delivery_locations[delivery_ids[i - 1]]) * energy_unit_cost;
        double added = span_inc + drop_costs[delivery_ids[i]];

        if (used_energy + added <= available_energy && weights[delivery_ids[i]] + used_load <= drone_load) {
            m.push_back(delivery_ids[i]);
            used_energy += added;
            used_load += weights[delivery_ids[i]];
        } else {
            flights.push_back(m);
            m.clear();
            m.push_back(delivery_ids[i]);
            used_load = weights[delivery_ids[i]];
            used_energy = drop_costs[delivery_ids[i]];
        }
    }
    flights.push_back(m);

    vector<int> loads;
    vector<double> costs;
    for (auto &f : flights) {
        loads.push_back(dep.compute_load(f));
        costs.push_back(dep.compute_energy_cost(f));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::e_next_load_decreasing_drop() {
    vector<vector<int>> flights_energy = dep.split_using_energy_cost(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto &m : flights_energy) {
        vector<vector<int>> bins = dep.first_fit_decreasing(m);
        for (auto &b : bins) {
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto &m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::load_next_e_decreasing_drop() {
    vector<vector<int>> flights_load = dep.first_fit_decreasing(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto &m : flights_load) {
        vector<vector<int>> bins = dep.split_using_energy_cost(m);
        for (auto &b : bins) {
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto &m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::bin_cover_decreasing_drop() {
    return bin_cover_impl(true, false);
}

solution algorithms::comp_e_next_load_drop() {
    return comp_e_next_load_impl(true);
}

// BIN-COVER (Algorithm 4 of the paper). The BPP algorithm is FIRST-FIT-DECREASING, or NEXT-FIT
// (on the pylons sorted by x) if next_fit_bpp is set. with_drop selects E^+ instead of E.
// exact_scp solves the SCP to optimality with Gurobi (warm-started with the greedy cover) instead of greedily.
// 1. Generate every energy-feasible mission of consecutive pylons.
// 2. Split each of them into load-feasible bins; all bins form the candidate family B.
// 3. Select a subfamily of B covering all pylons (Set Cover Problem).
// 4. Keep every pylon only in the first selected mission that contains it.
solution algorithms::bin_cover_impl(bool with_drop, bool exact_scp, bool next_fit_bpp) {
    vector<vector<int>> energy_feasible = with_drop ? dep.compute_energy_feasible_flights_cost()
                                                    : dep.compute_energy_feasible_flights();
    vector<vector<int>> candidates;
    for (const auto &m: energy_feasible) {
        for (auto &b: next_fit_bpp ? dep.next_fit(m) : dep.first_fit_decreasing(m)) {
            candidates.push_back(b);
        }
    }

    vector<int> selected = dep.greedy_set_cover(candidates, dep.get_all_ids());
    bool optimal = false;
    if (exact_scp) {
        set_cover_result exact = exact_set_cover(candidates, dep.get_num_deliveries(), selected, scp_time_limit);
        selected = exact.selected;
        optimal = exact.optimal;
    }

    vector<vector<int>> flights;
    for (int id: selected) {
        flights.push_back(candidates[id]);
    }
    flights = dep.remove_duplicates(flights);

    solution sol;
    for (const auto &m: flights) {
        sol.weights.push_back(dep.compute_load(m));
        sol.energies.push_back(with_drop ? dep.compute_energy_cost(m) : dep.compute_energy(m));
    }
    sol.total_flights = flights;
    sol.proven_optimal = optimal;
    return sol;
}

solution algorithms::bin_cover_opt() {
    return bin_cover_impl(false, true);
}

solution algorithms::bin_cover_opt_next_fit() {
    return bin_cover_impl(false, true, true);
}

solution algorithms::bin_cover_opt_drop() {
    return bin_cover_impl(true, true);
}

// DOP-BIN (Algorithm 6 of the paper) for MDFP-AD.
// 1. Ignoring the load capacity, cover the pylons greedily with s-t paths of the
//    graph G: each iteration takes a path from v_s to v_t of length at most the
//    energy budget that visits the maximum number of uncovered pylons.
// 2. Split every path into load-feasible missions with NEXT-FIT, in order of x.
// The s-t DOP is solved exactly on G (see orienteering.h).
solution algorithms::dop_bin() {
    const vector<double> &x = dep.get_delivery_points();
    const vector<double> &drop = dep.get_drop_costs();

    // Uncovered pylons U, sorted by x.
    vector<int> uncovered = dep.get_all_ids();
    sort(uncovered.begin(), uncovered.end(), [&](int a, int b) { return x[a] < x[b]; });

    vector<vector<int>> paths;
    while (!uncovered.empty()) {
        vector<int> path = solve_st_dop(uncovered, x, drop,
                                        dep.get_energy_unit_cost(), dep.compute_remaining_energy());
        if (path.empty()) {
            cerr << "DOP-BIN: some pylon cannot be served within the energy budget." << endl;
            exit(EXIT_FAILURE);
        }
        paths.push_back(path);

        unordered_set<int> covered(path.begin(), path.end());
        uncovered.erase(remove_if(uncovered.begin(), uncovered.end(),
                                  [&](int id) { return covered.count(id) > 0; }),
                        uncovered.end());
    }

    vector<vector<int>> flights;
    for (const auto &path: paths) {
        for (auto &m: dep.next_fit(path)) {
            flights.push_back(m);
        }
    }

    solution sol;
    for (const auto &m: flights) {
        sol.weights.push_back(dep.compute_load(m));
        sol.energies.push_back(dep.compute_energy_cost(m));
    }
    sol.total_flights = flights;
    return sol;
}
