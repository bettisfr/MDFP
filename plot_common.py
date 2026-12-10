import logging
import os

import matplotlib

matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator
import pandas as pd

# Shared loading and styling of the plots, following the pgfplots figures of the paper
# (groupplots of width 7cm and height 5cm, dotted grid, \texttt legend on one row above the plots,
# Computer Modern fonts, one color and mark per algorithm).

NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
DRONE_BATTERY_VEC = [2500, 5000]

# Categorical colors, one per algorithm, chosen so that every pair of algorithms in a figure is
# distinguishable (validated on all pairs, since all curves share the same axes). Under color-vision
# deficiency some pairs are close (e.g., CEL and EL), so every algorithm also has its own mark.
BLUE, RED, AQUA, YELLOW = '#2a78d6', '#e34948', '#1baf7a', '#eda100'
GREEN, VIOLET, PLUM, BLACK = '#008300', '#4a3aa7', '#9c2f6b', '#000000'

# Algorithm id -> (label, color, matplotlib marker, filled, line style).
# Every drop-cost algorithm has the style of its counterpart without drop costs.
# The marks follow the paper: square, oplus, triangle, o, diamond, and * (filled circle) for OPT;
# BC-OPT and DOP-BIN, which are not in the paper figures, get a pentagon and a cross.
ALGORITHM_STYLE = {
    5: ('NF', BLUE, 's', False, '-'),
    6: ('EL', RED, r'$\oplus$', False, '-'),
    9: ('CEL', AQUA, '^', False, '-'),
    7: ('LE', YELLOW, 'o', False, '-'),
    8: ('BC', GREEN, 'D', False, '-'),
    11: ('BC-OPT', VIOLET, 'p', False, '-'),
    0: ('OPT', BLACK, 'o', True, '--'),
    15: ('NF-D', BLUE, 's', False, '-'),
    16: ('EL-D', RED, r'$\oplus$', False, '-'),
    19: ('CEL-D', AQUA, '^', False, '-'),
    17: ('LE-D', YELLOW, 'o', False, '-'),
    18: ('BC-D', GREEN, 'D', False, '-'),
    21: ('BC-OPT-D', VIOLET, 'p', False, '-'),
    20: ('DOP-BIN', PLUM, 'x', False, '-'),
    10: ('OPT-D', BLACK, 'o', True, '--'),
    # Same optimum as 10, computed with the leftmost-pylon ILP where 10 is too slow.
    13: ('OPT-D', BLACK, 'o', True, '--'),
}

# (average column, std column or None, file label, y-axis label, y-limits, y-ticks).
# Every metric has one value per instance (for the per-mission statistics, the average over the
# missions of the instance); the error bars are the standard deviation over the instances.
METRICS = [
    ('total_flights_avg', 'total_flights_std', 'total_flights', r'\#flights', (-5, 180), list(range(0, 181, 20))),
    ('remaining_load_avg', 'remaining_load_std', 'remaining_load', 'remaining capacity (kg)', None, None),
    ('remaining_energy_avg', 'remaining_energy_std', 'remaining_energy', 'remaining energy (kJ)', None, None),
    ('pylons_per_mission_avg', 'pylons_per_mission_std', 'pylons_per_mission', r'\#pylons per mission', None, None),
]

CM_TO_INCH = 1 / 2.54
# Font sizes, in pt.
TICK_FONT_SIZE = 9
TITLE_FONT_SIZE = 10
AXIS_LABEL_FONT_SIZE = 11
LEGEND_FONT_SIZE = 12
# The legend is on one row; its font is reduced down to this size if needed to fit over the panels.
MIN_LEGEND_FONT_SIZE = 9
# Space above the panels for the legend, in inches.
LEGEND_HEIGHT = 0.42
PANEL_WIDTH = 7 * CM_TO_INCH
PANEL_HEIGHT = 5 * CM_TO_INCH

# fontTools warns about the timestamps of the embedded Computer Modern fonts; the warnings are harmless.
logging.getLogger('fontTools').setLevel(logging.ERROR)

plt.rcParams.update({
    'font.family': 'serif',
    'font.serif': ['cmr10'],
    'mathtext.fontset': 'cm',
    'axes.formatter.use_mathtext': True,
    'axes.unicode_minus': False,
    'axes.linewidth': 0.5,
    'axes.edgecolor': 'black',
    'xtick.labelsize': TICK_FONT_SIZE,
    'ytick.labelsize': TICK_FONT_SIZE,
    'xtick.direction': 'in',
    'ytick.direction': 'in',
    'xtick.top': True,
    'ytick.right': True,
    'xtick.major.width': 0.5,
    'ytick.major.width': 0.5,
    'pdf.fonttype': 42,
})


