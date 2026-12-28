"""Generate the plots: one panel per payload capacity (column) and energy budget (row)."""
import argparse
import logging
from pathlib import Path

import matplotlib

matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator
import pandas as pd

from common import DRONE_BATTERY_VEC, NUM_DELIVERIES_VEC, load_results, select_setting

# Categorical colors, one per algorithm, chosen so that every pair of algorithms in a figure is
# distinguishable (validated on all pairs, since all curves share the same axes). Under color-vision
# deficiency some pairs are close (e.g., CEL and EL), so every algorithm also has its own mark.
BLUE, RED, AQUA, YELLOW = '#2a78d6', '#e34948', '#1baf7a', '#eda100'
GREEN, VIOLET, PLUM, BLACK = '#008300', '#4a3aa7', '#9c2f6b', '#000000'

# Algorithm id -> (label, color, matplotlib marker, filled, line style).
# Every drop-cost algorithm has the style of its counterpart without drop costs.
# Every algorithm has its own mark, hollow except for OPT (filled circle).
ALGORITHM_STYLE = {
    5: ('NF', BLUE, 's', False, '-'),
    6: ('EL', RED, 'v', False, '-'),
    9: ('CEL', AQUA, '^', False, '-'),
    7: ('LE', YELLOW, 'o', False, '-'),
    8: ('BC', GREEN, 'D', False, '-'),
    11: ('BC-OPT', VIOLET, 'p', False, '-'),
    0: ('OPT', BLACK, 'o', True, '--'),
    15: ('NF-D', BLUE, 's', False, '-'),
    16: ('EL-D', RED, 'v', False, '-'),
    19: ('CEL-D', AQUA, '^', False, '-'),
    17: ('LE-D', YELLOW, 'o', False, '-'),
    18: ('BC-D', GREEN, 'D', False, '-'),
    21: ('BC-OPT-D', VIOLET, 'p', False, '-'),
    20: ('DOP-BIN', PLUM, 'x', False, '-'),
    10: ('OPT-D', BLACK, 'o', True, '--'),
    # Same optimum as 10, computed with the leftmost-pylon ILP where 10 is too slow.
    13: ('OPT-D', BLACK, 'o', True, '--'),
}
# The NEXT-FIT versions of EL, LE, BC, and BC-OPT have the style of the FIRST-FIT-DECREASING ones.
for next_fit, first_fit_decreasing in ((1, 6), (2, 7), (3, 8), (12, 11)):
    ALGORITHM_STYLE[next_fit] = ALGORITHM_STYLE[first_fit_decreasing]

# Figure -> algorithms, in the order of the legend.
ALGORITHMS = {
    'no-drop': [5, 6, 9, 7, 8, 11, 0],
    'cd': [15, 16, 19, 17, 18, 21, 10, 13],
    'ad': [15, 16, 19, 17, 18, 21, 20, 10, 13],
    'next-fit': [5, 1, 9, 2, 3, 12],
}

# (average column, std column, file label, y-axis label, y-limits, y-ticks).
# Every metric has one value per instance (for the per-mission statistics, the average over the
# missions of the instance); the error bars are the standard deviation over the instances.
METRICS = [
    ('total_flights_avg', 'total_flights_std', 'total_flights', '#missions', (0, 180), list(range(0, 181, 40))),
    ('remaining_load_avg', 'remaining_load_std', 'remaining_load', 'remaining capacity (kg)', None, None),
    ('remaining_energy_avg', 'remaining_energy_std', 'remaining_energy', 'remaining energy (kJ)', None, None),
    ('pylons_per_mission_avg', 'pylons_per_mission_std', 'pylons_per_mission', '#pylons per mission', None, None),
]

