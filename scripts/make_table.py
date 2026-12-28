"""Print the LaTeX table of the per-mission statistics for MDFP-A, MDFP-CD, and MDFP-AD side by side."""
import argparse

from common import load_results, select_setting

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--results-dir', default='results-dam', help='directory of the results (default: %(default)s)')
parser.add_argument('--n', type=int, default=200, help='number of pylons (default: %(default)s)')
args = parser.parse_args()

# LaTeX macro -> (algorithm id without drop costs or None, algorithm id with drop costs).
ALGORITHMS = {
    r'\algnf': (5, 15), r'\algel': (6, 16), r'\algcel': (9, 19), r'\algle': (7, 17),
    r'\algbc': (8, 18), r'\algbcopt': (11, 21), r'\algdopbin': (None, 20),
}
# Columns of each configuration: header -> drop-cost setting.
SETTINGS = {'A': 'none', 'CD': 'cd', 'AD': 'ad'}
METRICS = [
    ('remaining_load_avg', r'Remaining payload capacity (kg)', '{:.2f}'),
    ('remaining_energy_avg', r'Remaining energy (kJ)', '{:.0f}'),
    ('pylons_per_mission_avg', r'Number of pylons served per mission', '{:.2f}'),
]

df = load_results(args.results_dir)
df = df[df['num_deliveries'] == args.n]
frames = {setting: select_setting(df, setting) for setting in SETTINGS.values()}
configs = [(l, b) for l in sorted(df['drone_load'].unique()) for b in sorted(df['drone_battery'].unique())]


def cell(ids, setting, load, battery, metric, fmt):
    frame = frames[setting]
    algorithm = ids[0] if setting == 'none' else ids[1]
    row = frame[(frame['algorithm'] == algorithm) & (frame['drone_load'] == load) & (frame['drone_battery'] == battery)]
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
print(' & ' + ' & '.join(header for _ in configs for header in SETTINGS) + r' \\')
for metric, label, fmt in METRICS:
    print(r'\midrule')
    print(f'\\multicolumn{{{1 + columns}}}{{@{{}}l}}{{\\textit{{{label}}}}} \\\\')
    for name, ids in ALGORITHMS.items():
        print(name + ' & ' + ' & '.join(cell(ids, s, l, b, metric, fmt) for l, b in configs for s in SETTINGS.values()) + r' \\')
print(r'\bottomrule')
print(r'\end{tabular*}')
