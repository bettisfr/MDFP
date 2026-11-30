import os
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

output_dir = 'output'

df_list = []

for filename in os.listdir(output_dir):
    if filename.endswith('.csv'):
        file_path = os.path.join(output_dir, filename)
        df = pd.read_csv(file_path)
        df_list.append(df)

final_df = pd.concat(df_list, ignore_index=True)

# Older CSV files have no min_drop_cost column; their drop costs were uniform in [0, max_drop_cost).
if 'min_drop_cost' not in final_df.columns:
    final_df['min_drop_cost'] = 0
final_df['min_drop_cost'] = final_df['min_drop_cost'].fillna(0)
final_df.to_csv('all.csv')

#exit(1)

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
MAX_WEIGHT_VEC = [5]
DRONE_LOAD_VEC = [5, 10]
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

os.makedirs('plots', exist_ok=True)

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
metrics = [
    #('total_load_avg', 'total_load_std', 'Total Load'),
    #('total_energy_avg', 'total_energy_std', 'Remaining Energy'),
    ('total_flights_avg', 'total_flights_std', 'Total Flights'),
]

for metric_avg, metric_std, metric_label in metrics:
    for setting, (min_drop, max_drop) in DROP_SETTINGS.items():
        mode_df = final_df[(final_df['min_drop_cost'] == min_drop) & (final_df['max_drop_cost'] == max_drop)]
        for max_weight in MAX_WEIGHT_VEC:
            fig, axes = plt.subplots(2, 2, figsize=(6, 4.5), sharex=True, sharey=True)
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
                                yerr=algo_data[metric_std],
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
                            ax.set_ylabel('Number of drones',fontsize=10)
                        ax.tick_params(axis='both', which='major', labelsize=8)
                        ax.set_xticks(NUM_DELIVERIES_VEC)
                        ax.set_ylim(-5, 180)

            handles, labels = axes[0, 0].get_legend_handles_labels()
            fig.legend(handles, labels, loc='upper center', ncol=10, fontsize=8)
            fig.tight_layout(rect=[0, 0, 1, 0.96])

            plot_filename = f"plots/{metric_label.lower().replace(' ', '_')}_l{max_weight}_drop_{setting}_2x2.pdf"
            plt.savefig(plot_filename)
            plt.close()
            print(f"Plot saved to {plot_filename}")
