#include <iostream>
#include <iomanip>
#include <chrono>

#include "io/input.h"
#include "io/output.h"
#include "core/algorithms.h"

using namespace std;
using namespace chrono;

void run_experiment(input&);

int main(int argc, char **argv) {
    // Set global precision for printing
    cout << fixed << setprecision(2);

    input par;

    if (argc > 1) {
        string option = argv[1];

        // Choose the behavior based on the command line argument
        if (option == "--file") {
            if (argc > 2) {
                // Read from config file
                cout << "Reading parameters from file" << endl;
                par.experiment = 1;
                par.exp_name = argv[2];
                par = load_parameters(par);
            } else {
                cerr << "Error: File name not provided." << endl;
                exit(-1);
            }
        } else if (option == "--params") {
            // Read from command line parameters
            par.experiment = 2;
            cout << "Reading command line parameters" << endl;
            read_parameters(par, argc, argv);
        } else {
            cerr << "Unknown option: " << option << endl;
            exit(-1);
        }
    } else {
        par.experiment = 0;
        cout << "Loading default parameters" << endl;
    }

    run_experiment(par);

    return 0;
}

void run_experiment(input &par) {
    if (par.log == 1) {
        print_parameters(par);
    }

    vector<solution> outputs;
    for (int i = 0; i < par.iterations; i++) {
        // Use a different seed per iteration so each run generates a distinct instance.
        input par_iter = par;
        par_iter.seed = par.seed + i;
        // Deployment creation with respect to the input parameters
        deployment dep(par_iter);
        if (par.log == 1) {
            cout << dep << endl;
        }

        // Print iteration number on the same line
        cout << "Iteration: " << (i + 1) << "/" << par.iterations << endl;

        algorithms alg(dep, par.scp_time_limit);

        auto start_time = steady_clock::now();
        solution out = alg.run_experiment(par.algorithm);
        out.running_time = duration<double>(steady_clock::now() - start_time).count();

        // Every mission must respect the energy budget and the load capacity.
        for (size_t m = 0; m < out.total_flights.size(); m++) {
            if (out.energies[m] > par.drone_battery + 1e-6 || out.weights[m] > par.drone_load) {
                cerr << "Error: mission " << m << " uses energy " << out.energies[m] << " and load " << out.weights[m]
                     << " (budget " << par.drone_battery << ", capacity " << par.drone_load << ")" << endl;
                exit(-1);
            }
        }

        if (par.log == 1) {
            cout << endl << out << endl;
        }

        outputs.push_back(out);
    }

    if (par.save == 1) {
        save_output(par, outputs);
    }
}
