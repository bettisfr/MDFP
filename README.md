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
- algorithms: `0,5,6,7,8,9,11` (no-drop) and `10,15,16,17,18,19,20,21` (drop); the NEXT-FIT versions `1,2,3,12` only with `--algorithms`
- no-drop algorithms run without drop costs; drop algorithms run on both drop settings:
  - constant drop cost (MDFP-CD): `min_drop_cost = max_drop_cost = 200`
  - arbitrary drop costs (MDFP-AD): uniform in `[min_drop_cost, max_drop_cost] = [200, 500]`
- ILPs (`0`, `10`) only for `n <= 40` with `E = 2500`, and for `n <= 20` with `E = 5000`; OPT-D (`10`) only for `n <= 20` with `L = 20, E = 2500` and, with arbitrary drop costs, not at all for `L = 20, E = 2500` and only for `n = 20` with `L = 10, E = 2500` (too slow)

## Drop Costs

Each pylon gets a drop cost drawn from `[min_drop_cost, max_drop_cost]`:

- `max_drop_cost = 0`: no drop cost (MDFP-A)
- `min_drop_cost = max_drop_cost > 0`: constant drop cost (MDFP-CD)
- `min_drop_cost < max_drop_cost`: uniform drop costs (MDFP-AD)

Drop costs are drawn from their own random stream, so for the same seed all three settings have the same pylon positions and loads.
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
- `12` -> `BC-OPT` with NEXT-FIT instead of FIRST-FIT-DECREASING for the BPP

NEXT-FIT versions, for comparisons with the same BPP algorithm as `CEL` (`9`): `1` (`EL`), `2` (`LE`), `3` (`BC`), and `12` (`BC-OPT`).

Drop:

- `10` -> `OPT-D` (ILP drop)
- `15` -> `NF-D`
- `16` -> `EL-D`
- `17` -> `LE-D`
- `18` -> `BC-D`
- `19` -> `CEL-D`
- `20` -> `DOP-BIN` (greedy cover with exact s-t directed orienteering, then NEXT-FIT on the load; run and plotted only with arbitrary drop costs)
- `21` -> `BC-OPT-D` (BIN-COVER with the SCP solved to optimality by Gurobi)
- `13` -> `OPT-D` with an equivalent ILP in which every mission is identified by its leftmost pylon (no drone symmetry, no pair variables); same optimum as `10` on all cells where both were run, and much faster. Used only with `n = 20` where `10` is too slow: arbitrary drop costs with `L = 20, E = 2500` (see `LEFTMOST_OPT_D_CONFIGS` in `run_exps.py`)

`-scp_time_limit` (seconds, default 0 = none) bounds the exact SCP of `11` and `21`; if it is reached, the best cover found is used.
Per-mission statistics in the output CSV. As for the number of missions, every instance gives one value (the average over its missions), and the CSV reports the average and standard deviation over the instances:

- `remaining_load_avg/std`: unused load capacity `L - load(m)`
- `remaining_energy_avg/std`: unused energy `E - energy(m)`, where the energy includes take-off, landing, flight, and drop costs
- `pylons_per_mission_avg/std`: number of pylons served `|m|`

The output CSV also reports `running_time_avg`/`running_time_std` (seconds) and `proven_optimal_runs`, the number of runs in which the ILP (`0`, `10`) or the exact SCP (`11`, `21`) proved optimality.

Note: choose the algorithms to run with `ALGORITHMS` in `run_exps.py`.

## Run Experiments

```bash
python3 run_exps.py --drop-settings cd --output-dir results-dam --skip-existing
```

Options: `--algorithms` (ids, default all), `--drop-settings` (`cd`, `ad`; default both), `--loads` (default `5 10 20`),
`--output-dir` (default `results-dam`), and `--skip-existing` to resume an interrupted grid.
Every `(n, E, L)` configuration has its own seed, shared by all algorithms and drop settings.
Loads are grouped in blocks (`DRONE_LOAD_BLOCKS`); adding a block does not change the seeds of the earlier ones.

## Generate Plots

```bash
python3 run_plots_no_drop.py
python3 run_plots_drop.py
```

Both scripts read the `out_*.csv` files of `--results-dir` (default `results-dam`), write `all.csv` there,
and save the plots in `--plots-dir` (default `<results-dir>/plots`), with one row per battery and one column per load.
`--loads` restricts the rows to some loads (default: every load in the results), e.g. `--loads 5 10`:

- `total_flights_l5_no_drop_<rows>x<cols>.pdf`
- `total_flights_l5_drop_cd_<rows>x<cols>.pdf` (constant drop cost)
- `total_flights_l5_drop_ad_<rows>x<cols>.pdf` (arbitrary drop costs; skipped if there are no results)

## NEXT-FIT Comparison (reply to R2.45)

```bash
python3 run_exps.py --algorithms 1 2 3 12 --output-dir results-nextfit --skip-existing
python3 run_plots_next_fit.py
```

Runs the NEXT-FIT versions of EL, LE, BC, and BC-OPT on the no-drop grid (same seeds as `results-dam`) and plots them
with NF and CEL from `results-dam` in `results-nextfit/plots/total_flights_l5_no_drop_next_fit.pdf`
(`--results-dir`, `--next-fit-dir`, `--loads`, `--output` to change the defaults).

## Generate LaTeX CSV

```bash
python3 run_latex_csv.py
```

This creates per-(algorithm, load, battery, drop setting) CSV files (suffix `_cd` or `_ad` for drop costs) in `--latex-dir`
(default `<results-dir>/latex_csv`), directly from the `out_*.csv` files of `--results-dir` (default `results-dam`).

## Per-Mission Statistics Table

```bash
python3 run_mission_stats.py --n 200
```

Writes `<results-dir>/mission_stats_n<n>.tex`: a LaTeX table with the average remaining payload capacity, remaining energy,
and number of served pylons per mission of NF, EL, CEL, LE, and BC, without drop costs and with the constant drop cost.

## Main Files

- `src/core/algorithms.cpp`: algorithm implementations + dispatcher
- `src/core/set_cover.cpp`: exact Set Cover Problem with Gurobi (used by BC-OPT)
- `src/core/orienteering.cpp`: exact s-t directed orienteering on the MDFP-AD graph (used by DOP-BIN)
- `src/io/input.cpp`: CLI parsing + algorithm labels
- `src/io/output.cpp`: CSV schema/export
- `run_exps.py`: batch experiment driver
- `run_plots_no_drop.py`, `run_plots_drop.py`: plotting scripts (number of drones, remaining capacity, remaining energy, and pylons per mission)
- `plot_common.py`: loading of the results and plot style shared by the plotting scripts
- `run_drop_stats_table.py`: prints the LaTeX table of the per-mission statistics without, with constant, and with arbitrary drop costs (from `results-dam/all.csv`, `--n 200` by default)
- `run_latex_csv.py`: LaTeX CSV conversion
