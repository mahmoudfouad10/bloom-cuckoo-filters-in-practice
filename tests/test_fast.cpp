#include <cmath>
#include <iostream>
#include <vector>
#include "keys.h"
#include "bloom_fast.h"
#include "cuckoo_fast.h"

int errors = 0;

void testBloom(const Dataset& d, double bitsPerKey) {
    BloomFast f(d.positive.size(), bitsPerKey);
    for (uint64_t k : d.positive) f.insert(k);
    for (uint64_t k : d.positive)
        if (!f.contains(k)) errors++;
}

// the two cuckoo versions build the same table, so every answer must match
void testCuckoo(const Dataset& d, int fpBits) {
    size_t n = d.positive.size();
    CuckooFast<false> slow(n, fpBits);
    CuckooFast<true> whole(n, fpBits);
    std::vector<uint64_t> inserted;

    for (uint64_t k : d.positive) {
        bool a = slow.insert(k);
        bool b = whole.insert(k);
        if (a != b) errors++;
        if (a) inserted.push_back(k);
    }
    for (uint64_t k : inserted)
        if (!slow.contains(k) || !whole.contains(k)) errors++;
    for (uint64_t k : d.negative)
        if (slow.contains(k) != whole.contains(k)) errors++;
}

int main() {
    size_t sizes[] = {1, 10, 1000, 100000, 200000, 500000, 1000000, 2000000};
    int fpConfigs[] = {8, 12, 16};

    for (size_t n : sizes) {
        for (uint64_t seed = 42; seed <= 46; seed++) {
            Dataset d = makeRandomKeys(n, seed);
            for (int fp : fpConfigs) {
                testBloom(d, fp);
                testCuckoo(d, fp);
            }
        }
        std::cout << "n=" << n << " errors=" << errors << "\n";
    }

    std::cout << (errors == 0 ? "PASSED" : "FAILED") << "\n";
    return errors == 0 ? 0 : 1;
}
