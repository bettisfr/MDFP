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

// Drop cost of one pylon: 0 without drop costs, min_drop when the cost is constant,
// and uniform in [min_drop, max_drop) otherwise. g is a generator used only for drop
// costs, so for the same seed the positions and loads do not depend on the drop setting.
double draw_drop_cost(mt19937 &g, double min_drop, double max_drop) {
    if (max_drop <= 0) {
        return 0.0;
    }
    if (min_drop == max_drop) {
        return min_drop;
    }
    return min_drop + numpy(g) * (max_drop - min_drop);
}

deployment::deployment(const input &par) {
    // creating random instance by using par.seed
    const int seed = par.seed;
    // This must be static otherwise during the next iteration "g" will be recreated, while if static it remains alive
    static mt19937 g(seed);
    // Separate stream for the drop costs, so drawing them does not shift the positions and loads.
    static mt19937 g_drop = [seed] {
        seed_seq seq{seed, 1};
        return mt19937(seq);
    }();
    double deliveries_starting_point = par.deliveries_starting_point;
    int error = par.error;
    double range = deliveries_starting_point/error;

    uniform_real_distribution<double> distr(-range, range);

    const int max_len_road = par.max_len_road;
    const int max_load = par.max_weight;

    num_deliveries = par.num_deliveries;
    unit_weight = (max_load == 1);

    height = par.height;
    distance = par.distance;
    energy_unit_cost = par.energy_unit_cost;

    drone_battery = par.drone_battery;
    drone_load = par.drone_load;

    const double min_drop = par.min_drop_cost;
    const double max_drop = par.max_drop_cost;
    if (min_drop < 0 || (max_drop > 0 && min_drop > max_drop)) {
        cerr << "Error: drop costs need 0 <= min_drop_cost <= max_drop_cost." << endl;
        exit(-1);
    }

    for (int i = 1; i <= num_deliveries; i++) {
        int weight = static_cast<int>(numpy(g) * max_load) + 1;

        // double delivery_location = (numpy(g) * max_len_road) + 1;
        double delivery_location = i * deliveries_starting_point + distr(g);

        delivery_points.push_back(delivery_location);
        launches.push_back(delivery_location);
        rendezvouses.push_back(delivery_location);
        weights.push_back(weight);
        drop_costs.push_back(draw_drop_cost(g_drop, min_drop, max_drop));
    }
}

vector<vector<int>> deployment::next_fit_helper(vector<int>delivery_ids){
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

// bin-packing with the load (next-fit)
vector<vector<int>> deployment::next_fit(vector<int>delivery_ids){
    // sort delivery_ids based on x-coordinates of deliveries
    vector<pair<double, int>> delivery_point_id;
    for (auto i: delivery_ids){
        delivery_point_id.push_back(make_pair(delivery_points[i], i));
    }

    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }

    return next_fit_helper(delivery_ids);
}

vector<vector<int>> deployment::next_fit_decreasing(vector<int>delivery_ids){
    // sort in decreasing order of loads
    vector<pair<int, int>> delivery_point_id;
    for (auto i: delivery_ids){
        delivery_point_id.push_back(make_pair(weights[i], i));
    }

    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }

    reverse(delivery_ids.begin(), delivery_ids.end());

    return next_fit_helper(delivery_ids);
}

vector<vector<int>> deployment::first_fit_decreasing(vector<int>delivery_ids){
    // sort in decreasing order of loads
    vector<pair<int, int>> delivery_point_id;
    for (auto i: delivery_ids){
        delivery_point_id.push_back(make_pair(weights[i], i));
    }

    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }
    reverse(delivery_ids.begin(), delivery_ids.end());

    vector<vector<int>> flights;
    vector<int> remaining_loads;

    // place each delivery in the first bin that it fits
    for (int i = 0; i < delivery_ids.size(); i++){
        bool placed = false;

        for (int j = 0; j < flights.size(); j++) {
            if(remaining_loads[j] >= weights[delivery_ids[i]]){
                flights[j].push_back(delivery_ids[i]);
                remaining_loads[j] -= weights[delivery_ids[i]];
                placed = true;
                break;
            }
        }

        if (!placed){
            vector<int> new_flight;
            new_flight.push_back(delivery_ids[i]);
            flights.push_back(new_flight);
            remaining_loads.push_back(drone_load - weights[delivery_ids[i]]);
        }
    }
    
    return flights;
}


