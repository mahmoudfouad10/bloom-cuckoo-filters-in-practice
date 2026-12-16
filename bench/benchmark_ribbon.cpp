#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "keys.h"
#include "urls.h"
#include "ribbon_impl.h"

using Clock = std::chrono::steady_clock;
const int REPS = 7;

// same settings as FastFilter's benchmarks/filterapi.h
template <uint32_t COLS>
struct RibbonTS {
    static constexpr bool kIsFilter = true;
    static constexpr bool kHomogeneous = true;
    static constexpr bool kFirstCoeffAlwaysOne = true;
    static constexpr bool kUseSmash = false;
    using CoeffRow = uint64_t;
    using Hash = uint64_t;
    using Key = uint64_t;
    using Seed = uint32_t;
    using Index = size_t;
    using ResultRow = uint32_t;
    static constexpr bool kAllowZeroStarts = false;
    static constexpr uint32_t kFixedNumColumns = COLS;

    static Hash HashFn(const Hash& input, Seed raw_seed) {
        uint64_t h = input + raw_seed;
        h ^= h >> 33;
        h *= UINT64_C(0xff51afd7ed558ccd);
        h ^= h >> 33;
        h *= UINT64_C(0xc4ceb9fe1a85ec53);
        h ^= h >> 33;
        return h;
    }
};

template <uint32_t COLS>
class Ribbon {
    using TS = RibbonTS<COLS>;
    IMPORT_RIBBON_IMPL_TYPES(TS);

    size_t slots, bytes;
    std::unique_ptr<char[]> ptr;
    InterleavedSoln soln;
    Hasher hasher;

public:
    Ribbon(size_t n)
        : slots(InterleavedSoln::RoundUpNumSlots((size_t)((1.0 + (4.0 + COLS * 0.25) / 64.0) * n))),
          bytes((slots * COLS + 7) / 8), ptr(new char[bytes]), soln(ptr.get(), bytes) {}

    void build(const std::vector<uint64_t>& keys) {
        Banding b(slots);
        (void)b.AddRange(keys.begin(), keys.end());
        soln.BackSubstFrom(b);
    }
    bool contains(uint64_t k) const { return soln.FilterQuery(k, hasher); }
    size_t sizeInBytes() const { return bytes; }
};

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

double msSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

template <uint32_t COLS>
void runRibbon(std::ofstream& out, const std::string& ds, size_t n, int run, const Dataset& d) {
    std::vector<double> builds, pos, neg;
    std::unique_ptr<Ribbon<COLS>> f;
    size_t posHits = 0, negHits = 0;

    // r = -1 is the warm-up round
    for (int r = -1; r < REPS; r++) {
        f.reset(new Ribbon<COLS>(n));
        auto t = Clock::now();
        f->build(d.positive);
        double ms = msSince(t);
        if (r >= 0) builds.push_back(ms);
    }
    for (int r = -1; r < REPS; r++) {
        posHits = 0;
        auto t = Clock::now();
        for (uint64_t k : d.positive) posHits += f->contains(k);
        double ns = msSince(t) * 1e6 / n;
        if (r >= 0) pos.push_back(ns);
    }
    for (int r = -1; r < REPS; r++) {
        negHits = 0;
        auto t = Clock::now();
        for (uint64_t k : d.negative) negHits += f->contains(k);
        double ns = msSince(t) * 1e6 / n;
        if (r >= 0) neg.push_back(ns);
    }

    out << ds << "," << n << "," << COLS << "," << run << ",lib_ribbon,"
        << 8.0 * f->sizeInBytes() / n << "," << median(builds) << "," << median(pos) << ","
        << median(neg) << "," << (double)negHits / n << ",0," << n - posHits << "\n";
}

int main() {
    std::vector<std::string> urls = loadUrls("data/top-1m.csv", 4000000);
    if (urls.size() < 4000000) {
        std::cerr << "data/top-1m.csv missing or too small\n";
        return 1;
    }

    std::ofstream out("results/results_ribbon.csv");
    out << "dataset,n,fp_bits,run,algo,bits_per_key,build_ms,pos_ns,neg_ns,fpr,failed,false_neg\n";

    const std::string datasets[] = {"random", "urls"};
    const size_t sizes[] = {100000, 200000, 500000, 1000000, 2000000};

    for (const std::string& ds : datasets) {
        for (size_t n : sizes) {
            std::cout << ds << " n=" << n << std::endl;

            for (int run = 1; run <= 5; run++) {
                uint64_t seed = 41 + run;
                Dataset d = (ds == "random") ? makeRandomKeys(n, seed) : makeUrlKeys(urls, n, seed);
                runRibbon<8>(out, ds, n, run, d);
                runRibbon<12>(out, ds, n, run, d);
                runRibbon<16>(out, ds, n, run, d);
            }
        }
    }
    std::cout << "Done: results/results_ribbon.csv\n";
}
