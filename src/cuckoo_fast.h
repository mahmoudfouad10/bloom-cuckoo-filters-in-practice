#pragma once
#include <cmath>
#include <cstring>
#include <random>
#include <vector>
#include "bloom_fast.h"

// WHOLE_BUCKET = true checks the 4 slots together. fpBits must be 8, 12 or 16
template <bool WHOLE_BUCKET>
class CuckooFast {
    static const int SLOTS = 4;

    std::vector<uint64_t> data;
    uint64_t numBuckets;
    int fpBits, maxKicks;
    uint64_t mask, low, high;
    std::mt19937 rng;

    uint64_t victimFp = 0, victimBucket = 0;

    uint64_t getSlot(uint64_t b, int s) const {
        uint64_t pos = (b * SLOTS + s) * fpBits;
        uint64_t w = pos / 64, off = pos % 64;
        uint64_t v = data[w] >> off;
        if (off + fpBits > 64) v |= data[w + 1] << (64 - off);
        return v & mask;
    }

    void setSlot(uint64_t b, int s, uint64_t fp) {
        uint64_t pos = (b * SLOTS + s) * fpBits;
        uint64_t w = pos / 64, off = pos % 64;
        data[w] = (data[w] & ~(mask << off)) | (fp << off);
        if (off + fpBits > 64) {
            int done = 64 - off;
            data[w + 1] = (data[w + 1] & ~(mask >> done)) | (fp >> done);
        }
    }

    uint64_t fingerprint(uint64_t h) const {
        uint64_t fp = h & mask;
        return fp == 0 ? 1 : fp;   // 0 means empty
    }

    uint64_t altBucket(uint64_t b, uint64_t fp) const {
        uint64_t x = fastRange(mix64(fp), numBuckets);
        return x >= b ? x - b : x + numBuckets - b;
    }

    bool addToBucket(uint64_t b, uint64_t fp) {
        for (int s = 0; s < SLOTS; s++) {
            if (getSlot(b, s) == 0) {
                setSlot(b, s, fp);
                return true;
            }
        }
        return false;
    }

    bool inBucket(uint64_t b, uint64_t fp) const {
        if constexpr (WHOLE_BUCKET) {
            // a bucket always starts at a full byte
            uint64_t v;
            std::memcpy(&v, (const char*)data.data() + b * SLOTS * fpBits / 8, 8);
            uint64_t x = v ^ (fp * low);        // matching slot becomes 0
            return ((x - low) & ~x & high) != 0;
        } else {
            for (int s = 0; s < SLOTS; s++)
                if (getSlot(b, s) == fp) return true;
            return false;
        }
    }

public:
    CuckooFast(size_t n, int fpBits, double load = 0.94, int maxKicks = 500)
        : fpBits(fpBits), maxKicks(maxKicks), rng(1) {
        numBuckets = (uint64_t)std::ceil(n / (SLOTS * load));
        mask = (1ULL << fpBits) - 1;
        low = 0;
        for (int s = 0; s < SLOTS; s++) low |= 1ULL << (s * fpBits);
        high = low << (fpBits - 1);
        // one extra word so the 8-byte read stays inside
        data.assign((numBuckets * SLOTS * fpBits + 63) / 64 + 1, 0);
    }

    bool insert(uint64_t key) {
        if (victimFp != 0) return false;

        uint64_t h = mix64(key);
        uint64_t fp = fingerprint(h);
        uint64_t b = fastRange(h, numBuckets);

        if (addToBucket(b, fp) || addToBucket(altBucket(b, fp), fp)) return true;

        for (int i = 0; i < maxKicks; i++) {
            int s = rng() % SLOTS;
            uint64_t old = getSlot(b, s);
            setSlot(b, s, fp);
            fp = old;
            b = altBucket(b, fp);
            if (addToBucket(b, fp)) return true;
        }

        victimFp = fp;
        victimBucket = b;
        return true;
    }

    bool contains(uint64_t key) const {
        uint64_t h = mix64(key);
        uint64_t fp = fingerprint(h);
        uint64_t b1 = fastRange(h, numBuckets);
        uint64_t b2 = altBucket(b1, fp);

        if (inBucket(b1, fp) || inBucket(b2, fp)) return true;
        return fp == victimFp && (b1 == victimBucket || b2 == victimBucket);
    }

    size_t sizeInBytes() const { return data.size() * 8; }
};