// splits the deliveries based on available energy
vector<vector<int>> deployment::split_using_energy(vector<int>delivery_ids){
    // sort delivery_ids based on x-coordinates of deliveries
    vector<pair<double, int>> delivery_point_id;
    for (auto i: delivery_ids){
        delivery_point_id.push_back(make_pair(delivery_points[i], i));
    }

    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id: delivery_point_id){
        delivery_ids.push_back(get<1>(del_id));
    }

    double available_energy = compute_remaining_energy();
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

vector<int> deployment::greedy_set_cover(vector<vector<int>> subsets, vector<int> universe){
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


// The missions selected by a set cover may overlap. Keep every pylon only in the
// first mission (in selection order) that contains it. Removing pylons keeps a
// mission load and energy feasible, and no mission becomes empty because the
// greedy set cover selects a mission only if it covers a new pylon.
vector<vector<int>> deployment::remove_duplicates(const vector<vector<int>> &flights) const {
    vector<bool> served(num_deliveries, false);
    vector<vector<int>> result;
    for (const auto &f : flights) {
        vector<int> m;
        for (int id : f) {
            if (!served[id]) {
                served[id] = true;
                m.push_back(id);
            }
        }
        if (!m.empty()) {
            result.push_back(m);
        }
    }
    return result;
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

    // Every set of consecutive pylons {i,...,j} whose span is energy feasible.
    // The flying energy depends only on the span x_j - x_i, so it is not accumulated.
    for (int i = 0; i < ids.size(); i++){
        vector<int> m;
        m.push_back(ids[i]);
        flights.push_back(m);
        for (int j = i+1; j < ids.size(); j++){
            double span_energy = (delivery_points[ids[j]] - delivery_points[ids[i]]) * energy_unit_cost;
            if (span_energy <= available_energy){
                m.push_back(ids[j]);
                flights.push_back(m);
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

const vector<double> &deployment::get_drop_costs() const {
    return drop_costs;
}

double deployment::compute_energy_cost(const vector<int> &delivery_ids) {
    double total = compute_energy(delivery_ids);
    for (auto id : delivery_ids) {
        total += drop_costs[id];
    }
    return total;
}

vector<vector<int>> deployment::split_using_energy_cost(vector<int> delivery_ids) {
    vector<pair<double, int>> delivery_point_id;
    for (auto i : delivery_ids) {
        delivery_point_id.push_back({delivery_points[i], i});
    }
    delivery_ids.clear();
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id : delivery_point_id) {
        delivery_ids.push_back(get<1>(del_id));
    }

    double available_energy = compute_remaining_energy();
    vector<vector<int>> flights;

    vector<int> m;
    m.push_back(delivery_ids[0]);
    double used_energy = drop_costs[delivery_ids[0]];

    for (int i = 1; i < (int)delivery_ids.size(); i++) {
        double span_inc = (delivery_points[delivery_ids[i]] - delivery_points[delivery_ids[i-1]]) * energy_unit_cost;
        double added = span_inc + drop_costs[delivery_ids[i]];
        if (used_energy + added <= available_energy) {
            m.push_back(delivery_ids[i]);
            used_energy += added;
        } else {
            flights.push_back(m);
            m.clear();
            m.push_back(delivery_ids[i]);
            used_energy = drop_costs[delivery_ids[i]];
        }
    }
    flights.push_back(m);
    return flights;
}

vector<vector<int>> deployment::compute_energy_feasible_flights_cost() {
    vector<pair<double, int>> delivery_point_id;
    for (int i = 0; i < num_deliveries; i++) {
        delivery_point_id.push_back({delivery_points[i], i});
    }
    vector<int> ids;
    sort(delivery_point_id.begin(), delivery_point_id.end());
    for (auto del_id : delivery_point_id) {
        ids.push_back(get<1>(del_id));
    }

    double available_energy = compute_remaining_energy();
    vector<vector<int>> flights;

    for (int i = 0; i < (int)ids.size(); i++) {
        vector<int> m;
        m.push_back(ids[i]);
        flights.push_back(m);
        double cumulative_drop = drop_costs[ids[i]];

        for (int j = i + 1; j < (int)ids.size(); j++) {
            double span = (delivery_points[ids[j]] - delivery_points[ids[i]]) * energy_unit_cost;
            cumulative_drop += drop_costs[ids[j]];
            if (span + cumulative_drop <= available_energy) {
                m.push_back(ids[j]);
                flights.push_back(m);
            } else {
                break;
            }
        }
    }
    return flights;
}
