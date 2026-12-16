#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "keys.h"
#include "urls.h"
#include "bloom/bloom.h"
#include "cuckoo/cuckoofilter.h"
#include "xorfilter/xorfilter.h"

using Clock = std::chrono::steady_clock;
const int REPS = 7;

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

double msSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

// build fills the filter and returns the number of failed inserts
template <class Filter, class Build, class Has>
void eval(std::ofstream& out, const std::string& ds, size_t n, int fpBits, int run,
          const std::string& algo, const Dataset& d, Build build, Has has) {
    std::vector<double> builds, pos, neg;
    std::unique_ptr<Filter> f;
    size_t failed = 0, posHits = 0, negHits = 0;

    // r = -1 is the warm-up round
    for (int r = -1; r < REPS; r++) {
        f.reset(new Filter(n));
        auto t = Clock::now();
        failed = build(*f);
        double ms = msSince(t);
        if (r >= 0) builds.push_back(ms);
    }
    for (int r = -1; r < REPS; r++) {
        posHits = 0;
        auto t = Clock::now();
        for (uint64_t k : d.positive) posHits += has(*f, k);
        double ns = msSince(t) * 1e6 / n;
        if (r >= 0) pos.push_back(ns);
    }
    for (int r = -1; r < REPS; r++) {
        negHits = 0;
        auto t = Clock::now();
        for (uint64_t k : d.negative) negHits += has(*f, k);
        double ns = msSince(t) * 1e6 / n;
        if (r >= 0) neg.push_back(ns);
    }

    out << ds << "," << n << "," << fpBits << "," << run << "," << algo << ","
        << 8.0 * f->SizeInBytes() / n << "," << median(builds) << "," << median(pos) << ","
        << median(neg) << "," << (double)negHits / n << "," << failed << "," << n - posHits << "\n";
}

template <int BITS>
void runBloom(std::ofstream& out, const std::string& ds, size_t n, int fpBits, int run, const Dataset& d) {
    using F = bloomfilter::BloomFilter<uint64_t, BITS, false>;
    eval<F>(out, ds, n, fpBits, run, "lib_bloom", d,
        [&](F& f) { for (uint64_t k : d.positive) f.Add(k); return (size_t)0; },
        [](const F& f, uint64_t k) { return f.Contain(k) == bloomfilter::Ok; });
}

template <int BITS>
void runCuckoo(std::ofstream& out, const std::string& ds, size_t n, int run, const Dataset& d) {
    using F = cuckoofilter::CuckooFilter<uint64_t, BITS>;
    eval<F>(out, ds, n, BITS, run, "lib_cuckoo", d,
        [&](F& f) {
            size_t failed = 0;
            for (uint64_t k : d.positive)
                if (f.Add(k) != cuckoofilter::Ok) failed++;
            return failed;
        },
        [](const F& f, uint64_t k) { return f.Contain(k) == cuckoofilter::Ok; });
}

template <class T>
void runXor(std::ofstream& out, const std::string& ds, size_t n, int run, const Dataset& d) {
    using F = xorfilter::XorFilter<uint64_t, T>;
    eval<F>(out, ds, n, 8 * sizeof(T), run, "lib_xor", d,
        [&](F& f) { return (size_t)(f.AddAll(d.positive, 0, n) != xorfilter::Ok); },
        [](const F& f, uint64_t k) { return f.Contain(k) == xorfilter::Ok; });
}

int main() {
    std::vector<std::string> urls = loadUrls("data/top-1m.csv", 4000000);
    if (urls.size() < 4000000) {
        std::cerr << "data/top-1m.csv missing or too small\n";
        return 1;
    }

    std::ofstream out("results/results_libs.csv");
    out << "dataset,n,fp_bits,run,algo,bits_per_key,build_ms,pos_ns,neg_ns,fpr,failed,false_neg\n";

    const std::string datasets[] = {"random", "urls"};
    const size_t sizes[] = {100000, 200000, 500000, 1000000, 2000000};

    for (const std::string& ds : datasets) {
        for (size_t n : sizes) {
            std::cout << ds << " n=" << n << std::endl;

            for (int run = 1; run <= 5; run++) {
                uint64_t seed = 41 + run;
                Dataset d = (ds == "random") ? makeRandomKeys(n, seed) : makeUrlKeys(urls, n, seed);

                // 9, 13, 17 bits are the closest to our 8.5, 12.8, 17
                runBloom<9>(out, ds, n, 8, run, d);
                runBloom<13>(out, ds, n, 12, run, d);
                runBloom<17>(out, ds, n, 16, run, d);
                runCuckoo<8>(out, ds, n, run, d);
                runCuckoo<12>(out, ds, n, run, d);
                runCuckoo<16>(out, ds, n, run, d);
                runXor<uint8_t>(out, ds, n, run, d);
                runXor<uint16_t>(out, ds, n, run, d);
            }
        }
    }
    std::cout << "Done: results/results_libs.csv\n";
}
