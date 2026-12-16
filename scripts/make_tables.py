import os
import pandas as pd

os.makedirs("paper/tables", exist_ok=True)

summary = pd.read_csv("results/summary.csv")
wil = pd.read_csv("results/wilcoxon.csv")
tune = pd.read_csv("results/tune.csv")

names = {
    "bloom": "Bloom-basic",
    "bloom_nomod": "Bloom-fast",
    "cuckoo": "Cuckoo-basic",
    "cuckoo_nomod": "Cuckoo-range",
    "cuckoo_bucket": "Cuckoo-fast",
    "lib_bloom": "FF Bloom",
    "lib_cuckoo": "FF Cuckoo",
    "lib_xor": "FF Xor",
    "lib_ribbon": "FF Ribbon",
}


def write(name, text):
    with open("paper/tables/" + name + ".tex", "w") as f:
        f.write(text)


def spread(row, col, digits):
    lo, hi = row[col + "_min"], row[col + "_max"]
    return "{\\scriptsize (" + f"{lo:.{digits}f}--{hi:.{digits}f}" + ")}"


def significant(metric, fp, a="bloom_nomod", b="cuckoo_bucket"):
    w = wil[(wil.A == a) & (wil.B == b) & (wil.fp_bits == fp) & (wil.metric == metric)]
    return len(w) == 1 and w.p_value.iloc[0] < 0.05


# main results table for one dataset at 1M keys
def main_table(dataset):
    d = summary[(summary.dataset == dataset) & (summary.n == 1000000)]
    order = ["bloom_nomod", "cuckoo_bucket", "lib_bloom", "lib_cuckoo", "lib_xor", "lib_ribbon"]
    lines = []
    lines.append("\\begin{tabular}{llrrrrr}")
    lines.append("\\toprule")
    lines.append("Setting & Filter & bits/key & FPR (\\%) & Build (ms) & Pos.\\ (ns) & Neg.\\ (ns) \\\\")
    lines.append("\\midrule")
    for fp in [8, 12, 16]:
        g = d[(d.fp_bits == fp) & d.algo.isin(order)].copy()
        g["fpr_pct"] = g.fpr_median * 100
        best = {
            "bits_per_key_median": g.bits_per_key_median.min(),
            "fpr_pct": g.fpr_pct.min(),
            "build_ms_median": g.build_ms_median.min(),
            "pos_ns_median": g.pos_ns_median.min(),
            "neg_ns_median": g.neg_ns_median.min(),
        }
        first = True
        for algo in order:
            r = g[g.algo == algo]
            if r.empty:
                continue
            r = r.iloc[0]
            cells = []
            for col, digits, metric in [("bits_per_key_median", 2, None), ("fpr_pct", 3, "fpr"),
                                        ("build_ms_median", 1, "build_ms"), ("pos_ns_median", 1, "pos_ns"),
                                        ("neg_ns_median", 1, "neg_ns")]:
                text = f"{r[col]:.{digits}f}"
                if round(r[col], digits) == round(best[col], digits):
                    text = "\\textbf{" + text + "}"
                if metric in ("build_ms", "pos_ns", "neg_ns"):
                    text += " " + spread(r, col.replace("_median", ""), digits)
                if algo == "cuckoo_bucket" and metric and significant(metric, fp):
                    text += "$^\\dagger$"
                cells.append(text)
            label = str(fp) + "-bit" if first else ""
            first = False
            lines.append(label + " & " + names[algo] + " & " + " & ".join(cells) + " \\\\")
        if fp != 16:
            lines.append("\\midrule")
    lines.append("\\bottomrule")
    lines.append("\\end{tabular}")
    return "\n".join(lines) + "\n"


write("main_random", main_table("random"))
write("main_urls", main_table("urls"))

# ablation at 1M random keys
d = summary[(summary.dataset == "random") & (summary.n == 1000000)]
lines = ["\\begin{tabular}{lrrrrrr}", "\\toprule",
         " & \\multicolumn{2}{c}{8-bit} & \\multicolumn{2}{c}{12-bit} & \\multicolumn{2}{c}{16-bit} \\\\",
         "Variant & Neg.\\ (ns) & Build (ms) & Neg.\\ (ns) & Build (ms) & Neg.\\ (ns) & Build (ms) \\\\",
         "\\midrule"]
for algo in ["bloom", "bloom_nomod", "cuckoo", "cuckoo_nomod", "cuckoo_bucket"]:
    cells = []
    for fp in [8, 12, 16]:
        r = d[(d.fp_bits == fp) & (d.algo == algo)].iloc[0]
        cells += [f"{r.neg_ns_median:.1f}", f"{r.build_ms_median:.1f}"]
    lines.append(names[algo] + " & " + " & ".join(cells) + " \\\\")
    if algo == "bloom_nomod":
        lines.append("\\midrule")
