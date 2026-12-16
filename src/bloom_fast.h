#pragma once
#include <cmath>
#include <vector>
#include "hash.h"

// maps a 64-bit hash to [0, n) without using %
inline uint64_t fastRange(uint64_t h, uint64_t n) {
    return (uint64_t)(((unsigned __int128)h * n) >> 64);
}

class BloomFast {
    std::vector<uint64_t> bits;
    uint64_t m;
    int k;

public:
    // numHashes = 0 means use the optimal k
    BloomFast(size_t n, double bitsPerKey, int numHashes = 0) {
        m = (uint64_t)(n * bitsPerKey);
        k = numHashes > 0 ? numHashes : (int)std::round(bitsPerKey * std::log(2.0));
        if (k < 1) k = 1;
        bits.assign((m + 63) / 64, 0);
    }

    void insert(uint64_t key) {
        uint64_t h = mix64(key);
        uint64_t step = mix64(h);
        for (int i = 0; i < k; i++) {
            uint64_t pos = fastRange(h, m);
            bits[pos / 64] |= 1ULL << (pos % 64);
            h += step;
        }
    }

    bool contains(uint64_t key) const {
        uint64_t h = mix64(key);
        uint64_t step = mix64(h);
        for (int i = 0; i < k; i++) {
            uint64_t pos = fastRange(h, m);
            if (!(bits[pos / 64] & (1ULL << (pos % 64)))) return false;
            h += step;
        }
        return true;
    }

    size_t sizeInBytes() const { return bits.size() * 8; }
};
