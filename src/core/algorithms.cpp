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
    switch (algorithm) {
        case 0:  return ilp();                       // OPT
        case 1:  return near_fit();                   // NEAR-FIT
        case 2:  return energy_next_load_decreasing(); // E-NEXT-LOAD (decreasing)
        case 3:  return load_next_energy_decreasing(); // LOAD-NEXT-E (decreasing)
        case 4:  return bin_cover_decreasing();        // BIN-COVER (decreasing)
        case 5:  return bin_cover_mission_decreasing();// BIN-COVER-MISSION (decreasing)
        case 6:  return dop_bin();                   // DOP-BIN (stub)
        case 10: return ilp_drop();                  // OPT-DROP
        case 11: return near_fit_drop();                  // NEAR-FIT-DROP
        case 12: return energy_next_load_decreasing_drop(); // E-NEXT-LOAD-DROP (decreasing)
        case 13: return load_next_energy_decreasing_drop(); // LOAD-NEXT-E-DROP (decreasing)
        case 14: return bin_cover_decreasing_drop();       // BIN-COVER-DROP (decreasing)
        case 15: return bin_cover_mission_decreasing_drop();// BIN-COVER-MISSION-DROP (decreasing)
        case 16: return dop_bin_drop();              // DOP-BIN-DROP (stub)
        default:
            cerr << "Invalid public algorithm index: " << algorithm
                 << ". Allowed: 0..6 and 10..16." << endl;
            return solution{};
    }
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
        vector<GRBVar> y(num_deliveries);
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

        // constr (3)
        GRBLinExpr sum_lr;
        for (int j = 0; j < num_drones; j++){
            sum_lr = 0;
            for (int i = 0; i < num_deliveries; i++){
                sum_lr += x[i][j];
            }
            model.addConstr(sum_lr <= num_deliveries * y[j]);   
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

        vector<vector<int>> flights;
        for (int j = 0; j < num_drones; j++){
            vector<int> m;
            for (int i = 0; i < num_deliveries; i++){
                if (x[i][j].get(GRB_DoubleAttr_X) == 1){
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

    } catch (GRBException &e) {
        cout << "Error code = " << e.getErrorCode() << endl;
        cout << e.getMessage() << endl;
    } catch (...) {
        cout << "Exception during optimization" << endl;
    }

    return sol;
}

solution algorithms::energy_next_load() {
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

solution algorithms::load_next_energy() {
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

        if ((energy + used_energy <= available_energy) && (weights[delivery_ids[i]] + used_load <= drone_load)) {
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
solution algorithms::energy_next_load_decreasing() {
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

solution algorithms::load_next_energy_decreasing() {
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
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights();
    
    vector<vector<int>> all_flights;
    for (auto m : energy_feasible_flights){
        // vector<vector<int>> bins = dep.next_fit_decreasing(m);
        vector<vector<int>> bins = dep.first_fit_decreasing(m);

        for (auto b:bins){  
            all_flights.push_back(b);
        }
    }

    vector<int> ids = dep.greedy_set_cover(all_flights, dep.get_all_ids());
    
    vector<vector<int>> flights;
    for (int id: ids){
        flights.push_back(all_flights[id]);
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


///////////////////////////////////////////
//////// drop cost variants (PROBACOST)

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
        double span_inc = (delivery_locations[delivery_ids[i]] - delivery_locations[delivery_ids[i-1]]) * energy_unit_cost;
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
    for (auto f : flights) {
        loads.push_back(dep.compute_load(f));
        costs.push_back(dep.compute_energy_cost(f));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::energy_next_load_drop() {
    vector<vector<int>> flights_energy = dep.split_using_energy_cost(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m : flights_energy) {
        vector<vector<int>> bins = dep.next_fit(m);
        for (auto b : bins) {
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::load_next_energy_drop() {
    vector<vector<int>> flights_load = dep.next_fit(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m : flights_load) {
        vector<vector<int>> bins = dep.split_using_energy_cost(m);
        for (auto b : bins) {
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::bin_cover_drop() {
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights_cost();

    vector<vector<int>> all_flights;
    for (auto m : energy_feasible_flights) {
        vector<vector<int>> bins = dep.next_fit(m);
        for (auto b : bins) {
            all_flights.push_back(b);
        }
    }

    vector<int> ids = dep.greedy_set_cover(all_flights, dep.get_all_ids());

    vector<vector<int>> flights;
    for (int id : ids) {
        flights.push_back(all_flights[id]);
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::bin_cover_mission_drop() {
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights_cost();
    vector<vector<vector<int>>> all_flights;
    vector<vector<int>> flights_set_cover;

    for (auto m : energy_feasible_flights) {
        vector<vector<int>> bins = dep.next_fit(m);
        all_flights.push_back(bins);

        set<int> uniqueSet;
        for (auto b : bins) {
            uniqueSet.insert(b.begin(), b.end());
        }
        flights_set_cover.push_back(vector<int>(uniqueSet.begin(), uniqueSet.end()));
    }

    vector<int> ids = dep.greedy_set_cover(flights_set_cover, dep.get_all_ids());

    vector<vector<int>> final_flights;
    for (int id : ids) {
        for (auto bin : all_flights[id]) {
            final_flights.push_back(bin);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : final_flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = final_flights;
    return sol;
}

solution algorithms::energy_next_load_decreasing_drop() {
    vector<vector<int>> flights_energy = dep.split_using_energy_cost(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m : flights_energy) {
        vector<vector<int>> bins = dep.first_fit_decreasing(m);
        for (auto b : bins) {
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::load_next_energy_decreasing_drop() {
    vector<vector<int>> flights_load = dep.first_fit_decreasing(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m : flights_load) {
        vector<vector<int>> bins = dep.split_using_energy_cost(m);
        for (auto b : bins) {
            flights.push_back(b);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : flights) {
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
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights_cost();

    vector<vector<int>> all_flights;
    for (auto m : energy_feasible_flights) {
        vector<vector<int>> bins = dep.first_fit_decreasing(m);
        for (auto b : bins) {
            all_flights.push_back(b);
        }
    }

    vector<int> ids = dep.greedy_set_cover(all_flights, dep.get_all_ids());

    vector<vector<int>> flights;
    for (int id : ids) {
        flights.push_back(all_flights[id]);
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::bin_cover_mission_decreasing_drop() {
    vector<vector<int>> energy_feasible_flights = dep.compute_energy_feasible_flights_cost();
    vector<vector<vector<int>>> all_flights;
    vector<vector<int>> flights_set_cover;

    for (auto m : energy_feasible_flights) {
        vector<vector<int>> bins = dep.first_fit_decreasing(m);
        all_flights.push_back(bins);

        set<int> uniqueSet;
        for (auto b : bins) {
            uniqueSet.insert(b.begin(), b.end());
        }
        flights_set_cover.push_back(vector<int>(uniqueSet.begin(), uniqueSet.end()));
    }

    vector<int> ids = dep.greedy_set_cover(flights_set_cover, dep.get_all_ids());

    vector<vector<int>> final_flights;
    for (int id : ids) {
        for (auto bin : all_flights[id]) {
            final_flights.push_back(bin);
        }
    }

    vector<int> loads;
    vector<double> costs;
    for (auto m : final_flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy_cost(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = final_flights;
    return sol;
}

solution algorithms::ilp_drop() {
    vector<double> delivery_points = dep.get_delivery_points();
    vector<int> weights = dep.get_weights();
    vector<double> drop_costs = dep.get_drop_costs();
    int num_deliveries = dep.get_num_deliveries();
    int num_drones = num_deliveries;
    int drone_load = dep.get_drone_load();
    double energy_unit_cost = dep.get_energy_unit_cost();
    double available_energy = dep.compute_remaining_energy();

    // big-M = sum of all drop costs (upper bound on D_j for any drone)
    double D_max = 0;
    for (auto c : drop_costs) D_max += c;

    solution sol;

    try {
        GRBEnv env = GRBEnv(true);
        env.set("OutputFlag", "0");
        int max_threads = static_cast<int>(thread::hardware_concurrency());
        env.set(GRB_IntParam_Threads, max_threads);
        env.start();
        GRBModel model = GRBModel(env);
        model.set(GRB_IntParam_OutputFlag, 0);

        // y[j]: drone j used
        vector<GRBVar> y(num_drones);
        for (int j = 0; j < num_drones; j++) {
            y[j] = model.addVar(0.0, 1.0, 1.0, GRB_BINARY);
        }

        // x[i][j]: pylon i assigned to drone j
        vector<vector<GRBVar>> x(num_deliveries, vector<GRBVar>(num_drones));
        for (int i = 0; i < num_deliveries; i++) {
            for (int j = 0; j < num_drones; j++) {
                x[i][j] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
            }
        }

        // h[j][i][k]: linearization of x[i][j] * x[k][j]
        vector<vector<vector<GRBVar>>> h(num_drones,
            vector<vector<GRBVar>>(num_deliveries, vector<GRBVar>(num_deliveries)));
        for (int j = 0; j < num_drones; j++) {
            for (int i = 0; i < num_deliveries; i++) {
                for (int k = 0; k < num_deliveries; k++) {
                    h[j][i][k] = model.addVar(0.0, 1.0, 0.0, GRB_BINARY);
                }
            }
        }

        model.update();

        // each pylon assigned to exactly one drone
        for (int i = 0; i < num_deliveries; i++) {
            GRBLinExpr sum = 0;
            for (int j = 0; j < num_drones; j++) sum += x[i][j];
            model.addConstr(sum == 1);
        }

        // drone used only if it has assignments
        for (int j = 0; j < num_drones; j++) {
            GRBLinExpr sum = 0;
            for (int i = 0; i < num_deliveries; i++) sum += x[i][j];
            model.addConstr(sum <= num_deliveries * y[j]);
        }

        // load capacity
        for (int j = 0; j < num_drones; j++) {
            GRBLinExpr sum = 0;
            for (int i = 0; i < num_deliveries; i++) sum += weights[i] * x[i][j];
            model.addConstr(sum <= drone_load * y[j]);
        }

        // h[j][i][k] = x[i][j] * x[k][j]
        for (int j = 0; j < num_drones; j++) {
            for (int i = 0; i < num_deliveries; i++) {
                for (int k = 0; k < num_deliveries; k++) {
                    model.addConstr(h[j][i][k] <= x[i][j]);
                    model.addConstr(h[j][i][k] <= x[k][j]);
                    model.addConstr(x[i][j] + x[k][j] - 1 <= h[j][i][k]);
                }
            }
        }

        // energy constraint with drop costs (big-M formulation):
        // when h[j][i][k]=1 (both i,k assigned to j): span(i,k) + D_j <= available
        // when h[j][i][k]=0: constraint inactive via D_max slack
        // combined: (span + D_max)*h[j][i][k] + D_j <= available + D_max
        for (int j = 0; j < num_drones; j++) {
            GRBLinExpr D_j = 0;
            for (int l = 0; l < num_deliveries; l++) D_j += drop_costs[l] * x[l][j];
            for (int i = 0; i < num_deliveries; i++) {
                for (int k = 0; k < num_deliveries; k++) {
                    double span = energy_unit_cost * abs(delivery_points[i] - delivery_points[k]);
                    model.addConstr((span + D_max) * h[j][i][k] + D_j <= available_energy + D_max);
                }
            }
        }

        GRBLinExpr obj = 0;
        for (int j = 0; j < num_drones; j++) obj += y[j];
        model.update();
        model.setObjective(obj, GRB_MINIMIZE);
        model.optimize();

        if (model.get(GRB_IntAttr_Status) != GRB_OPTIMAL) {
            cerr << "ILP cost: no optimal solution, status=" << model.get(GRB_IntAttr_Status) << endl;
            return sol;
        }

        vector<vector<int>> flights;
        for (int j = 0; j < num_drones; j++) {
            vector<int> m;
            for (int i = 0; i < num_deliveries; i++) {
                if (x[i][j].get(GRB_DoubleAttr_X) > 0.5) m.push_back(i);
            }
            if (!m.empty()) flights.push_back(m);
        }

        vector<int> loads;
        vector<double> costs;
        for (auto m : flights) {
            loads.push_back(dep.compute_load(m));
            costs.push_back(dep.compute_energy_cost(m));
        }

        sol.energies = costs;
        sol.weights = loads;
        sol.total_flights = flights;

    } catch (GRBException &e) {
        cout << "Error code = " << e.getErrorCode() << endl;
        cout << e.getMessage() << endl;
    } catch (...) {
        cout << "Exception during optimization" << endl;
    }

    return sol;
}

solution algorithms::comp_e_next_load() {
    vector<vector<int>> energy_missions = dep.split_using_energy(dep.get_all_ids());
    vector<vector<int>> flights;
    vector<double> delivery_locations = dep.get_delivery_points();
    int drone_load = dep.get_drone_load();

    for (int p = 0; p < (int)energy_missions.size(); p += 2) {
        vector<vector<int>> bins_left = dep.next_fit(energy_missions[p]);
        vector<vector<int>> bins_right;

        if (p + 1 < (int)energy_missions.size()) {
            vector<int> right_ids = energy_missions[p + 1];
            sort(right_ids.begin(), right_ids.end(), [&](int a, int b) {
                return delivery_locations[a] > delivery_locations[b];
            });
            bins_right = dep.next_fit_helper(right_ids);
        }

        vector<int> tail_merge;
        if (!bins_left.empty() && dep.compute_load(bins_left.back()) < drone_load) {
            tail_merge = bins_left.back();
            bins_left.pop_back();
        }
        if (!bins_right.empty() && dep.compute_load(bins_right.back()) < drone_load) {
            tail_merge.insert(tail_merge.end(), bins_right.back().begin(), bins_right.back().end());
            bins_right.pop_back();
        }

        vector<vector<int>> merged_bins;
        if (!tail_merge.empty()) {
            vector<vector<int>> merged_energy = dep.split_using_energy(tail_merge);
            for (auto &m : merged_energy) {
                vector<vector<int>> b = dep.next_fit(m);
                merged_bins.insert(merged_bins.end(), b.begin(), b.end());
            }
        }

        flights.insert(flights.end(), bins_left.begin(), bins_left.end());
        flights.insert(flights.end(), bins_right.begin(), bins_right.end());
        flights.insert(flights.end(), merged_bins.begin(), merged_bins.end());
    }

    vector<int> loads;
    vector<double> costs;
    for (auto &m : flights) {
        loads.push_back(dep.compute_load(m));
        costs.push_back(dep.compute_energy(m));
    }

    solution sol;
    sol.energies = costs;
    sol.weights = loads;
    sol.total_flights = flights;
    return sol;
}

solution algorithms::comp_e_next_load_drop() {
    vector<vector<int>> energy_missions = dep.split_using_energy_cost(dep.get_all_ids());
    vector<vector<int>> flights;
    vector<double> delivery_locations = dep.get_delivery_points();
    int drone_load = dep.get_drone_load();

    for (int p = 0; p < (int)energy_missions.size(); p += 2) {
        vector<vector<int>> bins_left = dep.next_fit(energy_missions[p]);
        vector<vector<int>> bins_right;

        if (p + 1 < (int)energy_missions.size()) {
            vector<int> right_ids = energy_missions[p + 1];
            sort(right_ids.begin(), right_ids.end(), [&](int a, int b) {
                return delivery_locations[a] > delivery_locations[b];
            });
            bins_right = dep.next_fit_helper(right_ids);
        }

        vector<int> tail_merge;
        if (!bins_left.empty() && dep.compute_load(bins_left.back()) < drone_load) {
            tail_merge = bins_left.back();
            bins_left.pop_back();
        }
        if (!bins_right.empty() && dep.compute_load(bins_right.back()) < drone_load) {
            tail_merge.insert(tail_merge.end(), bins_right.back().begin(), bins_right.back().end());
            bins_right.pop_back();
        }

        vector<vector<int>> merged_bins;
        if (!tail_merge.empty()) {
            vector<vector<int>> merged_energy = dep.split_using_energy_cost(tail_merge);
            for (auto &m : merged_energy) {
                vector<vector<int>> b = dep.next_fit(m);
                merged_bins.insert(merged_bins.end(), b.begin(), b.end());
            }
        }

        flights.insert(flights.end(), bins_left.begin(), bins_left.end());
        flights.insert(flights.end(), bins_right.begin(), bins_right.end());
        flights.insert(flights.end(), merged_bins.begin(), merged_bins.end());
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

solution algorithms::dop_bin() {
    cerr << "dop_bin stub: not implemented yet." << endl;
    return solution{};
}

solution algorithms::dop_bin_drop() {
    cerr << "dop_bin_drop stub: not implemented yet." << endl;
    return solution{};
}