lines += ["\\bottomrule", "\\end{tabular}"]
write("ablation", "\n".join(lines) + "\n")


# Wilcoxon summary
def cell(a, b, metric, fp):
    w = wil[(wil.A == a) & (wil.B == b) & (wil.fp_bits == fp) & (wil.metric == metric)].iloc[0]
    if w.p_value >= 0.05:
        return "n.s."
    winner = "B" if w.A_lower > w.B_lower else "C"
    return f"{winner} ({w.p_value:.3f})"


lines = ["\\begin{tabular}{llccc}", "\\toprule",
         "Comparison & Metric & 8-bit & 12-bit & 16-bit \\\\", "\\midrule"]
pairs = [("bloom", "cuckoo", "basic"), ("bloom_nomod", "cuckoo_bucket", "fast")]
metrics = [("build_ms", "Build time"), ("pos_ns", "Positive query"), ("neg_ns", "Negative query"), ("fpr", "FPR")]
for i, (a, b, label) in enumerate(pairs):
    for j, (m, mname) in enumerate(metrics):
        lines.append((label if j == 0 else "") + " & " + mname + " & " +
                     " & ".join(cell(a, b, m, fp) for fp in [8, 12, 16]) + " \\\\")
    if i == 0:
        lines.append("\\midrule")
lines += ["\\bottomrule", "\\end{tabular}"]
write("wilcoxon", "\n".join(lines) + "\n")

# tuning: cuckoo, 12-bit, load factor and maximum number of kicks
c = tune[(tune.algo == "cuckoo") & (tune.fp_bits == 12)]
g = c.groupby(["load", "param"]).agg(bpk=("bits_per_key", "median"), build=("build_ms", "median"),
                                      failed=("failed", "sum")).reset_index()
kicks = sorted(g.param.unique())
lines = ["\\begin{tabular}{r" + "rr" * len(kicks) + "r}", "\\toprule",
         "Load & " + " & ".join("\\multicolumn{2}{c}{" + str(k) + " kicks}" for k in kicks) + " & bits/key \\\\",
         " & " + " & ".join("failed & build (ms)" for k in kicks) + " & \\\\", "\\midrule"]
for load in sorted(g.load.unique()):
    row = g[g.load == load]
    cells = []
    for k in kicks:
        r = row[row.param == k].iloc[0]
        cells += [str(int(r.failed)), f"{r.build:.1f}"]
    cells.append(f"{row.bpk.median():.2f}")
    lines.append(f"{load:.2f} & " + " & ".join(cells) + " \\\\")
lines += ["\\bottomrule", "\\end{tabular}"]
write("tune_cuckoo", "\n".join(lines) + "\n")

# tuning: Bloom, number of hash functions
b = tune[tune.algo == "bloom"]
g = b.groupby(["fp_bits", "param"]).agg(fpr=("fpr", "median"), neg=("neg_ns", "median"),
                                         build=("build_ms", "median")).reset_index()
lines = ["\\begin{tabular}{rrrrr}", "\\toprule", "Setting & $k$ & FPR (\\%) & Neg.\\ (ns) & Build (ms) \\\\", "\\midrule"]
for fp in [8, 12, 16]:
    rows = g[g.fp_bits == fp]
    best = rows.fpr.idxmin()
    for idx, r in rows.iterrows():
        label = f"{fp}-bit" if idx == rows.index[0] else ""
        fpr = f"{r.fpr * 100:.3f}"
        if idx == best:
            fpr = "\\textbf{" + fpr + "}"
        lines.append(f"{label} & {int(r.param)} & {fpr} & {r.neg:.1f} & {r.build:.1f} \\\\")
    if fp != 16:
        lines.append("\\midrule")
lines += ["\\bottomrule", "\\end{tabular}"]
write("tune_bloom", "\n".join(lines) + "\n")

# full table with spread for the appendix: every instance, our two fast filters
lines = ["\\begin{longtable}{llrlrrr}", "\\toprule",
         "Data & $n$ & Setting & Filter & Build (ms) & Neg.\\ (ns) & FPR (\\%) \\\\", "\\midrule", "\\endhead"]
d = summary[summary.algo.isin(["bloom_nomod", "cuckoo_bucket"])].sort_values(["dataset", "n", "fp_bits", "algo"])
for _, r in d.iterrows():
    lines.append(f"{r.dataset} & {int(r.n):,} & {int(r.fp_bits)}-bit & {names[r.algo]} & "
                 f"{r.build_ms_median:.2f} {spread(r, 'build_ms', 2)} & "
                 f"{r.neg_ns_median:.2f} {spread(r, 'neg_ns', 2)} & {r.fpr_median * 100:.4f} \\\\")
lines += ["\\bottomrule", "\\end{longtable}"]
write("full", "\n".join(lines) + "\n")

print("Done: paper/tables")
