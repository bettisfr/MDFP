#include <random>
#include <iostream>
#include <set>
#include "deployment.h"
#include "../util/util.h"

using namespace std;

double numpy(mt19937 &g) {
    int a = static_cast<int>(g() >> 5);
    int b = static_cast<int>(g() >> 6);
    double value = (a * 67108864.0 + b) / 9007199254740992.0;
    return value;
}

deployment::deployment(const input &par) {
    // creating random instance by using par.seed
    const int seed = par.seed;
    // This must be static otherwise during the next iteration "g" will be recreated, while if static it remains alive
    static mt19937 g(seed);

    const int max_len_road = par.max_len_road;
    const int max_load = par.max_weight;

    num_deliveries = par.num_deliveries;
    unit_weight = (max_load == 1);

    height = par.height;
    distance = par.distance;
    energy_unit_cost = par.energy_unit_cost;

    drone_battery = par.drone_battery;
    drone_load = par.drone_load;

    for (int i = 0; i < num_deliveries; i++) {
        int weight = static_cast<int>(numpy(g) * max_load) + 1;

        double delivery_location = (numpy(g) * max_len_road) + 1;

        delivery_points.push_back(delivery_location);
        launches.push_back(delivery_location);
        rendezvouses.push_back(delivery_location);
        weights.push_back(weight);
    }
}


vector<vector<int>> deployment::compute_energy_feasible_flights(){
    // sort deliverixe base on x
    vector<pair<double, int>> delivery_point_id;
    for (int i = 0; i < num_deliveries; i++){
        delivery_point_id.push_back(make_pair(delivery_points[i], i));
    }

    vector<int> ids;
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        ids.push_back(get<1>(del_id));
    }

    double available_energy = compute_remaining_energy();
    vector<vector<int>> flights;

    for (int i = 0; i < ids.size(); i++){
        vector<int> m;
        m.push_back(ids[i]);
        flights.push_back(m);
        double used_energy = 0;
        for (int j = i+1; j < ids.size(); j++){
            double energy = (delivery_points[ids[j]] - delivery_points[ids[i]]) * energy_unit_cost;
            if (energy + used_energy <= available_energy){
                m.push_back(ids[j]);
                flights.push_back(m);
                used_energy += energy;
            } else {
                break;
            }  
        }
    }

    return flights;
}

double deployment::compute_remaining_energy() const {
    return drone_battery - (2 * energy_unit_cost * sqrt(height * height + distance * distance));
}

vector<int> deployment::get_all_ids() const {
    vector<int> ids;
    for (int i = 0; i < num_deliveries; i++){
        ids.push_back(i);
    }
    
    return ids;
}

int deployment::compute_load(const vector<int> &delivery_ids) {
    int load = 0;
    for (auto id: delivery_ids) {
        load += weights[id];
    }

    return load;
}

double deployment::compute_energy(const vector<int> &delivery_ids) {
    vector<double> delivery_locations;
    for (auto i : delivery_ids){
        delivery_locations.push_back(delivery_points[i]);
    }

    sort(delivery_locations.begin(), delivery_locations.end());
    double leftmost = delivery_locations[0];
    double rightmost = delivery_locations[delivery_locations.size()-1];
    double energy_flying = (rightmost - leftmost) * energy_unit_cost; 

    double extra_energy = 2 * energy_unit_cost * sqrt(height * height + distance * distance);

    return energy_flying + extra_energy;
}

int deployment::get_num_deliveries() const {
    return num_deliveries;
}

double deployment::get_height() const {
    return height;
}

double deployment::get_distance() const {
    return distance;
}

double deployment::get_energy_unit_cost() const {
    return energy_unit_cost;
}

const vector<double> &deployment::get_launches() const {
    return launches;
}

const vector<double> &deployment::get_rendezvouses() const {
    return rendezvouses;
}

const vector<int> &deployment::get_weights() const {
    return weights;
}

const vector<double> &deployment::get_delivery_points() const {
    return delivery_points;
}

int deployment::get_drone_battery() const {
    return drone_battery;
}

int deployment::get_drone_load() const {
    return drone_load;
}

bool deployment::is_unit_weight() const {
    return unit_weight;
}
