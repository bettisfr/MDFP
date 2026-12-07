#include "input.h"

void print_parameters(const input &par) {
    cout << "Save=" << par.save << endl;
    cout << "Seed=" << par.seed << endl;
    cout << "Experiment name=" << par.exp_name << endl;
    cout << "Output directory=" << par.output_dir << endl;

    map<int, string> experiment_str = {
            {0, "Default parameters"},
            {1, "Loaded parameters from config file"},
            {2, "Read parameters from command line"},
    };

    map<int, string> algorithm_str = {
            {0, "OPT (ILP)"},
            {1, "e_next_load"},
            {2, "load_next_e"},
            {3, "bin_cover"},  
            {4, "bin_cover_mission"},
            {5, "near_fit"},
            {6, "e_next_load_decreasing"},
            {7, "load_next_e_decreasing"},
            {8, "bin_cover_decreasing"},  
            {9, "comp_e_next_load"},
            {10, "ilp_drop"},
            {11, "bin_cover_opt"},
            {12, "bin_cover_opt_next_fit"},
            {13, "ilp_drop_leftmost"},
            {15, "near_fit_drop"},
            {16, "e_next_load_decreasing_drop"},
            {17, "load_next_e_decreasing_drop"},
            {18, "bin_cover_decreasing_drop"},
            {19, "comp_e_next_load_drop"},
            {20, "dop_bin"},
            {21, "bin_cover_opt_drop"}
    };

    cout << "Experiment=" << par.experiment << " (" << experiment_str[par.experiment] << ")" << endl << endl;

    cout << "Number of deliveries=" << par.num_deliveries << endl;
    cout << "Maximum length of the road=" << par.max_len_road << endl;
    // cout << "Maximum length of an interval=" << par.max_interval_len << endl;
    // cout << "Maximum value for a delivery=" << par.max_profit << endl;
    cout << "Maximum weight for a delivery=" << par.max_weight << endl;
    cout << "Drone's energy battery=" << par.drone_battery << endl;
    cout << "Drone's load capacity=" << par.drone_load << endl;
    cout << "Height of the deliveries=" << par.height << endl;
    cout << "Distance from the road=" << par.distance << endl;
    cout << "Energy unit cost per distance=" << par.energy_unit_cost << endl;
    cout << "Starting point of deliveries=" << par.deliveries_starting_point << endl;
    cout << "Error in deliveries locations=" << par.error << endl;
    // cout << "Energy per delivery=" << par.energy_per_delivery << endl;
    cout << "Algorithm=" << algorithm_str[par.algorithm] << endl;
    cout << "Iterations=" << par.iterations << endl;
    cout << "Min drop cost=" << par.min_drop_cost << endl;
    cout << "Max drop cost=" << par.max_drop_cost << endl;
    cout << "SCP time limit=" << par.scp_time_limit << endl;

    cout << endl << endl;
}

void save_parameters(const input &par) {
    string cfg_filename = "input/" + par.exp_name + ".cfg";
    ofstream file_cfg(cfg_filename);

    file_cfg << "log=" << par.log << endl;
    file_cfg << "save=" << par.save << endl;
    // file_cfg << "seed=" << par.seed << par.max_interval_len << endl;
    file_cfg << "num_deliveries=" << par.num_deliveries << endl;
    file_cfg << "max_len_road=" << par.max_len_road << endl;
    // file_cfg << "max_interval_len=" << par.max_interval_len << endl;
    // file_cfg << "max_profit=" << par.max_profit << endl;
    file_cfg << "max_weight=" << par.max_weight << endl;
    file_cfg << "drone_battery=" << par.drone_battery << endl;
    file_cfg << "drone_load=" << par.drone_load << endl;
    file_cfg << "height=" << par.height << endl;
    file_cfg << "distance=" << par.distance << endl;
    file_cfg << "energy_unit_cost=" << par.energy_unit_cost << endl;
    file_cfg << "error=" << par.error << endl;
    file_cfg << "deliveries_starting_point=" << par.deliveries_starting_point << endl;
    // file_cfg << "energy_per_delivery=" << par.energy_per_delivery << endl;
    file_cfg << "algorithm=" << par.algorithm << endl;
    file_cfg << "iterations=" << par.iterations << endl;
    file_cfg << "min_drop_cost=" << par.min_drop_cost << endl;
    file_cfg << "max_drop_cost=" << par.max_drop_cost << endl;
    file_cfg << "scp_time_limit=" << par.scp_time_limit << endl;
    file_cfg << "output_dir=" << par.output_dir << endl;

    file_cfg << endl;

    file_cfg.close();
}