def load_results(results_dir):
    """All out_*.csv files of results_dir in one frame; also saved as <results_dir>/all.csv."""
    # Only the per-experiment files; the results directory also holds the aggregated all.csv.
    frames = [pd.read_csv(os.path.join(results_dir, f)) for f in sorted(os.listdir(results_dir))
              if f.startswith('out_') and f.endswith('.csv')]
    df = pd.concat(frames, ignore_index=True)
    df.to_csv(os.path.join(results_dir, 'all.csv'))
    return df


def label_text(text):
    """Axis label in bold Computer Modern, as \\bfseries in the paper; '\\#' is printed as '#'."""
    return text.replace(r'\#', '#')


def plot_grid(df, algorithms, metric, loads, filename, loads_as_rows=False):
    """One panel per (load, battery): loads as rows and batteries as columns, or the converse."""
    metric_avg, metric_std, _, y_label, y_lim, y_ticks = metric
    if loads_as_rows:
        cells = [[(load, battery) for battery in DRONE_BATTERY_VEC] for load in loads]
    else:
        cells = [[(load, battery) for load in loads] for battery in DRONE_BATTERY_VEC]
    rows, cols = len(cells), len(cells[0])
    fig, axes = plt.subplots(rows, cols, sharex=True, sharey=True, squeeze=False,
                             figsize=(cols * PANEL_WIDTH + 0.6, rows * PANEL_HEIGHT + 0.6))

    for r in range(rows):
        for c in range(cols):
            load, battery = cells[r][c]
            ax = axes[r, c]
            panel = df[(df['drone_load'] == load) & (df['drone_battery'] == battery)]
            for algorithm in algorithms:
                data = panel[panel['algorithm'] == algorithm].sort_values('num_deliveries')
                if data.empty:
                    continue
                label, color, marker, filled, linestyle = ALGORITHM_STYLE[algorithm]
                ax.errorbar(data['num_deliveries'], data[metric_avg],
                            yerr=data[metric_std] if metric_std else None,
                            label=label, color=color, linestyle=linestyle, linewidth=0.8,
                            marker=marker, markersize=7 if marker.startswith('$') else 5,
                            markerfacecolor=color if filled else 'white', markeredgecolor=color,
                            markeredgewidth=0.8, elinewidth=0.6, capsize=2, capthick=0.6)

            ax.set_title(f'$L = {load},\\;E = {battery}$', fontsize=TITLE_FONT_SIZE, pad=3)
            ax.set_xlim(10, 210)
            ax.set_xticks(NUM_DELIVERIES_VEC)
            if y_lim:
                ax.set_ylim(*y_lim)
            if y_ticks:
                ax.set_yticks(y_ticks)
            else:
                ax.yaxis.set_major_locator(MaxNLocator(nbins=6))
            ax.grid(True, which='major', linestyle=':', linewidth=0.5, color='0.5')
            ax.set_axisbelow(True)
            if r == rows - 1:
                ax.set_xlabel(label_text(r'\#pylons'), fontsize=AXIS_LABEL_FONT_SIZE, fontfamily='cmb10')
            if c == 0:
                ax.set_ylabel(label_text(y_label), fontsize=AXIS_LABEL_FONT_SIZE, fontfamily='cmb10')

    handles, labels = axes[0, 0].get_legend_handles_labels()
    # Lay out the panels first, leaving room at the top for a legend of one row.
    fig.tight_layout(rect=[0, 0, 1, 1 - LEGEND_HEIGHT / fig.get_figheight()], w_pad=0.3, h_pad=0.6)
    # Legend on one row, centered over the panels (not over the whole figure, which also contains the
    # y-axis label), with the largest font size that keeps it within the width of the panels.
    left, right = axes[0, 0].get_position().x0, axes[0, -1].get_position().x1
    for size in range(LEGEND_FONT_SIZE, MIN_LEGEND_FONT_SIZE - 1, -1):
        legend = fig.legend(handles, labels, loc='upper center', ncol=len(handles),
                            bbox_to_anchor=((left + right) / 2, 1 - 0.04 / fig.get_figheight()),
                            bbox_transform=fig.transFigure, frameon=True, fancybox=False,
                            edgecolor='black', framealpha=1, prop={'family': 'cmtt10', 'size': size},
                            markerscale=1.3, handlelength=2.0, columnspacing=1.0, borderpad=0.45)
        fig.canvas.draw()
        legend_width = legend.get_window_extent().width / (fig.dpi * fig.get_figwidth())
        if legend_width <= right - left or size == MIN_LEGEND_FONT_SIZE:
            break
        legend.remove()
    fig.savefig(filename)
    plt.close(fig)
    print(f"Plot saved to {filename}")
