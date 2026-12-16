#pragma once
#include <cmath>
#include <vector>
#include "hash.h"

class BloomFilter {
    std::vector<uint64_t> bits;
    uint64_t m;
    int k;

public:
    BloomFilter(size_t n, double bitsPerKey) {
        m = (uint64_t)(n * bitsPerKey);
        k = (int)std::round(bitsPerKey * std::log(2.0));
        if (k < 1) k = 1;
        bits.assign((m + 63) / 64, 0);
    }

    void insert(uint64_t key) {
        uint64_t h1 = mix64(key);
        uint64_t h2 = mix64(h1);
        for (int i = 0; i < k; i++) {
            uint64_t pos = (h1 + i * h2) % m;
            bits[pos / 64] |= 1ULL << (pos % 64);
        }
    }

    bool contains(uint64_t key) const {
        uint64_t h1 = mix64(key);
        uint64_t h2 = mix64(h1);
        for (int i = 0; i < k; i++) {
            uint64_t pos = (h1 + i * h2) % m;
            if (!(bits[pos / 64] & (1ULL << (pos % 64)))) return false;
        }
        return true;
    }

    size_t sizeInBytes() const { return bits.size() * 8; }
    int numHashes() const { return k; }
};
