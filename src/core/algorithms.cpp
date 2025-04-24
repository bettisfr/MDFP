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

    if (index >= 0 && index <= 4) {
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
    // int N = num_deliveries;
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
    vector<vector<int>> flights_energy = split_using_energy(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m:flights_energy){
        vector<vector<int>> bins = split_using_load(m);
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
    vector<vector<int>> flights_load = split_using_load(dep.get_all_ids());

    vector<vector<int>> flights;
    for (auto m:flights_load){
        vector<vector<int>> bins = split_using_energy(m);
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
        vector<vector<int>> bins = split_using_load(m);
        for (auto b:bins){  
            all_flights.push_back(b);
        }
    }

    vector<int> ids = greedy_set_cover(all_flights, dep.get_all_ids());
    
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
        vector<vector<int>> bins = split_using_load(m);
        all_flights.push_back(bins);

        set<int> uniqueSet;
        for (auto b:bins){ 
            uniqueSet.insert(b.begin(), b.end());
        }            
        flights_set_cover.push_back(vector<int>(uniqueSet.begin(), uniqueSet.end()));
    }

    vector<int> ids = greedy_set_cover(flights_set_cover, dep.get_all_ids());
    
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


//////////////// functions used inside the algorihms
// splits the deliveries based on available energy
vector<vector<int>> algorithms::split_using_energy(vector<int>delivery_ids){
    // sort delivery_ids based on x-coordinates of deliveries
    vector<double> delivery_points = dep.get_delivery_points();

    vector<pair<double, int>> delivery_point_id;
    for (auto i: delivery_ids){
        delivery_point_id.push_back(make_pair(delivery_points[i], i));
    }

    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }

    double available_energy = dep.compute_remaining_energy();
    double energy_unit_cost = dep.get_energy_unit_cost();
    vector<vector<int>> flights;
    
    vector<int> m;
    m.push_back(delivery_ids[0]);
    double used_energy = 0;
    for (int i = 1; i < delivery_ids.size(); i++){
        double energy = (delivery_points[delivery_ids[i]] - delivery_points[delivery_ids[i-1]]) * energy_unit_cost;
        if (energy + used_energy <= available_energy){
            m.push_back(delivery_ids[i]);
            used_energy += energy;
        } else {
            flights.push_back(m);
            m.clear();
            m.push_back(delivery_ids[i]);
            used_energy = 0;
        }
    }
    flights.push_back(m);

    return flights;
}

// bin-packing with the load (next-fit)
vector<vector<int>> algorithms::split_using_load(vector<int>delivery_ids){
     // sort delivery_ids based on x-coordinates of deliveries
    vector<double> delivery_points = dep.get_delivery_points();

    vector<pair<double, int>> delivery_point_id;
    for (auto i: delivery_ids){
        delivery_point_id.push_back(make_pair(delivery_points[i], i));
    }

    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }

    vector<int> weights = dep.get_weights();
    int drone_load = dep.get_drone_load();
    vector<vector<int>> flights;
    
    vector<int> m;
    m.push_back(delivery_ids[0]);
    int used_load = weights[delivery_ids[0]];

    for (int i = 1; i < delivery_ids.size(); i++){
        if (weights[delivery_ids[i]] + used_load <= drone_load){
            m.push_back(delivery_ids[i]);
            used_load += weights[delivery_ids[i]];
        } else {
            flights.push_back(m);
            m.clear();
            m.push_back(delivery_ids[i]);
            used_load = weights[delivery_ids[i]];
        }
    }
    flights.push_back(m);

    return flights;
}

vector<int> algorithms::greedy_set_cover(vector<vector<int>> subsets, vector<int> universe){
    vector<vector<int>> subsets_temp;
    for (auto f:subsets){
        sort(f.begin(), f.end());
        subsets_temp.push_back(f);
    }
    subsets = subsets_temp;
    
    vector<int> covered;
    vector<int> selectedIds;

    while (covered != universe) {
        int bestId = -1;
        int maxCover = 0;

        for (int i = 0; i < subsets.size(); i++) {
            vector<int> temp;
            set_difference(subsets[i].begin(), subsets[i].end(),
                           covered.begin(), covered.end(),
                           inserter(temp, temp.begin()));

            if (temp.size() > maxCover) {
                maxCover = temp.size();
                bestId = i;
            }
        }

        selectedIds.push_back(bestId);
        for (auto u : subsets[bestId]){
            if (find(covered.begin(), covered.end(), u) == covered.end()) {
                covered.push_back(u);
            }
        }
        sort(covered.begin(), covered.end());
    }

    return selectedIds;
}
