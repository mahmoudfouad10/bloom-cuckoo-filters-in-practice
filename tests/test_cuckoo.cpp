#include <iostream>
#include "keys.h"
#include "cuckoo.h"

int main() {
    size_t sizes[] = {100000, 500000, 1000000};
    int fpBits = 12;

    for (size_t n : sizes) {
        Dataset d = makeRandomKeys(n, 42);
        CuckooFilter f(n, fpBits);

        size_t failed = 0, falseNeg = 0, falsePos = 0;
        for (uint64_t key : d.positive)
            if (!f.insert(key)) failed++;
        for (uint64_t key : d.positive)
            if (!f.contains(key)) falseNeg++;
        for (uint64_t key : d.negative)
            if (f.contains(key)) falsePos++;

        // 2 buckets * 4 slots, 94% full
        double theory = 8 * 0.94 / ((1 << fpBits) - 1);

        std::cout << "n=" << n
                  << " failed=" << failed
                  << " falseNeg=" << falseNeg
                  << " FPR=" << 100.0 * falsePos / n << "%"
                  << " theory=" << 100 * theory << "%"
                  << " bits/key=" << 8.0 * f.sizeInBytes() / n << "\n";
    }
}
