#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

#include "bloom.h"
#include "cuckoo.h"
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
    for (int r = 0; r < REPS; r++) {
        size_t count = 0;
        auto t = Clock::now();
        for (uint64_t k : keys) count += f.contains(k);
        times.push_back(msSince(t) * 1e6 / keys.size());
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

    for (int r = 0; r < REPS; r++) {
        f = empty;
        size_t failed = 0;
        auto t = Clock::now();
        for (uint64_t k : d.positive) {
            if constexpr (std::is_same_v<Filter, CuckooFilter>) {
                if (!f.insert(k)) failed++;
            } else {
                f.insert(k);
            }
        }
        builds.push_back(msSince(t));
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

    std::ofstream out("results_v2.csv");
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
                    BloomFilter bf(n, 8.0 * cf.sizeInBytes() / n);
                    Result b, c;

                    // change the order every run
                    if (run % 2 == 1) {
                        b = evalFilter(bf, d);
                        c = evalFilter(cf, d);
                    } else {
                        c = evalFilter(cf, d);
                        b = evalFilter(bf, d);
                    }

                    writeRow(out, ds, n, fpBits, run, "bloom", bf.sizeInBytes(), b);
                    writeRow(out, ds, n, fpBits, run, "cuckoo", cf.sizeInBytes(), c);
                }
            }
        }
    }
    std::cout << "Done: results_v2.csv\n";
}