CM_TO_INCH = 1 / 2.54
# Font sizes, in pt.
TICK_FONT_SIZE = 8
TITLE_FONT_SIZE = 9
AXIS_LABEL_FONT_SIZE = 9.5
LEGEND_FONT_SIZE = 9
# The legend is on one row; its font is reduced down to this size if needed to fit over the panels.
MIN_LEGEND_FONT_SIZE = 7
# Space above the panels for the legend, in inches.
LEGEND_HEIGHT = 0.30
# Space on the left and at the bottom for the shared axis labels, in inches.
AXIS_LABEL_SPACE = 0.17
# Neutral grays of the axes and of the grid.
AXIS_COLOR, GRID_COLOR = '0.45', '0.88'
# Opacity of the error bars, so that they do not hide the curves.
ERROR_BAR_ALPHA = 0.45
PANEL_WIDTH = 5.2 * CM_TO_INCH
PANEL_HEIGHT = 4.0 * CM_TO_INCH

# fontTools warns about the timestamps of the embedded Computer Modern fonts; the warnings are harmless.
logging.getLogger('fontTools').setLevel(logging.ERROR)

plt.rcParams.update({
    'font.family': 'serif',
    'font.serif': ['cmr10'],
    'mathtext.fontset': 'cm',
    'axes.formatter.use_mathtext': True,
    'axes.unicode_minus': False,
    'axes.linewidth': 0.5,
    'axes.edgecolor': AXIS_COLOR,
    'axes.spines.top': False,
    'axes.spines.right': False,
    'xtick.color': AXIS_COLOR,
    'ytick.color': AXIS_COLOR,
    'xtick.labelcolor': 'black',
    'ytick.labelcolor': 'black',
    'xtick.labelsize': TICK_FONT_SIZE,
    'ytick.labelsize': TICK_FONT_SIZE,
    'xtick.direction': 'out',
    'ytick.direction': 'out',
    'xtick.major.size': 2.5,
    'ytick.major.size': 0,
    'xtick.major.width': 0.5,
    'ytick.major.width': 0.5,
    'pdf.fonttype': 42,
})


