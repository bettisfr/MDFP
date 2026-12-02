import argparse
import os
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

parser = argparse.ArgumentParser(description='Plot the number of drones of every algorithm.')
parser.add_argument('--results-dir', default='results-dam', help='directory of the out_*.csv files')
parser.add_argument('--loads', type=int, nargs='+', default=None,
                    help='loads to plot, one row each (default: every load in the results)')
parser.add_argument('--plots-dir', default=None, help='directory of the plots (default: <results-dir>/plots)')
args = parser.parse_args()
output_dir = args.results_dir
plots_dir = args.plots_dir or os.path.join(output_dir, 'plots')

df_list = []

# Only the per-experiment files; the results directory also holds the aggregated all.csv, which would duplicate rows.
for filename in os.listdir(output_dir):
    if filename.startswith('out_') and filename.endswith('.csv'):
        file_path = os.path.join(output_dir, filename)
        df = pd.read_csv(file_path)
        df_list.append(df)

final_df = pd.concat(df_list, ignore_index=True)

# Older CSV files have no min_drop_cost column; their drop costs were uniform in [0, max_drop_cost).
if 'min_drop_cost' not in final_df.columns:
    final_df['min_drop_cost'] = 0
final_df['min_drop_cost'] = final_df['min_drop_cost'].fillna(0)
final_df.to_csv(os.path.join(output_dir, 'all.csv'))

#exit(1)

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
MAX_WEIGHT_VEC = [5]
# One row of plots per load present in the results (e.g., L = 5, 10, 20).
DRONE_LOAD_VEC = args.loads or sorted(final_df['drone_load'].unique().tolist())
DRONE_BATTERY_VEC = [2500, 5000]
# ALGORITHMS = [0, 5, 6, 7, 8, 9]
# ALGORITHMS = [15, 16, 17, 18, 19]
ALGORITHMS = [15, 16, 17, 18, 21, 19, 20, 10]


algorithm_str = {
    10: "OPT-D",
    15: "NF-D",
    16: "EL-D",
    17: "LE-D",
    18: "BC-D",
    19: "CEL-D",
    20: "DOP-BIN",
    21: "BC-OPT-D",
}

algorithm_color = {
    10: 'black',
    15: 'cyan',
    16: 'red',
    17: 'blue',
    18: 'green',
    19: 'orange',
    20: 'magenta',
    21: 'darkgreen',
}

os.makedirs(plots_dir, exist_ok=True)

sns.set_theme(style="whitegrid", rc={
    "axes.edgecolor": "black",   # Set outer border to black
    "axes.linewidth": 0.5,       # Set outer border thickness
    "grid.color": "#d3d3d3",     # Set internal grid lines to light grey
    "grid.linewidth": 0.5,       # Thinner internal grid lines
})

# Drop-cost settings, as (min_drop_cost, max_drop_cost); one figure per setting.
DROP_SETTINGS = {
    'cd': (200, 200),  # MDFP-CD: constant drop cost
    'ad': (100, 300),  # MDFP-AD: drop costs uniform in [100, 300]
}

# Define the metrics to plot
# (average column, std column or None, file label, y-axis label, y-limits or None, y-axis sharing).
# The per-mission statistics are averages over all missions of all runs; their std is the spread of
# the individual missions, not the uncertainty of the average, so no error bars are drawn for them.
metrics = [
    ('total_flights_avg', 'total_flights_std', 'Total Flights', 'Number of drones', (-5, 180), True),
    ('remaining_load_avg', None, 'Remaining Load', 'Remaining capacity (kg)', None, True),
    ('remaining_energy_avg', None, 'Remaining Energy', 'Remaining energy (kJ)', None, 'col'),
    ('pylons_per_mission_avg', None, 'Pylons Per Mission', 'Served pylons per mission', None, True),
]

for metric_avg, metric_std, metric_label, y_label, y_lim, share_y in metrics:
    for setting, (min_drop, max_drop) in DROP_SETTINGS.items():
        mode_df = final_df[(final_df['min_drop_cost'] == min_drop) & (final_df['max_drop_cost'] == max_drop)]
        if mode_df.empty:
            print(f"No results for drop setting {setting}; skipped")
            continue
        for max_weight in MAX_WEIGHT_VEC:
            fig, axes = plt.subplots(len(DRONE_LOAD_VEC), len(DRONE_BATTERY_VEC), figsize=(6, 0.6 + 1.95 * len(DRONE_LOAD_VEC)),
                                     sharex=True, sharey=share_y, squeeze=False)
            for row_idx, drone_load in enumerate(DRONE_LOAD_VEC):
                for col_idx, drone_battery in enumerate(DRONE_BATTERY_VEC):
                    ax = axes[row_idx, col_idx]
                    filtered_df = mode_df[
                        (mode_df['max_weight'] == max_weight) &
                        (mode_df['drone_load'] == drone_load) &
                        (mode_df['drone_battery'] == drone_battery)
                    ]

                    if filtered_df.empty:
                        ax.set_title(f"Empty: l={max_weight}, L={drone_load}, B={drone_battery}", fontsize=10)
                        continue

                    for algorithm in ALGORITHMS:
                        algo_data = filtered_df[filtered_df['algorithm'] == algorithm]
                        algo_data = algo_data.sort_values(by='num_deliveries')

                        if algo_data.empty:
                            continue

                        linestyle = '--' if algorithm in [16, 17, 18, 19, 20, 21] else '-'

                        ax.errorbar(
                                algo_data['num_deliveries'],
                                algo_data[metric_avg],
                                yerr=algo_data[metric_std] if metric_std else None,
                                label=algorithm_str[algorithm],
                                fmt='o',
                                capsize=3,
                                markersize=4,
                                linewidth=0.8,
                                linestyle=linestyle,
                                color=algorithm_color[algorithm]
                            )

                        ax.set_title(f"$L={drone_load}, B={drone_battery}$", fontsize=10)
                        if row_idx == len(DRONE_LOAD_VEC) - 1:
                            ax.set_xlabel('Number of service points',fontsize=10)
                        if col_idx == 0:
                            ax.set_ylabel(y_label, fontsize=10)
                        ax.tick_params(axis='both', which='major', labelsize=8)
                        # Panels with their own y-axis leave less width: label every other n.
                        ax.set_xticks(NUM_DELIVERIES_VEC[1::2] if share_y == 'col' else NUM_DELIVERIES_VEC)
                        if y_lim:
                            ax.set_ylim(*y_lim)

            handles, labels = axes[0, 0].get_legend_handles_labels()
            # One legend row for up to 7 entries, otherwise two rows.
            legend_cols = len(handles) if len(handles) <= 7 else (len(handles) + 1) // 2
            legend_rows = (len(handles) + legend_cols - 1) // legend_cols
            fig.legend(handles, labels, loc='upper center', ncol=legend_cols, fontsize=8)
            fig.tight_layout(rect=[0, 0, 1, 1 - 0.2 * legend_rows / (0.6 + 1.95 * len(DRONE_LOAD_VEC))])

            plot_filename = f"{plots_dir}/{metric_label.lower().replace(' ', '_')}_l{max_weight}_drop_{setting}_{len(DRONE_LOAD_VEC)}x{len(DRONE_BATTERY_VEC)}.pdf"
            plt.savefig(plot_filename)
            plt.close()
            print(f"Plot saved to {plot_filename}")
