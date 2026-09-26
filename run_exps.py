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
DEFAULT_MAX_DROP_COST = 200

# Seed initialization
seed = 0

# Loop through all parameter combinations
for num_deliveries in NUM_DELIVERIES_VEC:
    for drone_battery in DRONE_BATTERY_VEC:
        for max_weight in MAX_WEIGHT_VEC:
            for drone_load in DRONE_LOAD_VEC:
                # The seed MUST be the same for each algorithm!

                for algorithm in ALGORITHMS:

                    if algorithm == 0:
                       if num_deliveries > 40:
                           continue

                    max_drop_cost = DEFAULT_MAX_DROP_COST if algorithm >= 10 else 0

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
                        f"-max_drop_cost {max_drop_cost} "
                    )

                    print(f"Executing: {cmd}")
                    try:
                        # Execute the command
                        result = subprocess.run(cmd, shell=True, check=True, text=True)
                        #print(f"Command completed successfully")
                    except subprocess.CalledProcessError as e:
                        print(f"Error: Command failed with exit code {e.returncode}")
                        exit(1)

                # Increment the seed
                seed += 1
