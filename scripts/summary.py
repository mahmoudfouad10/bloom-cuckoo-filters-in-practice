import pandas as pd

files = ["results/results_fast.csv", "results/results_libs.csv", "results/results_ribbon.csv"]
df = pd.concat([pd.read_csv(f) for f in files])

cols = ["bits_per_key", "build_ms", "pos_ns", "neg_ns", "fpr"]

# median and spread of the 5 runs
out = df.groupby(["dataset", "n", "fp_bits", "algo"])[cols].agg(["median", "min", "max"])
out.columns = [c + "_" + s for c, s in out.columns]
out.to_csv("results/summary.csv")

print(out.loc[(slice(None), 1000000), ["neg_ns_median", "neg_ns_min", "neg_ns_max"]])
