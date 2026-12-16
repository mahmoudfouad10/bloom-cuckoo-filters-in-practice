import os
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results/results_fast.csv")
os.makedirs("plots", exist_ok=True)

med = df.groupby(["dataset", "n", "fp_bits", "algo"], as_index=False).median(numeric_only=True)

algos = ["bloom", "bloom_nomod", "cuckoo", "cuckoo_nomod", "cuckoo_bucket"]
labels = {
    "bloom": "Bloom-basic",
    "bloom_nomod": "Bloom-fast",
    "cuckoo": "Cuckoo-basic",
    "cuckoo_nomod": "Cuckoo-range",
    "cuckoo_bucket": "Cuckoo-fast",
}
markers = ["o", "s", "^", "v", "D"]
rows = []


def scaling(column, ylabel, ref_label, ref_slope, filename):
    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, data in zip(axes, ["random", "urls"]):
        for algo, m in zip(algos, markers):
            d = med[(med.dataset == data) & (med.fp_bits == 12) & (med.algo == algo)]
            ax.plot(d.n, d[column], marker=m, label=labels[algo])
            slope = np.polyfit(np.log(d.n), np.log(d[column]), 1)[0]
            rows.append({"metric": column, "dataset": data, "algo": algo, "slope": round(slope, 3)})

        # theory line, drawn through the first point of the first algorithm
        d0 = med[(med.dataset == data) & (med.fp_bits == 12) & (med.algo == algos[0])]
        x = d0.n.values
        y = d0[column].values[0] * (x / x[0]) ** ref_slope
        ax.plot(x, y, "k--", label=ref_label)

        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title(data + " (fp = 12 bits)")
        ax.set_xlabel("number of keys")
        ax.grid(True, alpha=0.3, which="both")
    axes[0].set_ylabel(ylabel)
    fig.legend(*axes[0].get_legend_handles_labels(), loc="lower center", ncol=6)
    plt.tight_layout(rect=[0, 0.07, 1, 1])
    plt.savefig("plots/" + filename + ".png", dpi=200)
    plt.savefig("plots/" + filename + ".pdf")
    plt.close()


scaling("build_ms", "build time (ms)", "O(n)", 1, "scaling_build")
scaling("neg_ns", "negative query time (ns)", "O(1) per query", 0, "scaling_query")

pd.DataFrame(rows).to_csv("results/scaling_slopes.csv", index=False)
print(pd.DataFrame(rows).to_string(index=False))
