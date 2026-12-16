import os
import pandas as pd
import matplotlib.pyplot as plt

files = ["results/results_fast.csv", "results/results_libs.csv", "results/results_ribbon.csv"]
df = pd.concat([pd.read_csv(f) for f in files])
os.makedirs("plots", exist_ok=True)

med = df.groupby(["dataset", "n", "fp_bits", "algo"], as_index=False).median(numeric_only=True)

# algo name in the csv : (label, marker)
algos = {
    "bloom_nomod": ("Bloom (ours)", "o"),
    "cuckoo_bucket": ("Cuckoo (ours)", "^"),
    "lib_bloom": ("Bloom (FastFilter)", "s"),
    "lib_cuckoo": ("Cuckoo (FastFilter)", "v"),
    "lib_xor": ("Xor (FastFilter)", "D"),
    "lib_ribbon": ("Ribbon (FastFilter)", "P"),
}


def save(fig, axes, filename):
    fig.legend(*axes[0].get_legend_handles_labels(), loc="lower center", ncol=3)
    plt.tight_layout(rect=[0, 0.12, 1, 1])
    plt.savefig("plots/" + filename + ".png", dpi=200)
    plt.savefig("plots/" + filename + ".pdf")
    plt.close()


# false positive rate vs memory at 1M keys
fig, axes = plt.subplots(1, 2, figsize=(10, 4.5), sharey=True)
for ax, data in zip(axes, ["random", "urls"]):
    for algo, (label, m) in algos.items():
        d = med[(med.dataset == data) & (med.n == 1000000) & (med.algo == algo)]
        ax.plot(d.bits_per_key, d.fpr * 100, marker=m, label=label)
    ax.set_yscale("log")
    ax.set_title(data + " (1M keys)")
    ax.set_xlabel("bits per key")
    ax.grid(True, alpha=0.3)
axes[0].set_ylabel("false positive rate (%)")
save(fig, axes, "fpr_all")

# negative query time vs real memory at 1M keys
# (lib_cuckoo doubles its table at this size, so we compare by bits per key)
fig, axes = plt.subplots(1, 2, figsize=(10, 4.5), sharey=True)
for ax, data in zip(axes, ["random", "urls"]):
    for algo, (label, m) in algos.items():
        d = med[(med.dataset == data) & (med.n == 1000000) & (med.algo == algo)]
        ax.plot(d.bits_per_key, d.neg_ns, marker=m, label=label)
    ax.set_title(data + " (1M keys)")
    ax.set_xlabel("bits per key")
    ax.grid(True, alpha=0.3)
axes[0].set_ylabel("negative query time (ns)")
save(fig, axes, "query_all")

print("Done: plots folder")
