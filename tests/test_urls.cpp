#include <iostream>
#include "urls.h"

int main() {
    std::vector<std::string> urls = loadUrls("data/top-1m.csv", 4000000);
    std::cout << "urls=" << urls.size() << "\n";
    if (urls.size() < 4000000) {
        std::cout << "data/top-1m.csv missing or too small\n";
        return 1;
    }

    size_t sizes[] = {100000, 200000, 500000, 1000000, 2000000};
    size_t total = 0;
    for (size_t n : sizes) {
        for (uint64_t seed = 42; seed <= 46; seed++) {
            Dataset d = makeUrlKeys(urls, n, seed);

            std::unordered_set<uint64_t> pos(d.positive.begin(), d.positive.end());
            size_t overlap = 0;
            for (uint64_t k : d.negative)
                if (pos.count(k)) overlap++;
            total += overlap;

            std::cout << "n=" << n << " seed=" << seed
                      << " positive=" << pos.size()
                      << " negative=" << d.negative.size()
                      << " overlap=" << overlap << "\n";
        }
    }
    std::cout << (total == 0 ? "PASSED" : "FAILED") << "\n";
    return total == 0 ? 0 : 1;
}
