#pragma once
#include <cmath>
#include <random>
#include <vector>
#include "hash.h"

class CuckooFilter {
    static const int SLOTS = 4;
    static const int MAX_KICKS = 500;

    std::vector<uint64_t> data;
    uint64_t numBuckets;
    int fpBits;
    uint64_t mask;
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

    uint64_t altBucket(uint64_t b, uint64_t fp) const {
        return (mix64(fp) % numBuckets + numBuckets - b) % numBuckets;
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
        for (int s = 0; s < SLOTS; s++)
            if (getSlot(b, s) == fp) return true;
        return false;
    }

public:
    CuckooFilter(size_t n, int fpBits, double load = 0.94) : fpBits(fpBits), rng(1) {
        numBuckets = (uint64_t)std::ceil(n / (SLOTS * load));
        mask = (1ULL << fpBits) - 1;
        data.assign((numBuckets * SLOTS * fpBits + 63) / 64, 0);
    }

    bool insert(uint64_t key) {
        if (victimFp != 0) return false;   // filter is full

        uint64_t h = mix64(key);
        uint64_t fp = (h >> 32) % mask + 1;   // 0 means empty
        uint64_t b = h % numBuckets;

        if (addToBucket(b, fp) || addToBucket(altBucket(b, fp), fp)) return true;

        for (int i = 0; i < MAX_KICKS; i++) {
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
        uint64_t fp = (h >> 32) % mask + 1;
        uint64_t b1 = h % numBuckets;
        uint64_t b2 = altBucket(b1, fp);

        if (inBucket(b1, fp) || inBucket(b2, fp)) return true;
        return fp == victimFp && (b1 == victimBucket || b2 == victimBucket);
    }

    size_t sizeInBytes() const { return data.size() * 8; }
};
