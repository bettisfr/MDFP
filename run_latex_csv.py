import argparse
import pandas as pd
import os

def get_latex_csv(results_dir, dst):
    # Read the per-experiment files directly; an aggregated all.csv may be stale.
    src = results_dir
    os.makedirs(dst, exist_ok=True)

    files = [os.path.join(src, f) for f in sorted(os.listdir(src)) if f.startswith('out_') and f.endswith('.csv')]
    if not files:
        raise FileNotFoundError(f"No out_*.csv files in {src}")
    org_csv = pd.concat([pd.read_csv(f) for f in files], ignore_index=True)
    # Older CSV files have no min_drop_cost column; their drop costs were uniform in [0, max_drop_cost).
    if 'min_drop_cost' not in org_csv.columns:
        org_csv['min_drop_cost'] = 0
    org_csv['min_drop_cost'] = org_csv['min_drop_cost'].fillna(0)

    batteries = org_csv['drone_battery'].unique().tolist()
    loads = org_csv['drone_load'].unique().tolist()
    drop_settings = org_csv[['min_drop_cost', 'max_drop_cost']].drop_duplicates().itertuples(index=False)

    for min_drop, max_drop in drop_settings:
        # No suffix without drop costs, _cd for a constant drop cost, _ad for arbitrary drop costs.
        suffix = "" if max_drop == 0 else ("_cd" if min_drop == max_drop else "_ad")
        setting = org_csv[(org_csv['min_drop_cost'] == min_drop) & (org_csv['max_drop_cost'] == max_drop)]
        for bat in batteries:
            for load in loads:
                for alg in setting['algorithm'].unique().tolist():
                    name = f"latex_csv_e{bat}_l{load}_a{alg}{suffix}.csv"
                    app = setting[(setting['drone_battery'] == bat) & (setting['drone_load'] == load) & (setting['algorithm'] == alg)]
                    if app.empty:
                        continue
                    app = app.drop(columns=['drone_battery', 'drone_load', 'max_weight', 'deliveries_starting_point', 'error',
                                      'distance', 'height', 'Unnamed: 0', 'max_len_road', 'iterations', 'algorithm'], errors='ignore')
                    app = app.sort_values(by=['num_deliveries'], ascending=True)
                    app.to_csv(os.path.join(dst, name), index=False)
    return

if __name__ == '__main__':
    print("Conversion to LaTeX oriented CSV.")
    parser = argparse.ArgumentParser(description='Convert the results to one CSV per curve for pgfplots.')
    parser.add_argument('--results-dir', default='results-dam', help='directory of the out_*.csv files')
    parser.add_argument('--latex-dir', default=None, help='output directory (default: <results-dir>/latex_csv)')
    args = parser.parse_args()
    get_latex_csv(args.results_dir, args.latex_dir or os.path.join(args.results_dir, 'latex_csv'))
