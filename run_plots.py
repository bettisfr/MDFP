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
final_df.to_csv('all.csv')

#exit(1)

# Parameter vectors
NUM_DELIVERIES_VEC = [20, 40, 60, 80, 100, 120, 140, 160, 180, 200]
MAX_WEIGHT_VEC = [5]
DRONE_LOAD_VEC = [5, 10]
DRONE_BATTERY_VEC = [3000, 5000]
ALGORITHMS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]

algorithm_str = {
    0: "OPT",

    1: "EL",
    2: "LE",
    3: "BC",
    4: "BCM",

    5: "NO",

    6: "ELd",
    7: "LEd",
    8: "BCd",
    9: "BCMd",
}

algorithm_color = {
    0: 'black',

    1: 'red',
    2: 'blue',
    3: 'green',
    4: 'magenta',

    5: 'cyan',

    6: 'red',
    7: 'blue',
    8: 'green',
    9: 'magenta',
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
    for max_weight in MAX_WEIGHT_VEC:
        for drone_load in DRONE_LOAD_VEC:
            fig, axes = plt.subplots(1, 2, figsize=(8, 3.2), sharex=True, sharey=True)
            for idx, drone_battery in enumerate(DRONE_BATTERY_VEC):
                ax = axes[idx]

                filtered_df = final_df[
                    (final_df['max_weight'] == max_weight) &
                    (final_df['drone_load'] == drone_load) &
                    (final_df['drone_battery'] == drone_battery)
                    ]

                if filtered_df.empty:
                    ax.set_title(f"Empty: w={max_weight}, l={drone_load}, b={drone_battery}", fontsize=10)
                    continue

                for algorithm in ALGORITHMS:
                    algo_data = filtered_df[filtered_df['algorithm'] == algorithm]
                    algo_data = algo_data.sort_values(by='num_deliveries')

                    if algo_data.empty:
                        continue

                    linestyle = '--' if algorithm in [6, 7, 8, 9] else '-'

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

                ax.set_title(f"$W={drone_load}, \\max \\omega={max_weight}, B={drone_battery}$", fontsize=10)
                ax.tick_params(axis='both', which='major', labelsize=8)
                ax.set_xticks(NUM_DELIVERIES_VEC)

            # Add a single legend to the figure
            handles, labels = ax.get_legend_handles_labels()
            fig.legend(handles, labels, loc='upper center', ncol=10, fontsize=8)
            fig.tight_layout(rect=[0, -0.025, 1, 0.965])

            plot_filename = f"plots/{metric_label.lower().replace(' ', '_')}_w{max_weight}_l{drone_load}.pdf"
            plt.savefig(plot_filename)
            plt.close()
            print(f"Plot saved to {plot_filename}")

