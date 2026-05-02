# CEE Project Quick Guide

This repository contains the C++ implementation used for the paper experiments on drone mission minimization with payload/energy constraints, including drop-cost variants.

## 1. Project Layout

- `src/main.cpp`: CLI entrypoint (`--file` / `--params`).
- `src/core/deployment.*`: instance generation + utility methods (energy/load/splitting/set-cover helpers).
- `src/core/algorithms.*`: all algorithms + public dispatcher.
- `src/io/input.*`: parameter parsing + algorithm name mapping for logs.
- `src/io/output.*`: CSV export.
- `input/*.cfg`: config files.
- `output/`: per-run CSV output files.
- `run_exps.py`: batch no-drop experiments.
- `run_exps_drop.py`: batch drop experiments.
- `run_plots.py`: aggregate `output/*.csv` -> `output/all.csv` and generate plots.
- `run_latex_csv.py`: convert `output/all.csv` into per-algorithm CSVs for LaTeX tables.

## 2. Build

```bash
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release -j
```

Binary:

- `cmake-build-release/drone_mission_optimizer`

## 3. Public Algorithm API (client-facing IDs)

Only these IDs are intended for client use (`run_experiment` dispatcher):

### No-drop

- `0` -> `ilp` (OPT)
- `1` -> `near_fit` (NEAR-FIT)
- `2` -> `energy_next_load` (E-NEXT-LOAD)
- `3` -> `comp_e_next_load` (COMP-E-NEXT-LOAD)
- `4` -> `load_next_energy` (LOAD-NEXT-E)
- `5` -> `bin_cover` (BIN-COVER)
- `6` -> `dop_bin` (**stub**)

### Drop

- `10` -> `ilp_drop` (OPT-DROP)
- `11` -> `near_fit_drop` (NEAR-FIT-DROP)
- `12` -> `energy_next_load_drop` (E-NEXT-LOAD-DROP)
- `13` -> `comp_e_next_load_drop` (COMP-E-NEXT-LOAD-DROP)
- `14` -> `load_next_energy_drop` (LOAD-NEXT-E-DROP)
- `15` -> `bin_cover_drop` (BIN-COVER-DROP)
- `16` -> `dop_bin_drop` (**stub**)

All other internal methods exist for legacy/auxiliary purposes and are not exposed by the public dispatcher.

## 4. Run a Single Experiment

Example (no-drop, OPT):

```bash
./cmake-build-release/drone_mission_optimizer --params \
  -exp_name demo_opt \
  -log 1 -save 1 -seed 42 \
  -num_deliveries 20 \
  -drone_battery 2500 \
  -algorithm 0 \
  -max_weight 5 \
  -drone_load 10 \
  -max_len_road 100 \
  -height 0.05 \
  -distance 1 \
  -iterations 1 \
  -energy_unit_cost 200 \
  -deliveries_starting_point 0.5 \
  -error 10 \
  -max_drop_cost 0
```

Drop example:

```bash
./cmake-build-release/drone_mission_optimizer --params ... -algorithm 11 -max_drop_cost 100
```

## 5. Batch Pipelines

No-drop batch:

```bash
python3 run_exps.py
```

Drop batch:

```bash
python3 run_exps_drop.py
```

Aggregate + plots:

```bash
python3 run_plots.py
```

LaTeX CSV generation:

```bash
python3 run_latex_csv.py
```

## 6. CSV Output Conventions

- No-drop runs are saved as:
  - `output/<exp_name>.csv`
- Drop runs are saved as:
  - `output/<exp_name>_drop.csv`

Each CSV row includes:

- experiment parameters (seed, n, load/battery, algorithm, etc.)
- `max_drop_cost` (explicitly indicates drop/no-drop mode)
- aggregated metrics (`total_energy_avg/std`, `total_flights_avg/std`, `total_load_avg/std`)

`run_plots.py` merges all output CSVs into:

- `output/all.csv`

## 7. Important Notes

- `dop_bin` and `dop_bin_drop` are currently stubs (not implemented yet).
- The executable does **not** create `output/` automatically in C++; scripts do. If running manually, create it:
  - `mkdir -p output`
- `run_latex_csv.py` reads `output/all.csv` (with fallback to legacy `all.csv`).

## 8. Where to Edit What

- Add/modify algorithms: `src/core/algorithms.cpp` + declarations in `algorithms.h`.
- Change public ID mapping: `algorithms::run_experiment(...)` switch in `src/core/algorithms.cpp`.
- Change printed algorithm labels: `algorithm_str` map in `src/io/input.cpp`.
- Change CSV schema: `save_output(...)` in `src/io/output.cpp`.

