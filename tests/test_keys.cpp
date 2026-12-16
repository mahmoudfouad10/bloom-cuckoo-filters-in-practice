#include <iostream>
#include "keys.h"

int main() {
    size_t sizes[] = {100000, 500000, 1000000};

    for (size_t n : sizes) {
        Dataset d = makeRandomKeys(n, 42);

        // check that no negative key is in the positive set
        std::unordered_set<uint64_t> pos(d.positive.begin(), d.positive.end());
        size_t overlap = 0;
        for (uint64_t k : d.negative)
            if (pos.count(k)) overlap++;

        std::cout << "n=" << n
                  << " positive=" << pos.size()
                  << " negative=" << d.negative.size()
                  << " overlap=" << overlap
                  << " first=" << d.positive[0] << "\n";
    }
}
