#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "keys.h"
#include "bloom_fast.h"
#include "cuckoo_fast.h"

// training instances only: these sizes and seeds are not used in the evaluation
using Clock = std::chrono::steady_clock;

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

double msSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

template <class Filter>
void measure(std::ofstream& out, const std::string& algo, size_t n, int fpBits, uint64_t seed,
             double load, int param, const Filter& empty, const Dataset& d) {
    std::vector<double> builds, neg;
    Filter f = empty;
    size_t failed = 0, hits = 0;

    for (int r = -1; r < 5; r++) {
        f = empty;
        failed = 0;
        auto t = Clock::now();
        for (uint64_t k : d.positive) {
            if constexpr (std::is_same_v<decltype(f.insert(k)), bool>) {
                if (!f.insert(k)) failed++;
            } else {
                f.insert(k);
            }
        }
        double ms = msSince(t);
        if (r >= 0) builds.push_back(ms);
    }
    for (int r = -1; r < 5; r++) {
        hits = 0;
        auto t = Clock::now();
        for (uint64_t k : d.negative) hits += f.contains(k);
        double ns = msSince(t) * 1e6 / n;
        if (r >= 0) neg.push_back(ns);
    }

    out << algo << "," << n << "," << fpBits << "," << seed << "," << load << "," << param << ","
        << 8.0 * f.sizeInBytes() / n << "," << median(builds) << "," << median(neg) << ","
        << (double)hits / n << "," << failed << "\n";
}

int main() {
    std::ofstream out("results/tune.csv");
    out << "algo,n,fp_bits,seed,load,param,bits_per_key,build_ms,neg_ns,fpr,failed\n";

    size_t sizes[] = {150000, 750000};
    int fpConfigs[] = {8, 12, 16};
    double loads[] = {0.90, 0.92, 0.94, 0.95, 0.96};
    int kicks[] = {100, 500, 2000};

    for (size_t n : sizes) {
        for (uint64_t seed = 1; seed <= 3; seed++) {
            std::cout << "n=" << n << " seed=" << seed << std::endl;
            Dataset d = makeRandomKeys(n, seed);

            for (int fp : fpConfigs) {
                for (double load : loads)
                    for (int mk : kicks)
                        measure(out, "cuckoo", n, fp, seed, load, mk, CuckooFast<true>(n, fp, load, mk), d);

                double bpk = 8.0 * CuckooFast<true>(n, fp).sizeInBytes() / n;
                int best = (int)std::round(bpk * std::log(2.0));
                for (int k = best - 2; k <= best + 1; k++)
                    measure(out, "bloom", n, fp, seed, 0, k, BloomFast(n, bpk, k), d);
            }
        }
    }
    std::cout << "Done: results/tune.csv\n";
}
