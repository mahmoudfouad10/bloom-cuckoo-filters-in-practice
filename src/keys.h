#pragma once
#include <cstdint>
#include <random>
#include <unordered_set>
#include <vector>

struct Dataset {
    std::vector<uint64_t> positive;
    std::vector<uint64_t> negative;
};

inline Dataset makeRandomKeys(size_t n, uint64_t seed) {
    std::mt19937_64 rng(seed);
    std::unordered_set<uint64_t> used;
    Dataset d;

    while (d.positive.size() < n) {
        uint64_t k = rng();
        if (used.insert(k).second) d.positive.push_back(k);
    }
    while (d.negative.size() < n) {
        uint64_t k = rng();
        if (used.insert(k).second) d.negative.push_back(k);
    }
    return d;
}
