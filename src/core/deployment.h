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
    vector<int> weights;
    vector<double> delivery_points;

    // Drone's parameters
    int drone_battery;
    int drone_load;

    double height;
    double distance;
    double energy_unit_cost;
    bool unit_weight;
    vector<double> drop_costs;

public:
    [[nodiscard]] bool is_unit_weight() const;

    explicit deployment(const input &);

    [[nodiscard]] vector<int> greedy_set_cover(vector<vector<int>>, vector<int>);

    [[nodiscard]] vector<vector<int>> remove_duplicates(const vector<vector<int>> &) const;

    [[nodiscard]] vector<vector<int>> next_fit_helper(vector<int>);

    [[nodiscard]] vector<vector<int>> next_fit(vector<int>);

    [[nodiscard]] vector<vector<int>> next_fit_decreasing(vector<int>);

    [[nodiscard]] vector<vector<int>> first_fit_decreasing(vector<int>);

    [[nodiscard]] vector<vector<int>> split_using_energy(vector<int>);
    
    [[nodiscard]] vector<vector<int>> compute_energy_feasible_flights();

    [[nodiscard]] vector<vector<int>> split_using_energy_cost(vector<int>);

    [[nodiscard]] vector<vector<int>> compute_energy_feasible_flights_cost();

    [[nodiscard]] double compute_energy_cost(const vector<int> &);

    [[nodiscard]] vector<int> get_all_ids() const;

    [[nodiscard]] int compute_load(const vector<int>&);

    [[nodiscard]] double compute_energy(const vector<int> &);

    [[nodiscard]] double compute_remaining_energy() const;

    [[nodiscard]] int get_num_deliveries() const;

    [[nodiscard]] double get_height() const;

    [[nodiscard]] double get_distance() const;

    [[nodiscard]] double get_energy_unit_cost() const;

    [[nodiscard]] const vector<double> &get_launches() const;

    [[nodiscard]] const vector<double> &get_rendezvouses() const;

    [[nodiscard]] const vector<int> &get_weights() const;

    [[nodiscard]] const vector<double> &get_delivery_points() const;

    [[nodiscard]] int get_drone_battery() const;

    [[nodiscard]] int get_drone_load() const;

    [[nodiscard]] const vector<double> &get_drop_costs() const;

    friend ostream &operator<<(ostream &os, const deployment &dep) {
        for (int i = 0; i < dep.num_deliveries; i++) {
            os << i << "-> " << dep.delivery_points[i]
                << ", weight=" << dep.weights[i] << endl;
        }

        return os;
    }
};

#endif //DEPLOYMENT_H
