#include "output.h"
#include "../util/util.h"

void save_output(const input &par, const vector<solution> &results) {
    string suffix = (par.max_drop_cost > 0) ? "_drop.csv" : ".csv";
    string filename = "output/" + par.exp_name + suffix;
    ofstream file(filename, ofstream::out | ofstream::trunc);

    // Initialize averages and standard deviations
    // double total_profit_avg, total_profit_std;
    double total_load_avg, total_load_std;
    double total_energy_avg, total_energy_std;
    double total_flights_avg, total_flights_std;
    // double running_time_avg, running_time_std;

    // Calculate averages and standard deviations
    if (!results.empty()) {
        // vector<double> total_profits;
        vector<int> total_loads;
        vector<double> total_energies;
        vector<int> total_flights;
        vector<double> running_times;

        for (const auto &out: results) {
            // total_profits.push_back(out.total_profit);
            vector<int> loads_temp = out.weights;
            vector<double> energies_temp = out.energies;
            for (auto l : loads_temp){
                total_loads.push_back(l);
            }

            for (auto e : energies_temp){
                total_energies.push_back(e);
            }
            // total_energy.push_back(out.total_energy); /// ?????
            total_flights.push_back(static_cast<int>(out.total_flights.size()));
            // running_times.push_back(out.running_time);
        }

        // tie(total_profit_avg, total_profit_std) = util::calculate_avg_std(total_profits);
        tie(total_load_avg, total_load_std) = util::calculate_avg_std(total_loads);
        tie(total_energy_avg, total_energy_std) = util::calculate_avg_std(total_energies);
        tie(total_flights_avg, total_flights_std) = util::calculate_avg_std(total_flights);
        // tie(running_time_avg, running_time_std) = util::calculate_avg_std(running_times);
    }

    if (file.is_open()) {
        file
                // << "seed,num_deliveries,max_len_road,max_interval_len,max_profit,max_weight,drone_battery,drone_load,height,distance,algorithm,iterations,energy_unit_cost,energy_per_delivery,total_profit_avg,total_profit_std,total_energy_avg,total_energy_std,total_flights_avg,total_flights_std" //,running_time_avg,running_time_std"
                << "seed,num_deliveries,deliveries_starting_point,error,max_len_road,max_weight,drone_battery,drone_load,height,distance,algorithm,iterations,energy_unit_cost,max_drop_cost,total_energy_avg,total_energy_std,total_flights_avg,total_flights_std,total_load_avg,total_load_std"
                << endl;
        file
                // input
                << par.seed << ","
                << par.num_deliveries << ","
                << par.deliveries_starting_point << ","
                << par.error << ","
                << par.max_len_road << ","
                << par.max_weight << ","
                << par.drone_battery << ","
                << par.drone_load << ","
                << par.height << ","
                << par.distance << ","
                << par.algorithm << ","
                << par.iterations << ","
                << par.energy_unit_cost << ","
                << par.max_drop_cost << ","
                // << par.energy_per_delivery << ","
                // output
                // << total_profit_avg << ","
                // << total_profit_std << ","
                << total_energy_avg << ","
                << total_energy_std << ","
                << total_flights_avg << ","
                << total_flights_std << ","
                << total_load_avg << ","
                << total_load_std << endl;
//                << running_time_avg << ","
//                << running_time_std << endl;
        file.close();
        cout << "Output saved to: " << filename << endl;
    } else {
        cerr << "Error: Unable to open file " << filename << endl;
    }
}
