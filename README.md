# MDFP: Minimum Drone Flights Problem

C++ implementation, experiment scripts, and results for the **Minimum Drone Flights Problem (MDFP)**: a truck travels along a road parallel to a power line and deploys drones that deliver equipment to the pylons. The goal is to serve all pylons with the minimum number of drone missions, subject to payload and energy budgets.

The code covers three variants with arbitrary package loads:

| Variant | Drop energy cost |
|---|---|
| MDFP-A | none |
| MDFP-CD | the same for every pylon |
| MDFP-AD | different for each pylon |

## Requirements

- CMake 3.23 or later and a C++17 compiler
- [Gurobi](https://www.gurobi.com/) with a valid license, and `GUROBI_HOME` set (the results were obtained with version 12.0.0)
- Python 3 with the packages in `requirements.txt` (`pip install -r requirements.txt`), for the scripts

## Build

```bash
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release -j
```

## Quick Start

Run NEAR-FIT on one random instance with 20 pylons and print the missions:

```bash
./cmake-build-release/drone_mission_optimizer --params -algorithm 5 -num_deliveries 20 \
  -max_weight 5 -drone_load 10 -drone_battery 2500 -energy_unit_cost 200 \
  -height 0.05 -distance 1 -max_len_road 100 -deliveries_starting_point 0.5 -error 10 \
  -iterations 1 -seed 1 -min_drop_cost 0 -max_drop_cost 0 -log 1 -save 0
```

Parameters can also be read from a file in `input/`: `--file test_cost` loads `input/test_cost.cfg`.

## Algorithms

| Algorithm | ID without drop costs | ID with drop costs |
|---|---|---|
| OPT / OPT-D (ILP) | 0 | 10, 13 |
| NEAR-FIT (NF) | 5 | 15 |
| E-NEXT-LOAD (EL) | 6 | 16 |
| COMP-E-NEXT-LOAD (CEL) | 9 | 19 |
| LOAD-NEXT-E (LE) | 7 | 17 |
| BIN-COVER (BC), greedy set cover | 8 | 18 |
| BIN-COVER (BC-OPT), exact set cover | 11 | 21 |
| DOP-BIN | - | 20 |

- IDs 10 and 13 are two equivalent ILP formulations. ID 13 identifies each mission by its leftmost pylon and is much faster; it is used only where ID 10 is too slow.
- EL, LE, BC, and BC-OPT use FIRST-FIT-DECREASING for bin packing. IDs 1, 2, 3, and 12 are the same algorithms with NEXT-FIT, without drop costs.

## Reproducing the Experiments

The results are already included, so the plots and the table can be generated without running the experiments again.

```bash
# All the plots, saved in results-dam/plots and results-nextfit/plots
python3 scripts/make_plots.py

# LaTeX table of the per-mission statistics
python3 scripts/make_table.py
```

`make_plots.py --only` generates only some of the figures: `no-drop`, `cd`, `ad`, or `next-fit`.

To run the experiments again (add `--skip-existing` to resume an interrupted run):

```bash
# Main experiments
python3 scripts/run_experiments.py --output-dir results-dam

# Comparison with NEXT-FIT in all algorithms
python3 scripts/run_experiments.py --algorithms 1 2 3 12 --output-dir results-nextfit
```

All commands are run from the root of the repository.

Each configuration is evaluated on 33 random instances, shared by all algorithms:

| Parameter | Values |
|---|---|
| Number of pylons | 20, 40, ..., 200 |
| Payload capacity (kg) | 5, 10, 20 |
| Energy budget (kJ) | 2500, 5000 |
| Package loads (kg) | uniform integers in 1-5 |
| Constant drop cost (kJ) | 200 |
| Arbitrary drop costs (kJ) | uniform in [200, 500] |

The ILPs are run only on small instances (20 or 40 pylons, depending on the configuration). For the algorithms that use Gurobi, a new run may return a different solution with the same number of missions, so the energy and load statistics can differ slightly.

## Output

Each CSV file reports averages and standard deviations over the instances. File names end with `_cd` or `_ad` for constant and arbitrary drop costs. The main columns are:

- `total_flights`: number of missions
- `remaining_load`, `remaining_energy`: unused payload capacity and energy per mission
- `pylons_per_mission`: pylons served per mission
- `running_time`: running time in seconds
- `proven_optimal_runs`: runs that Gurobi solved to proven optimality

## Repository Structure

- `src/`: C++ source code
- `input/`: example configuration files
- `scripts/`: Python scripts for the experiments, the plots, and the table
- `results-dam/`: results of the main experiments (`all.csv` collects all of them)
- `results-nextfit/`: results of the NEXT-FIT comparison

## Citation

The problem was introduced in:

```bibtex
@inproceedings{bettiPowerline2025,
  author    = {Francesco Betti Sorbelli and Sajjad Ghobadi and Lorenzo Palazzetti and Cristina M. Pinotti},
  title     = {Optimizing the Number of Drones for Aerial Power-Line Maintenance},
  booktitle = {Algorithmics of Wireless Networks (ALGOWIN 2025)},
  series    = {Lecture Notes in Computer Science},
  pages     = {46--60},
  publisher = {Springer},
  year      = {2025},
  doi       = {10.1007/978-3-032-09120-8_4}
}
```

An extended journal version, which includes drop costs and the experiments in this repository, is under review.

## License

Released under the [MIT License](LICENSE).
