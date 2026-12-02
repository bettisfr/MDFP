import argparse
import glob
import os

import pandas as pd

# LaTeX table of the per-mission statistics (remaining payload capacity, remaining energy, and
# number of served pylons) for one number of pylons, without drop costs and with a constant drop cost.
# Every cell reports the value without drop costs, followed by the value with the constant drop cost.

parser = argparse.ArgumentParser(description='LaTeX table of the per-mission statistics.')
parser.add_argument('--results-dir', default='results-dam', help='directory of the out_*.csv files')
parser.add_argument('--n', type=int, default=200, help='number of pylons')
parser.add_argument('--output', default=None, help='output .tex file (default: <results-dir>/mission_stats_n<n>.tex)')
args = parser.parse_args()

# No-drop algorithm id -> (drop-cost algorithm id, LaTeX macros of the two algorithms)
ALGORITHMS = {
    5: (15, r'\algnf', r'\algnfd'),
    6: (16, r'\algel', r'\algeld'),
    9: (19, r'\algcel', r'\algceld'),
    7: (17, r'\algle', r'\algled'),
    8: (18, r'\algbc', r'\algbcd'),
}
METRICS = [
    ('remaining_load_avg', 'Remaining payload capacity $\\loadbudget-\\loadfunc(\\mission)$ (kg)', '{:.2f}'),
    ('remaining_energy_avg', 'Remaining energy $\\energybudget-\\energyfunccost(\\mission)$ (kJ)', '{:.0f}'),
    ('pylons_per_mission_avg', 'Number of served pylons $|\\mission|$', '{:.2f}'),
]
CONSTANT_DROP = 200

files = [f for f in glob.glob(os.path.join(args.results_dir, 'out_*.csv'))]
df = pd.concat([pd.read_csv(f) for f in files], ignore_index=True)
df = df[df['num_deliveries'] == args.n]
no_drop = df[df['max_drop_cost'] == 0]
constant = df[(df['min_drop_cost'] == CONSTANT_DROP) & (df['max_drop_cost'] == CONSTANT_DROP)]

loads = sorted(df['drone_load'].unique().tolist())
batteries = sorted(df['drone_battery'].unique().tolist())
configs = [(l, b) for l in loads for b in batteries]


def value(frame, algorithm, load, battery, metric):
    row = frame[(frame['algorithm'] == algorithm) & (frame['drone_load'] == load) & (frame['drone_battery'] == battery)]
    if row.empty:
        raise ValueError(f"No result for algorithm {algorithm}, L={load}, E={battery}, n={args.n}")
    return row[metric].iloc[0]


lines = [
    r'\begin{tabular}{l' + 'c' * len(configs) + '}',
    r'\toprule',
    ' & ' + ' & '.join(f'\\multicolumn{{{len(batteries)}}}{{c}}{{$\\loadbudget={l}$}}' for l in loads) + r' \\',
    ''.join(f'\\cmidrule(lr){{{2 + i * len(batteries)}-{1 + (i + 1) * len(batteries)}}}' for i in range(len(loads))),
    'Algorithm & ' + ' & '.join(f'$\\energybudget={b}$' for _, b in configs) + r' \\',
]
for metric, label, fmt in METRICS:
    lines += [r'\midrule', f'\\multicolumn{{{1 + len(configs)}}}{{l}}{{\\textit{{{label}}}}} \\\\']
    for alg, (alg_drop, name, name_drop) in ALGORITHMS.items():
        cells = [fmt.format(value(no_drop, alg, l, b, metric)) + ' / ' + fmt.format(value(constant, alg_drop, l, b, metric))
                 for l, b in configs]
        lines.append(f'{name} / {name_drop} & ' + ' & '.join(cells) + r' \\')
lines += [r'\bottomrule', r'\end{tabular}']

output = args.output or os.path.join(args.results_dir, f'mission_stats_n{args.n}.tex')
with open(output, 'w') as f:
    f.write('\n'.join(lines) + '\n')
print(f"Table saved to {output}")
