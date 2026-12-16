import os
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results/results_fast.csv")
os.makedirs("plots", exist_ok=True)

# median of the 5 runs
med = df.groupby(["dataset", "n", "fp_bits", "algo"], as_index=False).median(numeric_only=True)

algos = ["bloom", "bloom_nomod", "cuckoo", "cuckoo_nomod", "cuckoo_bucket"]
markers = ["o", "s", "^", "v", "D"]


def plot_vs_n(column, ylabel, filename, logy):
    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, data in zip(axes, ["random", "urls"]):
        for algo, m in zip(algos, markers):
            d = med[(med.dataset == data) & (med.fp_bits == 12) & (med.algo == algo)]
            ax.plot(d.n, d[column], marker=m, label=algo)
        ax.set_xscale("log")
        if logy:
            ax.set_yscale("log")
        ax.set_title(data + " (fp = 12 bits)")
        ax.set_xlabel("number of keys")
        ax.grid(True, alpha=0.3)
    axes[0].set_ylabel(ylabel)
    fig.legend(*axes[0].get_legend_handles_labels(), loc="lower center", ncol=5)
    plt.tight_layout(rect=[0, 0.07, 1, 1])
    plt.savefig("plots/" + filename + ".png", dpi=200)
    plt.savefig("plots/" + filename + ".pdf")
    plt.close()


plot_vs_n("neg_ns", "negative query time (ns)", "query_time", False)
plot_vs_n("build_ms", "build time (ms)", "build_time", True)

# false positive rate vs memory at 1M keys
fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
for ax, data in zip(axes, ["random", "urls"]):
    for algo, m in zip(["bloom", "cuckoo"], ["o", "^"]):
        d = med[(med.dataset == data) & (med.n == 1000000) & (med.algo == algo)]
        ax.plot(d.bits_per_key, d.fpr * 100, marker=m, label=algo)
    ax.set_yscale("log")
    ax.set_title(data + " (1M keys)")
    ax.set_xlabel("bits per key")
    ax.grid(True, alpha=0.3)
axes[0].set_ylabel("false positive rate (%)")
axes[0].legend()
plt.tight_layout()
plt.savefig("plots/fpr.png", dpi=200)
plt.savefig("plots/fpr.pdf")
plt.close()

print("Done: plots folder")