def plot_grid(df, algorithms, metric, loads, filename):
    """One panel per configuration, with the energy budgets as rows and the loads as columns."""
    metric_avg, metric_std, _, y_label, y_lim, y_ticks = metric
    rows, cols = len(DRONE_BATTERY_VEC), len(loads)
    fig, axes = plt.subplots(rows, cols, sharex=True, sharey=True, squeeze=False,
                             figsize=(cols * PANEL_WIDTH + 0.6, rows * PANEL_HEIGHT + 0.6))

    for r in range(rows):
        for c in range(cols):
            load, battery = loads[c], DRONE_BATTERY_VEC[r]
            ax = axes[r, c]
            panel = df[(df['drone_load'] == load) & (df['drone_battery'] == battery)]
            for algorithm in algorithms:
                data = panel[panel['algorithm'] == algorithm].sort_values('num_deliveries')
                if data.empty:
                    continue
                label, color, marker, filled, linestyle = ALGORITHM_STYLE[algorithm]
                line, _, bars = ax.errorbar(
                    data['num_deliveries'], data[metric_avg], yerr=data[metric_std],
                    label=label, color=color, linestyle=linestyle, linewidth=0.8,
                    marker=marker, markersize=3.3, markeredgewidth=0.7, markeredgecolor=color,
                    markerfacecolor=color if filled else 'white',
                    elinewidth=0.6, capsize=0, zorder=4 if filled else 3)
                # The marks close to zero are drawn in full, over the x-axis.
                line.set_clip_on(False)
                for bar in bars:
                    bar.set_alpha(ERROR_BAR_ALPHA)

            ax.set_title(f'$L = {load},\\;E = {battery}$', fontsize=TITLE_FONT_SIZE, pad=3)
            ax.set_xlim(10, 210)
            ax.set_xticks(NUM_DELIVERIES_VEC[1::2])
            if y_lim:
                ax.set_ylim(*y_lim)
            if y_ticks:
                ax.set_yticks(y_ticks)
            else:
                ax.yaxis.set_major_locator(MaxNLocator(nbins=5))
            ax.grid(True, which='major', axis='y', linestyle='-', linewidth=0.5, color=GRID_COLOR)
            ax.set_axisbelow(True)

    # Every y-axis starts at zero (the scale is shared by all the panels).
    axes[0, 0].set_ylim(bottom=0)

    handles, labels = axes[0, 0].get_legend_handles_labels()
    # The legend shows line and mark only, without the error bars.
    handles = [h[0] for h in handles]
    # Lay out the panels first, leaving room at the top for a legend of one row, and at the left and
    # at the bottom for the axis labels.
    width, height = fig.get_figwidth(), fig.get_figheight()
    fig.tight_layout(rect=[AXIS_LABEL_SPACE / width, AXIS_LABEL_SPACE / height, 1, 1 - LEGEND_HEIGHT / height],
                     w_pad=0.7, h_pad=0.6)
    # One label per axis, shared by all the panels and centered over them.
    first, last = axes[0, 0].get_position(), axes[-1, -1].get_position()
    fig.text((first.x0 + last.x1) / 2, 0.05 / height, '#pylons',
             ha='center', va='bottom', fontsize=AXIS_LABEL_FONT_SIZE)
    fig.text(0.05 / width, (first.y1 + last.y0) / 2, y_label,
             ha='left', va='center', rotation=90, fontsize=AXIS_LABEL_FONT_SIZE)
    # Legend on one row, centered over the panels (not over the whole figure, which also contains the
    # y-axis label), with the largest font size that keeps it within the width of the panels.
    left, right = axes[0, 0].get_position().x0, axes[0, -1].get_position().x1
    for size in range(LEGEND_FONT_SIZE, MIN_LEGEND_FONT_SIZE - 1, -1):
        legend = fig.legend(handles, labels, loc='upper center', ncol=len(handles),
                            bbox_to_anchor=((left + right) / 2, 1 - 0.04 / fig.get_figheight()),
                            bbox_transform=fig.transFigure, frameon=False, prop={'family': 'cmtt10', 'size': size},
                            markerscale=1.2, handlelength=1.8, columnspacing=1.1, borderpad=0.1)
        fig.canvas.draw()
        legend_width = legend.get_window_extent().width / (fig.dpi * fig.get_figwidth())
        if legend_width <= right - left or size == MIN_LEGEND_FONT_SIZE:
            break
        legend.remove()
    fig.savefig(filename)
    plt.close(fig)
    print(f'Plot saved to {filename}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--only', nargs='+', choices=list(ALGORITHMS), default=list(ALGORITHMS),
                        help='figures to generate (default: all)')
    parser.add_argument('--loads', type=int, nargs='+', default=None,
                        help='payload capacities to plot, one column each (default: all)')
    parser.add_argument('--results-dir', type=Path, default=Path('results-dam'),
                        help='results of the main experiments (default: %(default)s)')
    parser.add_argument('--next-fit-dir', type=Path, default=Path('results-nextfit'),
                        help='results of the NEXT-FIT comparison (default: %(default)s)')
    parser.add_argument('--plots-dir', type=Path, default=None,
                        help='output directory (default: the plots/ folder of each results directory)')
    args = parser.parse_args()

    results = load_results(args.results_dir)
    results.to_csv(args.results_dir / 'all.csv')  # aggregated results, for convenience
    for figure in args.only:
        if figure == 'next-fit':
            # Number of missions only; NF and CEL come from the main experiments.
            df = select_setting(pd.concat([results, load_results(args.next_fit_dir)], ignore_index=True), 'none')
            plots_dir, metrics = args.plots_dir or args.next_fit_dir / 'plots', METRICS[:1]
        else:
            df = select_setting(results, 'none' if figure == 'no-drop' else figure)
            plots_dir, metrics = args.plots_dir or args.results_dir / 'plots', METRICS
        plots_dir.mkdir(parents=True, exist_ok=True)
        loads = args.loads or sorted(df['drone_load'].unique().tolist())
        suffix = {'no-drop': f'no_drop_2x{len(loads)}', 'cd': f'drop_cd_2x{len(loads)}',
                  'ad': f'drop_ad_2x{len(loads)}', 'next-fit': 'no_drop_next_fit'}[figure]
        for metric in metrics:
            plot_grid(df, ALGORITHMS[figure], metric, loads, plots_dir / f'{metric[2]}_l5_{suffix}.pdf')


if __name__ == '__main__':
    main()
