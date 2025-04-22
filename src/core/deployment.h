#ifndef DEPLOYMENT_H
#define DEPLOYMENT_H

#include <iostream>
#include <vector>
#include <random>
#include <numeric>
#include <algorithm>
#include <set>

#include "../io/input.h"

using namespace std;

class deployment {

private:
    // Delivery parameters
    int num_deliveries;
    vector<double> launches;
    vector<double> rendezvouses;
    vector<int> profits;
    vector<int> weights;
    vector<double> delivery_points;

    // Drone's parameters
    int drone_battery;
    int drone_load;

    double height;
    double distance;
    double energy_unit_cost;
    bool unit_weight;
    double energy_per_delivery;

public:
    [[nodiscard]] bool is_unit_weight() const;

    explicit deployment(const input &);

    [[nodiscard]] int get_num_deliveries() const;

    [[nodiscard]] const vector<double> &get_launches() const;

    [[nodiscard]] const vector<double> &get_rendezvouses() const;

    [[nodiscard]] const vector<int> &get_profits() const;

    [[nodiscard]] const vector<int> &get_weights() const;

    [[nodiscard]] const vector<double> &get_delivery_points() const;

    [[nodiscard]] int get_drone_battery() const;

    [[nodiscard]] int get_drone_load() const;

    friend ostream &operator<<(ostream &os, const deployment &dep) {
        for (int i = 0; i < dep.num_deliveries; i++) {
            os << i << "-> " << dep.delivery_points[i]
                 << ": [" << dep.launches[i]
                 << ", " << dep.rendezvouses[i]
                 << "], profit=" << dep.profits[i]
                 << ", weight=" << dep.weights[i] << endl;
        }

        return os;
    }
};

#endif //DEPLOYMENT_H
