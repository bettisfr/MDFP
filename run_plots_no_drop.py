import argparse
import os

from plot_common import METRICS, load_results, plot_grid

# Plots of the algorithms without drop costs (MDFP-A), one figure per metric.

parser = argparse.ArgumentParser(description='Plot the results of the algorithms without drop costs.')
parser.add_argument('--results-dir', default='results-dam', help='directory of the out_*.csv files')
parser.add_argument('--loads', type=int, nargs='+', default=None,
                    help='loads to plot, one row each (default: every load in the results)')
parser.add_argument('--plots-dir', default=None, help='directory of the plots (default: <results-dir>/plots)')
args = parser.parse_args()
plots_dir = args.plots_dir or os.path.join(args.results_dir, 'plots')
os.makedirs(plots_dir, exist_ok=True)

# NF, EL, CEL, LE, BC, BC-OPT, OPT, in the order of the paper's legend.
ALGORITHMS = [5, 6, 9, 7, 8, 11, 0]

df = load_results(args.results_dir)
df = df[df['max_drop_cost'] == 0]
loads = args.loads or sorted(df['drone_load'].unique().tolist())

# Batteries as rows and loads as columns (2x<loads>).
for metric in METRICS:
    plot_grid(df, ALGORITHMS, metric, loads,
              os.path.join(plots_dir, f"{metric[2]}_l5_no_drop_2x{len(loads)}.pdf"))
