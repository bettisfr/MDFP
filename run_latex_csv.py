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

    algs = org_csv['algorithm'].unique().tolist()
    batteries = org_csv['drone_battery'].unique().tolist()
    loads = org_csv['drone_load'].unique().tolist()

    for bat in batteries:
        for load in loads:
            for alg in algs:
                name = f"latex_csv_e{bat}_l{load}_a{alg}.csv"
                app = org_csv[(org_csv['drone_battery'] == bat) & (org_csv['drone_load'] == load) & (org_csv['algorithm'] == alg)]
                app = app.drop(columns=['drone_battery', 'drone_load', 'max_weight', 'deliveries_starting_point', 'error',
                                  'distance', 'height', 'Unnamed: 0', 'max_len_road', 'iterations', 'algorithm'], errors='ignore')
                app = app.sort_values(by=['num_deliveries'], ascending=True)
                app.to_csv(os.path.join(dst, name), index=False)
    return

if __name__ == '__main__':
    print("Conversion to LaTeX oriented CSV.")
    get_latex_csv()
