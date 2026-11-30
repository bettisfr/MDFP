# CEE Project Quick Guide

This repository contains the C++ implementation and experiment scripts for drone mission minimization with load/energy constraints, including drop-cost variants.

## Build

```bash
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release -j
```

Binary:

- `cmake-build-release/drone_mission_optimizer`

## Current Experiment Setup

`run_exps.py` currently runs:

- `n = {20, 40, ..., 200}`
- `max_weight = 5`
- `drone_load = {5, 10}`
- `drone_battery = {2500, 5000}`
- `iterations = 33`
- `energy_unit_cost = 200`
- `max_len_road = 100`
- algorithms: `5,6,7,8,9` (no-drop) and `15,16,17,18,19,20` (drop)
- no-drop algorithms run without drop costs; drop algorithms run on both drop settings:
  - constant drop cost (MDFP-CD): `min_drop_cost = max_drop_cost = 200`
  - arbitrary drop costs (MDFP-AD): uniform in `[min_drop_cost, max_drop_cost] = [100, 300]`
- ILPs (`0`, `10`) only for `n <= 40`

## Drop Costs

Each pylon gets a drop cost drawn from `[min_drop_cost, max_drop_cost]`:

- `max_drop_cost = 0`: no drop cost (MDFP-A)
- `min_drop_cost = max_drop_cost > 0`: constant drop cost (MDFP-CD)
- `min_drop_cost < max_drop_cost`: uniform drop costs (MDFP-AD)

For the same seed, instances without drop costs and with a constant drop cost have the same pylon positions and loads.
Output files end with `.csv`, `_cd.csv`, or `_ad.csv`, respectively.

## Algorithm IDs

No-drop:

- `0` -> `OPT` (ILP)
- `5` -> `NF`
- `6` -> `EL`
- `7` -> `LE`
- `8` -> `BC`
- `9` -> `CEL`
- `11` -> `BC-OPT` (BIN-COVER with the SCP solved to optimality by Gurobi)

Drop:

- `10` -> `OPT-D` (ILP drop)
- `15` -> `NF-D`
- `16` -> `EL-D`
- `17` -> `LE-D`
- `18` -> `BC-D`
- `19` -> `CEL-D`
- `20` -> `DOP-BIN` (greedy cover with exact s-t directed orienteering, then NEXT-FIT on the load)
- `21` -> `BC-OPT-D` (BIN-COVER with the SCP solved to optimality by Gurobi)

`-scp_time_limit` (seconds, default 0 = none) bounds the exact SCP of `11` and `21`; if it is reached, the best cover found is used.
Per-mission statistics in the output CSV (average and standard deviation over all missions of all runs):

- `remaining_load_avg/std`: unused load capacity `L - load(m)`
- `remaining_energy_avg/std`: unused energy `E - energy(m)`, where the energy includes take-off, landing, flight, and drop costs
- `pylons_per_mission_avg/std`: number of pylons served `|m|`

The output CSV also reports `running_time_avg`/`running_time_std` (seconds) and `proven_optimal_runs`, the number of runs in which the ILP (`0`, `10`) or the exact SCP (`11`, `21`) proved optimality.

Note: choose the algorithms to run with `ALGORITHMS` in `run_exps.py`.

## Run Experiments

```bash
python3 run_exps.py
```

Outputs are written in `output/`.

## Generate Plots

No-drop:

```bash
python3 run_plots_no_drop.py
```

Drop:

```bash
python3 run_plots_drop.py
```

Generated PDFs:

- `plots/total_flights_l5_no_drop_2x2.pdf`
- `plots/total_flights_l5_drop_cd_2x2.pdf` (constant drop cost)
- `plots/total_flights_l5_drop_ad_2x2.pdf` (arbitrary drop costs)

Both scripts also produce `all.csv` at repo root.

## Generate LaTeX CSV

```bash
python3 run_latex_csv.py
```

This creates per-(algorithm, load, battery, drop setting) CSV files in `latex_csv/` (suffix `_cd` or `_ad` for drop costs) from `output/all.csv` (fallback: `all.csv`).

## Main Files

- `src/core/algorithms.cpp`: algorithm implementations + dispatcher
- `src/core/set_cover.cpp`: exact Set Cover Problem with Gurobi (used by BC-OPT)
- `src/core/orienteering.cpp`: exact s-t directed orienteering on the MDFP-AD graph (used by DOP-BIN)
- `src/io/input.cpp`: CLI parsing + algorithm labels
- `src/io/output.cpp`: CSV schema/export
- `run_exps.py`: batch experiment driver
- `run_plots_no_drop.py`, `run_plots_drop.py`: plotting scripts
- `run_latex_csv.py`: LaTeX CSV conversion
