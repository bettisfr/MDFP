import argparse
import subprocess
import os

# Parameters
BUILD_DIR = 'cmake-build-release'
# BUILD_DIR = 'build'
BIN_FILE = 'drone_mission_optimizer'

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
MAX_WEIGHT_VEC = [5]
# Loads in blocks: the first block is the original grid; every block added later gets fresh seeds
# after the previous ones, so adding a block does not change the instances of the earlier ones.
DRONE_LOAD_BLOCKS = [[5, 10], [20]]
DRONE_BATTERY_VEC = [2500, 5000]
# ALGORITHMS = [0, 5, 6, 7, 8, 9]
# ALGORITHMS = [15, 16, 17, 18, 19]
# ALGORITHMS = [5, 6, 7, 8, 9, 15, 16, 17, 18, 19]
# ALGORITHMS = [15, 16, 17, 18, 19, 20]  # drop algorithms, including DOP-BIN (20)
# ALGORITHMS = [8, 11, 18, 21]  # BIN-COVER with greedy (8, 18) and exact (11, 21) SCP
# No-drop algorithms (OPT, NF, EL, LE, BC, CEL, BC-OPT) and drop algorithms
# (OPT-D, NF-D, EL-D, LE-D, BC-D, CEL-D, DOP-BIN, BC-OPT-D).
ALGORITHMS = [0, 5, 6, 7, 8, 9, 11, 10, 15, 16, 17, 18, 19, 20, 21]


# Default parameter values
DEFAULT_LOG = 0
DEFAULT_ITERATIONS = 33
DEFAULT_MAX_LEN_ROAD = 100
DEFAULT_HEIGHT = 0.05
DEFAULT_DISTANCE = 1
DEFAULT_ENERGY_UNIT_COST = 200
DEFAULT_DELIVERIES_STARTING_POINT = 0.5
DEFAULT_ERROR = 10
DEFAULT_SAVE = 1

# Drop-cost settings, as (min_drop_cost, max_drop_cost).
NO_DROP = (0, 0)             # MDFP-A
CONSTANT_DROP = (200, 200)   # MDFP-CD: every pylon has drop cost 200
ARBITRARY_DROP = (200, 500)  # MDFP-AD: drop costs uniform in [200, 500], mean 350
# Drop algorithms are run on every setting listed here; the others without drop costs.
DROP_ALGORITHMS = {10, 15, 16, 17, 18, 19, 20, 21}
DROP_SETTINGS = {'cd': CONSTANT_DROP, 'ad': ARBITRARY_DROP}
# DOP-BIN (id 20) is presented for arbitrary drop costs, so it is run only on that setting.
ARBITRARY_ONLY_ALGORITHMS = {20}

# The ILPs (OPT, id 0, and OPT-D, id 10) are run only up to MAX_N_ILP pylons,
# except for the (load, battery) configurations listed in MAX_N_ILP_EXCEPTIONS.
ILP_ALGORITHMS = {0, 10}
MAX_N_ILP = 20
MAX_N_ILP_EXCEPTIONS = {(5, 2500): 40, (10, 2500): 40, (20, 2500): 40}

# Time limit in seconds for the exact SCP of BIN-COVER-OPT (ids 11 and 21).
SCP_TIME_LIMIT = 600


parser = argparse.ArgumentParser(description='Run the experiment grid.')
parser.add_argument('--algorithms', type=int, nargs='+', default=ALGORITHMS,
                    help='algorithm ids to run (default: all)')
parser.add_argument('--drop-settings', nargs='+', choices=sorted(DROP_SETTINGS), default=sorted(DROP_SETTINGS),
                    help='drop-cost settings for the drop algorithms (default: cd ad)')
parser.add_argument('--output-dir', default='results-dam', help='directory of the output CSV files')
parser.add_argument('--loads', type=int, nargs='+', default=[l for b in DRONE_LOAD_BLOCKS for l in b],
                    help='drone loads to run (default: all)')
parser.add_argument('--skip-existing', action='store_true',
                    help='skip the runs whose output CSV already exists (to resume an interrupted grid)')
args = parser.parse_args()


