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
