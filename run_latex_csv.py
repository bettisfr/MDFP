import pandas as pd
import os

def get_latex_csv():
    # for sake of simplicity, I write it hardcoded.
    pth = os.path.join('output', 'all.csv')
    dst = os.path.join('latex_csv')
    os.makedirs(dst, exist_ok=True)

    if not os.path.exists(pth):
        # Backward compatibility with older layout.
        pth_legacy = os.path.join('all.csv')
        if os.path.exists(pth_legacy):
            pth = pth_legacy
        else:
            raise FileNotFoundError(f"Missing input CSV: {pth}")

    org_csv = pd.read_csv(pth)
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
    get_latex_csv()
