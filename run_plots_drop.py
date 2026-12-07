import argparse
import os

from plot_common import METRICS, load_results, plot_grid

# Plots of the algorithms with drop costs, one figure per metric and drop-cost setting.

parser = argparse.ArgumentParser(description='Plot the results of the algorithms with drop costs.')
parser.add_argument('--results-dir', default='results-dam', help='directory of the out_*.csv files')
parser.add_argument('--loads', type=int, nargs='+', default=None,
                    help='loads to plot, one row each (default: every load in the results)')
parser.add_argument('--plots-dir', default=None, help='directory of the plots (default: <results-dir>/plots)')
parser.add_argument('--ad-range', type=float, nargs=2, default=[200, 500], metavar=('MIN', 'MAX'),
                    help='drop-cost range of the arbitrary-drop-cost (MDFP-AD) results (default: 200 500, as in run_exps.py)')
args = parser.parse_args()
plots_dir = args.plots_dir or os.path.join(args.results_dir, 'plots')
os.makedirs(plots_dir, exist_ok=True)

# NF-D, EL-D, CEL-D, LE-D, BC-D, BC-OPT-D, DOP-BIN, OPT-D, in the order of the paper's legend.
# OPT-D is 10, or 13 (same optimum, leftmost-pylon ILP) in the configurations where 10 is too slow.
ALGORITHMS = [15, 16, 19, 17, 18, 21, 20, 10, 13]
# DOP-BIN is presented for arbitrary drop costs (MDFP-AD), so it is plotted only for that setting.
ARBITRARY_ONLY = {20}

# Drop-cost settings, as (min_drop_cost, max_drop_cost); one figure per setting.
DROP_SETTINGS = {
    'cd': (200, 200),  # MDFP-CD: constant drop cost
    'ad': tuple(args.ad_range),  # MDFP-AD: drop costs uniform in [MIN, MAX]
}

df = load_results(args.results_dir)
for setting, (min_drop, max_drop) in DROP_SETTINGS.items():
    setting_df = df[(df['min_drop_cost'] == min_drop) & (df['max_drop_cost'] == max_drop)]
    if setting_df.empty:
        print(f"No results for drop setting {setting}; skipped")
        continue
    loads = args.loads or sorted(setting_df['drone_load'].unique().tolist())
    # Batteries as rows and loads as columns (2x<loads>).
    for metric in METRICS:
        algorithms = [a for a in ALGORITHMS if setting == 'ad' or a not in ARBITRARY_ONLY]
        plot_grid(setting_df, algorithms, metric, loads,
                  os.path.join(plots_dir, f"{metric[2]}_l5_drop_{setting}_2x{len(loads)}.pdf"))
