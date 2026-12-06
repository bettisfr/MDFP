#include <filesystem>

#include "output.h"
#include "../util/util.h"

void save_output(const input &par, const vector<solution> &results) {
    // No drop cost, constant drop cost (MDFP-CD), or arbitrary drop costs (MDFP-AD).
    string suffix = ".csv";
    if (par.max_drop_cost > 0) {
        suffix = (par.min_drop_cost == par.max_drop_cost) ? "_cd.csv" : "_ad.csv";
    }
    filesystem::create_directories(par.output_dir);
    string filename = par.output_dir + "/" + par.exp_name + suffix;
    ofstream file(filename, ofstream::out | ofstream::trunc);

    double total_load_avg = 0, total_load_std = 0;
    double total_energy_avg = 0, total_energy_std = 0;
    double total_flights_avg = 0, total_flights_std = 0;
    double running_time_avg = 0, running_time_std = 0;
    int proven_optimal_runs = 0;

    // Per-mission statistics: remaining load capacity L - load(m), remaining energy E - energy(m),
    // and pylons served |m|. As for the number of missions, every run (instance) gives one value,
    // the average over its missions; avg and std are then taken over the runs.
    double remaining_load_avg = 0, remaining_load_std = 0;
    double remaining_energy_avg = 0, remaining_energy_std = 0;
    double pylons_per_mission_avg = 0, pylons_per_mission_std = 0;

    // Over all missions of all runs.
    vector<int> total_loads;
    vector<double> total_energies;
    // One value per run.
    vector<int> total_flights;
    vector<double> running_times;
    vector<double> remaining_loads;
    vector<double> remaining_energies;
    vector<double> pylons_per_mission;

    for (const auto &out: results) {
        double run_remaining_load = 0, run_remaining_energy = 0, run_pylons = 0;
        const size_t missions = out.total_flights.size();
        for (size_t m = 0; m < missions; m++) {
            total_loads.push_back(out.weights[m]);
            total_energies.push_back(out.energies[m]);
            run_remaining_load += par.drone_load - out.weights[m];
            run_remaining_energy += par.drone_battery - out.energies[m];
            run_pylons += static_cast<double>(out.total_flights[m].size());
        }
        if (missions > 0) {
            remaining_loads.push_back(run_remaining_load / missions);
            remaining_energies.push_back(run_remaining_energy / missions);
            pylons_per_mission.push_back(run_pylons / missions);
        }
        total_flights.push_back(static_cast<int>(missions));
        running_times.push_back(out.running_time);
        proven_optimal_runs += out.proven_optimal ? 1 : 0;
    }

    tie(total_load_avg, total_load_std) = util::calculate_avg_std(total_loads);
    tie(total_energy_avg, total_energy_std) = util::calculate_avg_std(total_energies);
    tie(total_flights_avg, total_flights_std) = util::calculate_avg_std(total_flights);
    tie(running_time_avg, running_time_std) = util::calculate_avg_std(running_times);
    tie(remaining_load_avg, remaining_load_std) = util::calculate_avg_std(remaining_loads);
    tie(remaining_energy_avg, remaining_energy_std) = util::calculate_avg_std(remaining_energies);
    tie(pylons_per_mission_avg, pylons_per_mission_std) = util::calculate_avg_std(pylons_per_mission);

    if (file.is_open()) {
        file
                << "seed,num_deliveries,deliveries_starting_point,error,max_len_road,max_weight,drone_battery,drone_load,height,distance,algorithm,iterations,energy_unit_cost,min_drop_cost,max_drop_cost,total_energy_avg,total_energy_std,total_flights_avg,total_flights_std,total_load_avg,total_load_std,running_time_avg,running_time_std,proven_optimal_runs,scp_time_limit,remaining_load_avg,remaining_load_std,remaining_energy_avg,remaining_energy_std,pylons_per_mission_avg,pylons_per_mission_std"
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
                << par.min_drop_cost << ","
                << par.max_drop_cost << ","
                // output
                << total_energy_avg << ","
                << total_energy_std << ","
                << total_flights_avg << ","
                << total_flights_std << ","
                << total_load_avg << ","
                << total_load_std << ","
                << running_time_avg << ","
                << running_time_std << ","
                << proven_optimal_runs << ","
                << par.scp_time_limit << ","
                << remaining_load_avg << ","
                << remaining_load_std << ","
                << remaining_energy_avg << ","
                << remaining_energy_std << ","
                << pylons_per_mission_avg << ","
                << pylons_per_mission_std << endl;
        file.close();
        cout << "Output saved to: " << filename << endl;
    } else {
        cerr << "Error: Unable to open file " << filename << endl;
    }
}
