import argparse
import os

import pandas as pd

import plot_common as pc

# Number of missions without drop costs (MDFP-A) when every algorithm uses NEXT-FIT for the BPP:
# NF (5) and CEL (9) as in the paper, and the NEXT-FIT versions of EL (1), LE (2), BC (3), and BC-OPT (12).
# Used in the reply to the reviewers (R2.45) to compare EL and CEL with the same BPP algorithm.

parser = argparse.ArgumentParser(description='Plot the algorithms without drop costs, all with NEXT-FIT.')
parser.add_argument('--results-dir', default='results-dam', help='directory of the out_*.csv files of NF and CEL')
parser.add_argument('--next-fit-dir', default='results-nextfit',
                    help='directory of the out_*.csv files of the NEXT-FIT versions (1, 2, 3, 12)')
parser.add_argument('--loads', type=int, nargs='+', default=[5, 10, 20], help='loads to plot, one column each')
parser.add_argument('--output', default=None,
                    help='output PDF (default: <next-fit-dir>/plots/total_flights_l5_no_drop_next_fit.pdf)')
args = parser.parse_args()


def load(results_dir, algorithms):
    frames = [pd.read_csv(os.path.join(results_dir, f)) for f in sorted(os.listdir(results_dir))
              if f.startswith('out_') and f.endswith('.csv')]
    df = pd.concat(frames, ignore_index=True)
    return df[(df['max_drop_cost'] == 0) & (df['algorithm'].isin(algorithms))]


# Every NEXT-FIT version is drawn with the style (label, color, mark) of its FIRST-FIT-DECREASING counterpart.
for next_fit, ffd in ((1, 6), (2, 7), (3, 8), (12, 11)):
    pc.ALGORITHM_STYLE[next_fit] = pc.ALGORITHM_STYLE[ffd]

df = pd.concat([load(args.results_dir, [5, 9]), load(args.next_fit_dir, [1, 2, 3, 12])], ignore_index=True)
output = args.output or os.path.join(args.next_fit_dir, 'plots', 'total_flights_l5_no_drop_next_fit.pdf')
os.makedirs(os.path.dirname(output) or '.', exist_ok=True)

# NF, EL, CEL, LE, BC, BC-OPT, in the order of the paper's legend; batteries as rows and loads as columns.
pc.plot_grid(df, [5, 1, 9, 2, 3, 12], pc.METRICS[0], args.loads, output)
