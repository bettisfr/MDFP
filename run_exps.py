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
# The NEXT-FIT versions 1 (EL), 2 (LE), 3 (BC), and 12 (BC-OPT) are run only on request (--algorithms).
ALGORITHMS = [0, 5, 6, 7, 8, 9, 11, 10, 13, 15, 16, 17, 18, 19, 20, 21]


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
DROP_ALGORITHMS = {10, 13, 15, 16, 17, 18, 19, 20, 21}
DROP_SETTINGS = {'cd': CONSTANT_DROP, 'ad': ARBITRARY_DROP}
# DOP-BIN (id 20) is presented for arbitrary drop costs, so it is run only on that setting.
ARBITRARY_ONLY_ALGORITHMS = {20}

# The ILPs (OPT, id 0, and OPT-D, id 10) are run only up to MAX_N_ILP pylons,
# except for the (algorithm, load, battery) configurations listed in MAX_N_ILP_EXCEPTIONS.
# OPT-D is not run for n = 40 with L = 20 and E = 2500, where a single instance can take about an hour.
ILP_ALGORITHMS = {0, 10}
MAX_N_ILP = 20
MAX_N_ILP_EXCEPTIONS = {(0, 5, 2500): 40, (0, 10, 2500): 40, (0, 20, 2500): 40,
                        (10, 5, 2500): 40, (10, 10, 2500): 40}
# (algorithm, drop setting, load, battery, n or None for every n) configurations that are not run.
# OPT-D with arbitrary drop costs for L = 20 and E = 2500: the first instance with n = 20 was still
# unsolved after more than 37 minutes.
# OPT-D with arbitrary drop costs for n = 40, L = 10, and E = 2500: 17 instances took 2.5 hours, and the
# 18th was still unsolved after more than 30 minutes; n = 20 is still run for this configuration.
SKIPPED_CONFIGS = {(10, 'ad', 20, 2500, None), (10, 'ad', 10, 2500, 40)}
# OPT-D with the leftmost-pylon ILP (id 13; same optimum as 10, much faster) is run only for the
# (drop setting, load, battery, n) configurations with n = 20 where 10 is too slow.
LEFTMOST_OPT_D_CONFIGS = {('ad', 20, 2500, 20)}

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
                    max_n_ilp = MAX_N_ILP_EXCEPTIONS.get((algorithm, drone_load, drone_battery), MAX_N_ILP)
                    if algorithm in ILP_ALGORITHMS and num_deliveries > max_n_ilp:
                        continue

                    for min_drop_cost, max_drop_cost in drop_settings(algorithm):
                        setting = 'ad' if (min_drop_cost, max_drop_cost) == ARBITRARY_DROP else \
                            'cd' if (min_drop_cost, max_drop_cost) == CONSTANT_DROP else 'none'
                        # A configuration is skipped for every n (None) or for one n.
                        if ((algorithm, setting, drone_load, drone_battery, None) in SKIPPED_CONFIGS or
                                (algorithm, setting, drone_load, drone_battery, num_deliveries) in SKIPPED_CONFIGS):
                            continue
                        if algorithm == 13 and (setting, drone_load, drone_battery, num_deliveries) not in LEFTMOST_OPT_D_CONFIGS:
                            continue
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