input load_parameters(input &par) {
    string cfg_filename = "input/" + par.exp_name + ".cfg";
    ifstream file_cfg(cfg_filename);

    // Check if the file exists and can be opened
    if (!file_cfg.is_open()) {
        cerr << "Error opening config file: " << cfg_filename << endl;
        exit(-1);
    }

    string line;
    while (getline(file_cfg, line)) {
        stringstream lineStream(line);
        string key;
        string value;

        if (getline(lineStream, key, '=') && lineStream >> value) {
            if (key == "log") {
                par.log = stoi(value);
            } else if (key == "save") {
                par.save = stoi(value);
            } else if (key == "seed") {
                par.seed = stoi(value);
            } else if (key == "num_deliveries") {
                par.num_deliveries = stoi(value);
            } else if (key == "algorithm") {
                par.algorithm = stoi(value);
            } else if (key == "iterations") {
                par.iterations = stoi(value);
            } else if (key == "max_len_road") {
                par.max_len_road = stoi(value);
            } 
            // else if (key == "max_interval_len") {
            //     par.max_interval_len = stod(value);
            // } else if (key == "max_profit") {
            //     par.max_profit = stoi(value);
            // } 
            else if (key == "max_weight") {
                par.max_weight = stoi(value);
            } else if (key == "drone_battery") {
                par.drone_battery = stoi(value);
            } else if (key == "drone_load") {
                par.drone_load = stoi(value);
            } else if (key == "height") {
                par.height = stod(value);
            } else if (key == "distance") {
                par.distance = stod(value);
            } else if (key == "energy_unit_cost") {
                par.energy_unit_cost = stod(value);
            } else if (key == "deliveries_starting_point") {
                par.deliveries_starting_point = stod(value);
            } else if (key == "error") {
                par.error = stod(value);
            } else if (key == "min_drop_cost") {
                par.min_drop_cost = stod(value);
            } else if (key == "max_drop_cost") {
                par.max_drop_cost = stod(value);
            } else if (key == "scp_time_limit") {
                par.scp_time_limit = stod(value);
            } else if (key == "output_dir") {
                par.output_dir = value;
            }

        }
    }

    file_cfg.close();

    return par;
}

input read_parameters(input &par, int argc, char *argv[]) {
    // Iterate through command line arguments
    // Start from 2 to skip program name and --params
    for (int i = 2; i < argc; ++i) {
        string arg = argv[i];

        // Check if the argument is a flag (e.g., starts with '-')
        if (!arg.empty() && arg[0] == '-') {
            // Process the flag or option accordingly
            if (arg == "-exp_name") {
                par.exp_name = argv[i + 1];
            } else if (arg == "-log") {
                par.log = stoi(argv[i + 1]);
            } else if (arg == "-save") {
                par.save = stoi(argv[i + 1]);
            } else if (arg == "-seed") {
                par.seed = stoi(argv[i + 1]);
            } else if (arg == "-num_deliveries") {
                par.num_deliveries = stoi(argv[i + 1]);
            } else if (arg == "-algorithm") {
                par.algorithm = stoi(argv[i + 1]);
            } else if (arg == "-iterations") {
                par.iterations = stoi(argv[i + 1]);
            } else if (arg == "-max_len_road") {
                par.max_len_road = stoi(argv[i + 1]);
            } 
            // else if (arg == "-max_interval_len") {
            //     par.max_interval_len = stoi(argv[i + 1]);
            // } else if (arg == "-max_profit") {
            //     par.max_profit = stoi(argv[i + 1]);
            // } 
            else if (arg == "-max_weight") {
                par.max_weight = stoi(argv[i + 1]);
            } else if (arg == "-drone_battery") {
                par.drone_battery = stoi(argv[i + 1]);
            } else if (arg == "-drone_load") {
                par.drone_load = stoi(argv[i + 1]);
            } else if (arg == "-height") {
                par.height = stod(argv[i + 1]);
            } else if (arg == "-distance") {
                par.distance = stod(argv[i + 1]);
            } else if (arg == "-energy_unit_cost") {
                par.energy_unit_cost = stod(argv[i + 1]);
            } else if (arg == "-deliveries_starting_point") {
                par.deliveries_starting_point =  stod(argv[i + 1]);
            } else if (arg == "-error") {
                par.error = stod(argv[i + 1]);
            } else if (arg == "-min_drop_cost") {
                par.min_drop_cost = stod(argv[i + 1]);
            } else if (arg == "-max_drop_cost") {
                par.max_drop_cost = stod(argv[i + 1]);
            } else if (arg == "-scp_time_limit") {
                par.scp_time_limit = stod(argv[i + 1]);
            } else if (arg == "-output_dir") {
                par.output_dir = argv[i + 1];
            }

            // else if (arg == "-energy_per_delivery") {
            //     par.energy_per_delivery = stod(argv[i + 1]);
            // } 
            else {
                cerr << "Unknown option: " << arg << endl;
            }
        }
    }

    return par;
}
