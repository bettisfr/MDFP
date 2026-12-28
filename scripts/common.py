"""Experiment settings and loading of the results, shared by the scripts."""
from pathlib import Path

import pandas as pd

NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
DRONE_BATTERY_VEC = [2500, 5000]

# Drop-cost settings, as (min_drop_cost, max_drop_cost).
DROP_SETTINGS = {
    'none': (0, 0),     # MDFP-A: no drop costs
    'cd': (200, 200),   # MDFP-CD: every pylon has drop cost 200
    'ad': (200, 500),   # MDFP-AD: drop costs uniform in [200, 500]
}


def load_results(results_dir):
    """All the out_*.csv files of results_dir in one frame."""
    files = sorted(Path(results_dir).glob('out_*.csv'))
    if not files:
        raise SystemExit(f'No out_*.csv files in {results_dir}')
    return pd.concat([pd.read_csv(f) for f in files], ignore_index=True)


def select_setting(df, setting):
    """The rows of df with the given drop-cost setting (a key of DROP_SETTINGS)."""
    low, high = DROP_SETTINGS[setting]
    return df[(df['min_drop_cost'] == low) & (df['max_drop_cost'] == high)]