def drop_settings(algorithm):
    if algorithm not in DROP_ALGORITHMS:
        return [NO_DROP]
    return [DROP_SETTINGS[d] for d in args.drop_settings
            if d == 'ad' or algorithm not in ARBITRARY_ONLY_ALGORITHMS]


def output_suffix(min_drop_cost, max_drop_cost):
    # Same naming as save_output in the C++ code.
    if max_drop_cost == 0:
        return '.csv'
    return '_cd.csv' if min_drop_cost == max_drop_cost else '_ad.csv'


def config_seed(num_deliveries, drone_battery, drone_load):
    # Counter over (n, battery, load) within the block of the load, after the seeds of the earlier blocks.
    # For the first block this is the counter of the original grid.
    base = 0
    for block in DRONE_LOAD_BLOCKS:
        if drone_load in block:
            i_n = NUM_DELIVERIES_VEC.index(num_deliveries)
            i_b = DRONE_BATTERY_VEC.index(drone_battery)
            return base + (i_n * len(DRONE_BATTERY_VEC) + i_b) * len(block) + block.index(drone_load)
        base += len(NUM_DELIVERIES_VEC) * len(DRONE_BATTERY_VEC) * len(block)
    raise ValueError(f"Load {drone_load} is not in DRONE_LOAD_BLOCKS")


os.makedirs(args.output_dir, exist_ok=True)

# Loop through all parameter combinations.
# The seed is the same for every algorithm and drop setting of a configuration,
# so all of them are evaluated on the same instances.
for num_deliveries in NUM_DELIVERIES_VEC:
    for drone_battery in DRONE_BATTERY_VEC:
        for max_weight in MAX_WEIGHT_VEC:
            for drone_load in args.loads:
                seed = config_seed(num_deliveries, drone_battery, drone_load)
                for algorithm in args.algorithms:
                    max_n_ilp = MAX_N_ILP_EXCEPTIONS.get((drone_load, drone_battery), MAX_N_ILP)
                    if algorithm in ILP_ALGORITHMS and num_deliveries > max_n_ilp:
                        continue

                    for min_drop_cost, max_drop_cost in drop_settings(algorithm):
                        # The C++ code appends _cd or _ad to the output file for drop costs.
                        exp_name = f"out_alg{algorithm}_ndel{num_deliveries}_maxw{max_weight}_load{drone_load}_batt{drone_battery}"
                        out_file = os.path.join(args.output_dir, exp_name + output_suffix(min_drop_cost, max_drop_cost))
                        if args.skip_existing and os.path.exists(out_file):
                            continue
                        cmd = (
                            f"./{BUILD_DIR}/{BIN_FILE} --params "
                            f"-exp_name {exp_name} "
                            f"-log {DEFAULT_LOG} "
                            f"-seed {seed} "
                            f"-num_deliveries {num_deliveries} "
                            f"-drone_battery {drone_battery} "
                            f"-algorithm {algorithm} "
                            f"-max_weight {max_weight} "
                            f"-drone_load {drone_load} "
                            f"-max_len_road {DEFAULT_MAX_LEN_ROAD} "
                            f"-height {DEFAULT_HEIGHT} "
                            f"-distance {DEFAULT_DISTANCE} "
                            f"-iterations {DEFAULT_ITERATIONS} "
                            f"-save {DEFAULT_SAVE} "
                            f"-energy_unit_cost {DEFAULT_ENERGY_UNIT_COST} "
                            f"-deliveries_starting_point {DEFAULT_DELIVERIES_STARTING_POINT} "
                            f"-error {DEFAULT_ERROR} "
                            f"-min_drop_cost {min_drop_cost} "
                            f"-max_drop_cost {max_drop_cost} "
                            f"-scp_time_limit {SCP_TIME_LIMIT} "
                            f"-output_dir {args.output_dir} "
                        )

                        print(f"Executing: {cmd}", flush=True)
                        try:
                            subprocess.run(cmd, shell=True, check=True, text=True)
                        except subprocess.CalledProcessError as e:
                            print(f"Error: Command failed with exit code {e.returncode}")
                            exit(1)

