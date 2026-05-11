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
- algorithms: `5,6,7,8,9` (no-drop) and `15,16,17,18,19` (drop)
- `max_drop_cost = 0` for no-drop algs, `200` for drop algs

## Algorithm IDs

No-drop:

- `0` -> `OPT` (ILP)
- `5` -> `NF`
- `6` -> `EL`
- `7` -> `LE`
- `8` -> `BC`
- `9` -> `CEL`

Drop:

- `10` -> `OPT-D` (ILP drop)
- `15` -> `NF-D`
- `16` -> `EL-D`
- `17` -> `LE-D`
- `18` -> `BC-D`
- `19` -> `CEL-D`

Note: `run_exps.py` currently runs the heuristic/approximation sets (`5..9` and `15..19`) and does not include `0`/`10` by default.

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
- `plots/total_flights_l5_drop_2x2.pdf`

Both scripts also produce `all.csv` at repo root.

## Generate LaTeX CSV

```bash
python3 run_latex_csv.py
```

This creates per-(algorithm, load, battery) CSV files in `latex_csv/` from `output/all.csv` (fallback: `all.csv`).

## Main Files

- `src/core/algorithms.cpp`: algorithm implementations + dispatcher
- `src/io/input.cpp`: CLI parsing + algorithm labels
- `src/io/output.cpp`: CSV schema/export
- `run_exps.py`: batch experiment driver
- `run_plots_no_drop.py`, `run_plots_drop.py`: plotting scripts
- `run_latex_csv.py`: LaTeX CSV conversion
