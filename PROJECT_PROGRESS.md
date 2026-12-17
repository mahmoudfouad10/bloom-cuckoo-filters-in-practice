# Project Progress Report — Team Binovate

**Project:** Bloom and Cuckoo Filters in Practice: How Much Does the Implementation Matter? (Topic 5: Approximate Membership Filters)  
**Team:** Binovate — Kafr El-Sheikh University, Egypt  
**Status:** Complete — all code, tests, tuning, benchmarks, statistical analysis, LIPIcs paper, presentation, and repository artifacts finalized within the 3-day project sprint.  
**Repository:** `https://github.com/mahmoudfouad10/bloom-cuckoo-filters-in-practice`

---

## 1. Development Progression (Proposal to Final Delivery)

| Phase | Milestone | Outcome & Artifacts |
|---|---|---|
| **Stage 1: Setup & Baselines** | Implemented textbook `Bloom-basic` (`src/bloom.h`) and `Cuckoo-basic` (`src/cuckoo.h` with modular-subtraction involution), plus random 64-bit (`src/keys.h`) and Tranco URL (`src/urls.h`) pipelines. | Initial runs (`archive/results.csv`, 210 rows; `archive/results_v2.csv`, 300 rows) verified correctness against `std::unordered_set` (`~259–261` bits/key) and revealed the 12-bit alignment penalty where `Cuckoo-basic` trailed `Bloom-basic`. |
| **Stage 2: Optimisation & Tuning** | Added division-free `fastRange` (`Bloom-fast`, `Cuckoo-range`) and branchless 8-byte SWAR 4-slot matching (`Cuckoo-fast`), plus held-out parameter tuning (`bench/tune.cpp`). | `results/tune.csv` (342 rows on `150K` & `750K`, seeds `1–3`) established `α = 0.94`, `500` kicks, and `k = round(c ln 2)` (`6, 9, 12`) with zero failed insertions. |
| **Stage 3: Full Evaluation & External Baselines** | Extended benchmarks to five sizes (`100K–2M`), integrated FastFilter (`FF Bloom`, `FF Cuckoo`, `FF Xor`, `FF Ribbon`), and added ablations & Wilcoxon tests. | Completed `results_fast.csv` (750 rows), `results_libs.csv` (400 rows), `results_ribbon.csv` (150 rows), `summary.csv` (260 rows), `scaling_slopes.csv` (20 rows), and `wilcoxon.csv` (24 rows). |
| **Stage 4: Paper, Slides & Packaging** | Compiled official 14-page LIPIcs paper on Overleaf, added direct Graf & Lemire (2020) comparison, finalized 11-slide deck, and synced GitHub & Drive. | `Binovate_Paper_LIPIcs_Official.pdf` (12-page body + references/appendices), `Binovate_Presentation.pptx` & `.pdf`, `README.md`, and `run_all.bat`. |

---

## 2. Correctness Verification

All six compiled C++17 test suites (`g++ 10.3.0`, `-std=c++17 -O3 -march=native`) pass with zero errors, zero failed insertions, and zero false negatives:

- **`bin/test_keys.exe`:** Verified distinct random 64-bit key generation with `overlap = 0` for `n ∈ {100,000, 500,000, 1,000,000}`.
- **`bin/test_bloom.exe`:** Verified `falseNeg = 0` and FPRs (`0.808%–0.8152%` at `10` bits/key, `k = 7`) matching the theoretical `0.819372%`.
- **`bin/test_cuckoo.exe`:** Verified `failed = 0`, `falseNeg = 0`, and FPRs (`0.184%–0.1863%` at `12.7661` bits/key) matching the theoretical `0.183639%`.
- **`bin/test_fast.exe`:** Verified bit-exact equivalence between `Cuckoo-range` and `Cuckoo-fast` (`errors = 0`, `PASSED`) across eight sizes (`n = 1, 10, 1,000, 100,000, 200,000, 500,000, 1,000,000, 2,000,000`) and five seeds.
- **`bin/test_urls.exe`:** Verified all 4,000,000 Tranco URL hashes and `overlap = 0` across all 25 `(n, seed)` combinations (`PASSED`).
- **`bin/test_libs.exe`:** Verified `FastFilter` baselines (`lib_bloom`, `lib_cuckoo`, `lib_xor8`) with `falseNeg = 0` and `failed = 0`.

Across all **1,300 benchmark evaluation rows** (`results_fast.csv` + `results_libs.csv` + `results_ribbon.csv`), **0 insertions failed** and **0 false negatives occurred**.

---

## 3. Experimental Findings & Hypothesis Verdicts

