import pandas as pd
from scipy.stats import wilcoxon

df = pd.read_csv("results/results_fast.csv")

# one value per instance (dataset, n): median of the 5 runs
med = df.groupby(["dataset", "n", "fp_bits", "algo"]).median(numeric_only=True)

pairs = [("bloom", "cuckoo"), ("bloom_nomod", "cuckoo_bucket")]
rows = []

for a, b in pairs:
    for fp in [8, 12, 16]:
        for metric in ["build_ms", "pos_ns", "neg_ns", "fpr"]:
            x = med.xs((fp, a), level=("fp_bits", "algo"))[metric]
            y = med.xs((fp, b), level=("fp_bits", "algo"))[metric]
            p = wilcoxon(x, y).pvalue
            rows.append({
                "A": a, "B": b, "fp_bits": fp, "metric": metric,
                "A_lower": int((x < y).sum()), "B_lower": int((y < x).sum()),
                "p_value": round(p, 5),
            })

out = pd.DataFrame(rows)
out.to_csv("results/wilcoxon.csv", index=False)
print(out.to_string(index=False))
