import os
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

output_dir = 'output'

df_list = []

for filename in os.listdir(output_dir):
    if filename.endswith('.csv') and filename != 'all.csv':
        file_path = os.path.join(output_dir, filename)
        df = pd.read_csv(file_path)
        df_list.append(df)

if not df_list:
    raise RuntimeError(f"No CSV files found in '{output_dir}'. Run experiments first.")

final_df = pd.concat(df_list, ignore_index=True)
final_df.to_csv(os.path.join(output_dir, 'all.csv'), index=False)

#exit(1)

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
MAX_WEIGHT_VEC = [5]
DRONE_LOAD_VEC = [5, 10]
DRONE_BATTERY_VEC = [2500, 5000]
PLOT_CONFIGS = {
    "no_drop": {
        "algorithms": [1, 2, 3, 4, 5, 0],  # OPT last for visibility
        "algorithm_str": {
            0: "OPT",
            1: "NF",
            2: "EL",
            3: "CEL",
            4: "LE",
            5: "BC",
        },
        "algorithm_color": {
            0: "black",
            1: "cyan",
            2: "red",
            3: "orange",
            4: "blue",
            5: "green",
        },
        "filter": lambda d: d[d["max_drop_cost"] == 0],
    },
    "drop": {
        "algorithms": [11, 12, 13, 14, 15, 10],  # OPT-DROP last for visibility
        "algorithm_str": {
            10: "OPT-D",
            11: "NF-D",
            12: "EL-D",
            13: "LE-D",
            14: "BC-D",
            15: "BCM-D",
        },
        "algorithm_color": {
            10: "black",
            11: "cyan",
            12: "red",
            13: "blue",
            14: "green",
            15: "orange",
        },
        "filter": lambda d: d[d["max_drop_cost"] > 0],
    },
}

os.makedirs('plots', exist_ok=True)

sns.set_theme(style="whitegrid", rc={
    "axes.edgecolor": "black",   # Set outer border to black
    "axes.linewidth": 0.5,       # Set outer border thickness
    "grid.color": "#d3d3d3",     # Set internal grid lines to light grey
    "grid.linewidth": 0.5,       # Thinner internal grid lines
})

# Define the metrics to plot
metrics = [
    #('total_load_avg', 'total_load_std', 'Total Load'),
    #('total_energy_avg', 'total_energy_std', 'Remaining Energy'),
    ('total_flights_avg', 'total_flights_std', 'Total Flights'),
]

for metric_avg, metric_std, metric_label in metrics:
    for mode_name, cfg in PLOT_CONFIGS.items():
        mode_df = cfg["filter"](final_df)
        if mode_df.empty:
            continue

        for max_weight in MAX_WEIGHT_VEC:
            fig, axes = plt.subplots(2, 2, figsize=(6, 4), sharex=True, sharey=True)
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

                    for algorithm in cfg["algorithms"]:
                        algo_data = filtered_df[filtered_df['algorithm'] == algorithm]
                        algo_data = algo_data.sort_values(by='num_deliveries')

                        if algo_data.empty:
                            continue

                        ax.errorbar(
                            algo_data['num_deliveries'],
                            algo_data[metric_avg],
                            yerr=algo_data[metric_std],
                            label=cfg["algorithm_str"][algorithm],
                            fmt='o',
                            capsize=3,
                            markersize=4,
                            linewidth=0.8,
                            linestyle='-',
                            color=cfg["algorithm_color"][algorithm]
                        )

                    ax.set_title(f"$L={drone_load}, \\max \\ell={max_weight}, B={drone_battery}$", fontsize=10)
                    if row_idx == len(DRONE_LOAD_VEC) - 1:
                        ax.set_xlabel('Number of service points',fontsize=10)
                    if col_idx == 0:
                        ax.set_ylabel('Number of drones',fontsize=10)
                    ax.tick_params(axis='both', which='major', labelsize=8)
                    ax.set_xticks(NUM_DELIVERIES_VEC)

            handles, labels = axes[0, 0].get_legend_handles_labels()
            fig.legend(handles, labels, loc='upper center', ncol=10, fontsize=8)
            fig.tight_layout(rect=[0, 0, 1, 0.965])

            plot_filename = f"plots/{metric_label.lower().replace(' ', '_')}_l{max_weight}_{mode_name}_2x2.pdf"
            plt.savefig(plot_filename)
            plt.close()
            print(f"Plot saved to {plot_filename}")
