import subprocess
import os

# Parameters
BUILD_DIR = 'cmake-build-release'
# BUILD_DIR = 'build'
BIN_FILE = 'drone_mission_optimizer'

os.makedirs('output', exist_ok=True)

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
MAX_WEIGHT_VEC = [5]
DRONE_LOAD_VEC = [5, 10]
DRONE_BATTERY_VEC = [2500, 5000]
# ALGORITHMS = [0, 5, 6, 7, 8, 9]
# ALGORITHMS = [15, 16, 17, 18, 19]
# ALGORITHMS = [5, 6, 7, 8, 9, 15, 16, 17, 18, 19]
# ALGORITHMS = [15, 16, 17, 18, 19, 20]  # drop algorithms, including DOP-BIN (20)
# ALGORITHMS = [8, 11, 18, 21]  # BIN-COVER with greedy (8, 18) and exact (11, 21) SCP
ALGORITHMS = [0, 10]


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
ARBITRARY_DROP = (100, 300)  # MDFP-AD: drop costs uniform in [100, 300], mean 200
# Drop algorithms are run on every setting listed here; the others without drop costs.
DROP_ALGORITHMS = {10, 15, 16, 17, 18, 19, 20, 21}
DROP_SETTINGS = [CONSTANT_DROP, ARBITRARY_DROP]

# The ILPs (ids 0 and 10) are run only up to this number of pylons.
MAX_N_ILP = 40

# Time limit in seconds for the exact SCP of BIN-COVER-OPT (ids 11 and 21).
SCP_TIME_LIMIT = 600


def drop_settings(algorithm):
    return DROP_SETTINGS if algorithm in DROP_ALGORITHMS else [NO_DROP]

# Seed initialization
seed = 0

# Loop through all parameter combinations.
# The seed is the same for every algorithm and drop setting of a configuration,
# so all of them are evaluated on the same instances.
for num_deliveries in NUM_DELIVERIES_VEC:
    for drone_battery in DRONE_BATTERY_VEC:
        for max_weight in MAX_WEIGHT_VEC:
            for drone_load in DRONE_LOAD_VEC:
                for algorithm in ALGORITHMS:
                    if algorithm in (0, 10) and num_deliveries > MAX_N_ILP:
                        continue

                    for min_drop_cost, max_drop_cost in drop_settings(algorithm):
                        # The C++ code appends _cd or _ad to the output file for drop costs.
                        exp_name = f"out_alg{algorithm}_ndel{num_deliveries}_maxw{max_weight}_load{drone_load}_batt{drone_battery}"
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
                        )

                        print(f"Executing: {cmd}")
                        try:
                            subprocess.run(cmd, shell=True, check=True, text=True)
                        except subprocess.CalledProcessError as e:
                            print(f"Error: Command failed with exit code {e.returncode}")
                            exit(1)

                # Increment the seed
                seed += 1
