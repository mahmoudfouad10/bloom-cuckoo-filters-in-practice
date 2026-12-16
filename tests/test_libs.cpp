#include <iostream>
#include "keys.h"
#include "bloom/bloom.h"
#include "cuckoo/cuckoofilter.h"
#include "xorfilter/xorfilter.h"

template <class Add, class Has>
void check(const char* name, const Dataset& d, Add add, Has has, size_t bytes) {
    add();
    size_t falseNeg = 0, falsePos = 0;
    for (uint64_t k : d.positive) if (!has(k)) falseNeg++;
    for (uint64_t k : d.negative) if (has(k)) falsePos++;
    std::cout << name << " falseNeg=" << falseNeg
              << " FPR=" << 100.0 * falsePos / d.negative.size() << "%"
              << " bits/key=" << 8.0 * bytes / d.positive.size() << "\n";
}

int main() {
    size_t n = 1000000;
    Dataset d = makeRandomKeys(n, 42);

    bloomfilter::BloomFilter<uint64_t, 12, false> bf(n);
    check("lib_bloom ", d, [&] { for (uint64_t k : d.positive) bf.Add(k); },
          [&](uint64_t k) { return bf.Contain(k) == bloomfilter::Ok; }, bf.SizeInBytes());

    cuckoofilter::CuckooFilter<uint64_t, 12> cf(n);
    size_t failed = 0;
    check("lib_cuckoo", d, [&] { for (uint64_t k : d.positive) if (cf.Add(k) != cuckoofilter::Ok) failed++; },
          [&](uint64_t k) { return cf.Contain(k) == cuckoofilter::Ok; }, cf.SizeInBytes());
    std::cout << "lib_cuckoo failed=" << failed << "\n";

    xorfilter::XorFilter<uint64_t, uint8_t> xf(n);
    check("lib_xor8  ", d, [&] { xf.AddAll(d.positive, 0, n); },
          [&](uint64_t k) { return xf.Contain(k) == xorfilter::Ok; }, xf.SizeInBytes());
}
