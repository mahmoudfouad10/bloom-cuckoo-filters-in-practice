#include <iostream>
#include "keys.h"
#include "bloom.h"

int main() {
    size_t sizes[] = {100000, 500000, 1000000};
    double bitsPerKey = 10;

    for (size_t n : sizes) {
        Dataset d = makeRandomKeys(n, 42);
        BloomFilter f(n, bitsPerKey);
        for (uint64_t key : d.positive) f.insert(key);

        size_t falseNeg = 0, falsePos = 0;
        for (uint64_t key : d.positive)
            if (!f.contains(key)) falseNeg++;
        for (uint64_t key : d.negative)
            if (f.contains(key)) falsePos++;

        int k = f.numHashes();
        double theory = std::pow(1 - std::exp(-k / bitsPerKey), k);

        std::cout << "n=" << n
                  << " k=" << k
                  << " falseNeg=" << falseNeg
                  << " FPR=" << 100.0 * falsePos / n << "%"
                  << " theory=" << 100 * theory << "%"
                  << " bits/key=" << 8.0 * f.sizeInBytes() / n << "\n";
    }
}
