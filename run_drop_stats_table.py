import argparse

import pandas as pd

# LaTeX table of the per-mission statistics (remaining payload capacity, remaining energy, and number
# of served pylons) for one number of pylons, for MDFP-A, MDFP-CD, and MDFP-AD side by side. It replaces
# the drop-cost figures of these metrics in the paper. Printed to the standard output.

parser = argparse.ArgumentParser(description='LaTeX table of the per-mission statistics with and without drop costs.')
parser.add_argument('--csv', default='results-dam/all.csv', help='aggregated results')
parser.add_argument('--n', type=int, default=200, help='number of pylons')
args = parser.parse_args()

# LaTeX macro -> (algorithm id without drop costs or None, algorithm id with drop costs).
ALGORITHMS = {
    r'\algnf': (5, 15), r'\algel': (6, 16), r'\algcel': (9, 19), r'\algle': (7, 17),
    r'\algbc': (8, 18), r'\algbcopt': (11, 21), r'\algdopbin': (None, 20),
}
# Columns of each configuration: (header, min drop cost, max drop cost).
SETTINGS = [('A', 0, 0), ('CD', 200, 200), ('AD', 200, 500)]
METRICS = [
    ('remaining_load_avg', r'Remaining payload capacity (kg)', '{:.2f}'),
    ('remaining_energy_avg', r'Remaining energy (kJ)', '{:.0f}'),
    ('pylons_per_mission_avg', r'Number of pylons served per mission', '{:.2f}'),
]

df = pd.read_csv(args.csv)
df = df[df['num_deliveries'] == args.n]
configs = [(l, b) for l in sorted(df['drone_load'].unique()) for b in sorted(df['drone_battery'].unique())]


def cell(ids, setting, load, battery, metric, fmt):
    _, low, high = setting
    algorithm = ids[0] if high == 0 else ids[1]
    row = df[(df['algorithm'] == algorithm) & (df['drone_load'] == load) & (df['drone_battery'] == battery)
             & (df['min_drop_cost'] == low) & (df['max_drop_cost'] == high)]
    if row.empty:
        return '--'
    assert len(row) == 1
    return fmt.format(row[metric].iloc[0])


k, columns = len(SETTINGS), len(configs) * len(SETTINGS)
# Extra space separates the configurations.
print(r'\begin{tabular*}{\linewidth}{@{\extracolsep{\fill}}l@{\hskip 6pt}' + r'@{\hskip 8pt}'.join(['r' * k] * len(configs)) + '@{}}')
print(r'\toprule')
print(' & ' + ' & '.join(f'\\multicolumn{{{k}}}{{c}}{{$\\loadbudget={l},\\ \\energybudget={b}$}}' for l, b in configs) + r' \\')
print(''.join(f'\\cmidrule(lr){{{2 + i * k}-{1 + (i + 1) * k}}}' for i in range(len(configs))))
print(' & ' + ' & '.join(s[0] for _ in configs for s in SETTINGS) + r' \\')
for metric, label, fmt in METRICS:
    print(r'\midrule')
    print(f'\\multicolumn{{{1 + columns}}}{{@{{}}l}}{{\\textit{{{label}}}}} \\\\')
    for name, ids in ALGORITHMS.items():
        print(name + ' & ' + ' & '.join(cell(ids, s, l, b, metric, fmt) for l, b in configs for s in SETTINGS) + r' \\')
print(r'\bottomrule')
print(r'\end{tabular*}')
