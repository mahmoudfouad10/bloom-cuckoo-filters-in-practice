#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

#include "bloom.h"
#include "cuckoo.h"
#include "bloom_fast.h"
#include "cuckoo_fast.h"
#include "keys.h"
#include "urls.h"

using Clock = std::chrono::steady_clock;
const int REPS = 7;

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

double msSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

struct Result {
    double buildMs, posNs, negNs, fpr;
    size_t failed, falseNeg;
};

// returns median ns per query
template <class Filter>
double timeQueries(const Filter& f, const std::vector<uint64_t>& keys, size_t& hits) {
    std::vector<double> times;
    // r = -1 is the warm-up round
    for (int r = -1; r < REPS; r++) {
        size_t count = 0;
        auto t = Clock::now();
        for (uint64_t k : keys) count += f.contains(k);
        double ns = msSince(t) * 1e6 / keys.size();
        if (r >= 0) times.push_back(ns);
        hits = count;
    }
    return median(times);
}

// empty is a new filter, we copy it before every build
template <class Filter>
Result evalFilter(const Filter& empty, const Dataset& d) {
    Result res;
    std::vector<double> builds;
    Filter f = empty;

    for (int r = -1; r < REPS; r++) {
        f = empty;
        size_t failed = 0;
        auto t = Clock::now();
        for (uint64_t k : d.positive) {
            // cuckoo insert returns bool, bloom returns void
            if constexpr (std::is_same_v<decltype(f.insert(k)), bool>) {
                if (!f.insert(k)) failed++;
            } else {
                f.insert(k);
            }
        }
        double ms = msSince(t);
        if (r >= 0) builds.push_back(ms);
        res.failed = failed;
    }
    res.buildMs = median(builds);

    size_t posHits = 0, negHits = 0;
    res.posNs = timeQueries(f, d.positive, posHits);
    res.negNs = timeQueries(f, d.negative, negHits);
    res.fpr = (double)negHits / d.negative.size();
    res.falseNeg = d.positive.size() - posHits;
    return res;
}

void writeRow(std::ofstream& out, const std::string& ds, size_t n, int fpBits, int run,
              const std::string& algo, size_t bytes, const Result& r) {
    out << ds << "," << n << "," << fpBits << "," << run << "," << algo << ","
        << 8.0 * bytes / n << "," << r.buildMs << "," << r.posNs << "," << r.negNs << ","
        << r.fpr << "," << r.failed << "," << r.falseNeg << "\n";
}

int main() {
    std::vector<std::string> urls = loadUrls("data/top-1m.csv", 4000000);
    if (urls.size() < 4000000) {
        std::cerr << "data/top-1m.csv missing or too small\n";
        return 1;
    }

    std::ofstream out("results/results_fast.csv");
    out << "dataset,n,fp_bits,run,algo,bits_per_key,build_ms,pos_ns,neg_ns,fpr,failed,false_neg\n";

    const std::string datasets[] = {"random", "urls"};
    const size_t sizes[] = {100000, 200000, 500000, 1000000, 2000000};
    const int fpConfigs[] = {8, 12, 16};
    const int RUNS = 5;

    for (const std::string& ds : datasets) {
        for (size_t n : sizes) {
            std::cout << ds << " n=" << n << std::endl;

            for (int run = 1; run <= RUNS; run++) {
                uint64_t seed = 41 + run;
                Dataset d = (ds == "random") ? makeRandomKeys(n, seed) : makeUrlKeys(urls, n, seed);

                for (int fpBits : fpConfigs) {
                    CuckooFilter cf(n, fpBits);
                    CuckooFast<false> noMod(n, fpBits);
                    CuckooFast<true> whole(n, fpBits);
                    double bpk = 8.0 * cf.sizeInBytes() / n;
                    BloomFilter bf(n, bpk);
                    BloomFast bfast(n, bpk);

                    // start from a different filter every run
                    for (int j = 0; j < 5; j++) {
                        int which = (run + j) % 5;
                        if (which == 0) writeRow(out, ds, n, fpBits, run, "bloom", bf.sizeInBytes(), evalFilter(bf, d));
                        if (which == 1) writeRow(out, ds, n, fpBits, run, "bloom_nomod", bfast.sizeInBytes(), evalFilter(bfast, d));
                        if (which == 2) writeRow(out, ds, n, fpBits, run, "cuckoo", cf.sizeInBytes(), evalFilter(cf, d));
                        if (which == 3) writeRow(out, ds, n, fpBits, run, "cuckoo_nomod", noMod.sizeInBytes(), evalFilter(noMod, d));
                        if (which == 4) writeRow(out, ds, n, fpBits, run, "cuckoo_bucket", whole.sizeInBytes(), evalFilter(whole, d));
                    }
                }
            }
        }
    }
    std::cout << "Done: results/results_fast.csv\n";
}
