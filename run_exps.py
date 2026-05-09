import os
import subprocess

# Parameters
BUILD_DIR = "cmake-build-release"
BIN_FILE = "drone_mission_optimizer"

os.makedirs("output", exist_ok=True)

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120]

MAX_WEIGHT_VEC = [5]
DRONE_LOAD_VEC = [10, 20]
DRONE_BATTERY_VEC = [2000, 4000]

# Public, non-stub algorithms
ALGORITHMS_NO_DROP = [1, 2, 3, 4, 5]
ALGORITHMS_DROP = [11, 12, 13, 14, 15]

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
DEFAULT_DROP_COST = 200

# Choose here: "no_drop", "drop", or "both"
RUN_MODE = "both"


def run_batch(algorithms, drop_cost, seed_start=0):
    seed = seed_start
    for num_deliveries in NUM_DELIVERIES_VEC:
        for drone_battery in DRONE_BATTERY_VEC:
            for max_weight in MAX_WEIGHT_VEC:
                for drone_load in DRONE_LOAD_VEC:
                    # The seed MUST be the same for each algorithm!
                    for algorithm in algorithms:
                        # Run exact methods only on small sizes.
                        if algorithm in (0, 7, 10, 17) and num_deliveries > 40:
                            continue

                        exp_name = (
                            f"out_alg{algorithm}_ndel{num_deliveries}"
                            f"_maxw{max_weight}_load{drone_load}_batt{drone_battery}"
                        )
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
                            f"-max_drop_cost {drop_cost} "
                        )

                        print(f"Executing: {cmd}")
                        try:
                            subprocess.run(cmd, shell=True, check=True, text=True)
                        except subprocess.CalledProcessError as e:
                            print(f"Error: Command failed with exit code {e.returncode}")
                            raise SystemExit(1)
                    seed += 1
    return seed


if __name__ == "__main__":
    if RUN_MODE not in {"no_drop", "drop", "both"}:
        raise ValueError("RUN_MODE must be one of: no_drop, drop, both")

    if RUN_MODE == "no_drop":
        run_batch(ALGORITHMS_NO_DROP, drop_cost=0, seed_start=0)
    elif RUN_MODE == "drop":
        run_batch(ALGORITHMS_DROP, drop_cost=DEFAULT_DROP_COST, seed_start=0)
    else:
        # Paired comparison: use the same seed schedule for no-drop and drop.
        run_batch(ALGORITHMS_NO_DROP, drop_cost=0, seed_start=0)
        run_batch(ALGORITHMS_DROP, drop_cost=DEFAULT_DROP_COST, seed_start=0)
