#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

#include "bloom.h"
#include "cuckoo.h"
#include "keys.h"
#include "urls.h"

using Clock = std::chrono::steady_clock;

struct Result {
    std::string algo;
    double bitsPerKey;
    double memoryMB;
    double buildMs;
    double posNs;
    double negNs;
    double fpr;
    size_t failed;
    size_t falseNeg;
};

template <class Filter>
Result evalFilter(const std::string& name, Filter& f, const Dataset& d, bool hasInsertBool) {
    size_t n = d.positive.size();
    size_t failed = 0;

    auto t0 = Clock::now();
    for (uint64_t k : d.positive) {
        if constexpr (std::is_same_v<Filter, CuckooFilter>) {
            if (!f.insert(k)) failed++;
        } else {
            (void)hasInsertBool;
            f.insert(k);
        }
    }
    auto t1 = Clock::now();

    size_t posHits = 0;
    auto t2 = Clock::now();
    for (uint64_t k : d.positive) {
        if (f.contains(k)) posHits++;
    }
    auto t3 = Clock::now();

    size_t negHits = 0;
    auto t4 = Clock::now();
    for (uint64_t k : d.negative) {
        if (f.contains(k)) negHits++;
    }
    auto t5 = Clock::now();
    volatile size_t sink = posHits + negHits;
    (void)sink;

    size_t bytes = f.sizeInBytes();
    size_t falseNeg = (n - failed > posHits) ? (n - failed - posHits) : 0;

    Result r;
    r.algo = name;
    r.bitsPerKey = 8.0 * bytes / n;
    r.memoryMB = bytes / (1024.0 * 1024.0);
    r.buildMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    r.posNs = std::chrono::duration<double, std::nano>(t3 - t2).count() / n;
    r.negNs = std::chrono::duration<double, std::nano>(t5 - t4).count() / d.negative.size();
    r.fpr = (double)negHits / d.negative.size();
    r.failed = failed;
    r.falseNeg = falseNeg;
    return r;
}

Result evalUnorderedSet(const Dataset& d) {
    size_t n = d.positive.size();

    auto t0 = Clock::now();
    std::unordered_set<uint64_t> s;
    s.reserve(n);
    for (uint64_t k : d.positive) s.insert(k);
    auto t1 = Clock::now();

    size_t posHits = 0;
    auto t2 = Clock::now();
    for (uint64_t k : d.positive) {
        if (s.count(k)) posHits++;
    }
    auto t3 = Clock::now();

    size_t negHits = 0;
    auto t4 = Clock::now();
    for (uint64_t k : d.negative) {
        if (s.count(k)) negHits++;
    }
    auto t5 = Clock::now();
    volatile size_t sink = posHits + negHits;
    (void)sink;

    size_t bytes = s.bucket_count() * sizeof(void*) + s.size() * (sizeof(uint64_t) + 2 * sizeof(void*));
    Result r;
    r.algo = "unordered_set";
    r.bitsPerKey = 8.0 * bytes / n;
    r.memoryMB = bytes / (1024.0 * 1024.0);
    r.buildMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    r.posNs = std::chrono::duration<double, std::nano>(t3 - t2).count() / n;
    r.negNs = std::chrono::duration<double, std::nano>(t5 - t4).count() / d.negative.size();
    r.fpr = (double)negHits / d.negative.size();
    r.failed = 0;
    r.falseNeg = n - posHits;
    return r;
}

void writeRow(std::ofstream& out, const std::string& ds, size_t n, int fpBits, int run, uint64_t seed, const Result& r) {
    out << ds << "," << n << "," << fpBits << "," << run << "," << seed << ","
        << r.algo << "," << std::fixed << std::setprecision(3) << r.bitsPerKey << ","
        << std::setprecision(4) << r.memoryMB << ","
        << std::setprecision(3) << r.buildMs << ","
        << std::setprecision(2) << r.posNs << ","
        << std::setprecision(2) << r.negNs << ","
        << std::setprecision(6) << r.fpr << ","
        << r.failed << "," << r.falseNeg << "\n";
}

int main() {
    std::vector<std::string> urls = loadUrls("data/top-1m.csv", 4000000);
    if (urls.size() < 2000000) {
        std::cerr << "Error: data/top-1m.csv missing or too small (" << urls.size() << " URLs)\n";
        return 1;
    }

    // Warm-up run (not recorded)
    {
        Dataset warm = makeRandomKeys(100000, 1);
        BloomFilter bf(100000, 12.0);
        CuckooFilter cf(100000, 12);
        evalFilter("bloom", bf, warm, false);
        evalFilter("cuckoo", cf, warm, true);
        evalUnorderedSet(warm);
    }

    std::ofstream out("results.csv");
    out << "dataset,n,fp_bits,run,seed,algo,bits_per_key,memory_mb,build_ms,pos_ns,neg_ns,fpr,failed,false_neg\n";

    const std::string datasets[] = {"random", "urls"};
    const size_t sizes[] = {100000, 500000, 1000000};
    const int fpConfigs[] = {8, 12, 16};
    const int RUNS = 5;

    for (const std::string& dsName : datasets) {
        for (size_t n : sizes) {
            std::cout << "\n=== Dataset: " << dsName << " | n=" << n << " ===\n";

            for (int run = 1; run <= RUNS; run++) {
                uint64_t seed = 41 + run;
                Dataset d = (dsName == "random") ? makeRandomKeys(n, seed) : makeUrlKeys(urls, n, seed);

                Result us = evalUnorderedSet(d);
                writeRow(out, dsName, n, 0, run, seed, us);

                for (int fpBits : fpConfigs) {
                    CuckooFilter cf(n, fpBits);
                    double matchedBits = 8.0 * cf.sizeInBytes() / n;
                    BloomFilter bf(n, matchedBits);

                    Result rBloom = evalFilter("bloom", bf, d, false);
                    Result rCuckoo = evalFilter("cuckoo", cf, d, true);

                    writeRow(out, dsName, n, fpBits, run, seed, rBloom);
                    writeRow(out, dsName, n, fpBits, run, seed, rCuckoo);

                    if (run == 1) {
                        std::cout << "  [fp=" << fpBits << ", bpk~" << std::fixed << std::setprecision(2) << matchedBits << "]"
                                  << " Bloom(build=" << rBloom.buildMs << "ms, neg=" << rBloom.negNs << "ns, FPR=" << rBloom.fpr * 100 << "%)"
                                  << " | Cuckoo(build=" << rCuckoo.buildMs << "ms, neg=" << rCuckoo.negNs << "ns, FPR=" << rCuckoo.fpr * 100
                                  << "%, fail=" << rCuckoo.failed << ")\n";
                    }
                }

                if (run == 1) {
                    std::cout << "  [unordered_set] mem=" << std::fixed << std::setprecision(2) << us.memoryMB
                              << "MB, build=" << us.buildMs << "ms, neg=" << us.negNs << "ns\n";
                }
            }
        }
    }

    std::cout << "\nDone! Saved all runs to results.csv\n";
    return 0;
}