Using 5-run medians across `100K–2M` keys (`2 datasets × 5 sizes = 10` paired instances per setting, two-sided Wilcoxon signed-rank test, minimum `p = 2/2^10 ≈ 0.002`):

- **H1 (Build time — supported at 8 & 12 bits, rejected at 16 bits):** `Bloom-fast` builds faster than `Cuckoo-fast` at 8 bits (`6.6 vs. 28.1 ms` at 1M random keys, `p = 0.00195`) and 12 bits (`24.6 vs. 36.6 ms`, `p = 0.00195`), with no significant difference at 16 bits (`42.5 vs. 34.0 ms`, `p = 1.0`). Crossing the 1.25 MB P-core L2 cache drives `Bloom-fast` build scaling to slopes of `1.53` (random) and `1.567` (URLs), compared with `1.093–1.268` for all other variants.
- **H2 (Negative query latency — holds for optimised code, fails for basic code at 12 bits):** `Cuckoo-fast` beats `Bloom-fast` on all 30 instances by `1.96–3.44×` (`4.9 vs. 15.3 ns` at 8 bits, `5.7 vs. 16.8 ns` at 12 bits, `6.0 vs. 17.7 ns` at 16 bits; `p = 0.00195` throughout). In basic code, `Bloom-basic` beats `Cuckoo-basic` at 12 bits (`21.7 vs. 25.4 ns`, `p = 0.00195`) because 48-bit buckets straddle 64-bit word boundaries. Ablation at 1M random keys shows 8-byte SWAR 4-slot matching (`2.1–3.2×`) delivers a larger speedup than `fastRange` division removal (`1.16–2.07×` across all instances).
- **H3 (False positive rate — flips with memory):** At `8.51` bits/key, `Bloom-fast` achieves a lower FPR (`1.680% vs. 2.923%`, `p = 0.00195`), rejecting H3; from `12.77` bits/key upward, `Cuckoo-fast` is lower (`0.182% vs. 0.218%` at 12 bits; `0.011% vs. 0.028%` at 16 bits; `p = 0.00195`).
- **Comparison with Published Literature (Graf & Lemire, 2020):** At 1M random keys, `Cuckoo-fast` matches Graf & Lemire's `Cuckoo12` (`0.182% vs. 0.183%` at `12.8` bits/key) and `Cuckoo16` (`0.011% vs. 0.012%` at `17.0` bits/key), and `FF Xor` matches `Xor8` (`0.390% vs. 0.389%` at `9.8` bits/key) and `Xor16` (`0.002%` at `19.7` bits/key). Their semi-sorted cuckoo halves the 12-bit FPR to `0.092%` by saving 1 bit/slot for a 13-bit fingerprint, while FastFilter's default `FF Cuckoo` consumes `16.78 / 25.17 / 33.55` bits/key at 1M keys due to power-of-two bucket doubling above `0.94` load.

---

## 4. Final Deliverables Checklist

- **LIPIcs Manuscript:** `paper/paper.tex` compiled on Overleaf (`Binovate_Paper_LIPIcs_Official.pdf`) with **0 errors / 0 warnings** (**14 pages total**: 12-page main body including `Author Contributions` and `AI Usage`, Page 13 `References` + `Appendix A`, Page 14 `Appendix B`).
- **Tables & Plots:** 7 LaTeX tables in `paper/tables/` and 7 figure pairs (`PDF` + `PNG`) in `plots/`, generated automatically via `scripts/make_tables.py` and `scripts/plots*.py`.
- **Presentation:** `Binovate_Presentation.pptx` & `Binovate_Presentation.pdf` (11 slides, timed for 10-minute team talk + 5-minute Q&A).
- **Reproducibility & Environment (`results/env.txt`):** Full code, data (`data/top-1m.csv`), and scripts hosted on GitHub (`https://github.com/mahmoudfouad10/bloom-cuckoo-filters-in-practice`) and archived on Drive (`Binovate_Project_Code.zip`), runnable in one command on Windows (`pip install -r requirements.txt` followed by `run_all.bat`).

---

## 5. Known Limitations

1. **No hardware performance counters:** Branch-misprediction and L2-cache explanations are hypotheses consistent with measured timings and ablations, not direct PMU counter traces.
2. **Cache-resident scale:** The largest filter (`2M` keys at `17.02` bits/key) occupies `4.3 MB` and fits inside the `12 MB` shared L3 cache.
3. **Workload boundaries:** URLs are hashed outside timed regions, positive and negative lookups are timed in separate batches, and FastFilter's SIMD blocked Bloom filter is not included.
