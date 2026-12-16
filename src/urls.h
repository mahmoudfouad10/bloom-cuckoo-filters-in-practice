#pragma once
#include <fstream>
#include <string>
#include "keys.h"
#include "hash.h"

// FNV-1a then mix
inline uint64_t hashString(const std::string& s) {
    uint64_t h = 14695981039346656037ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return mix64(h);
}

// Tranco file lines look like: rank,domain
inline std::vector<std::string> loadUrls(const std::string& path, size_t count) {
    std::ifstream in(path);
    std::vector<std::string> domains, urls;
    std::string line;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t comma = line.find(',');
        if (comma != std::string::npos) domains.push_back(line.substr(comma + 1));
    }

    const char* pages[] = {"/", "/about", "/login", "/search"};
    for (const char* page : pages)
        for (const std::string& d : domains) {
            if (urls.size() == count) return urls;
            urls.push_back("https://" + d + page);
        }
    return urls;
}

inline Dataset makeUrlKeys(const std::vector<std::string>& urls, size_t n, uint64_t seed) {
    Dataset d;
    if (urls.size() < 2 * n) return d;

    std::vector<uint64_t> keys;
    for (const std::string& u : urls) keys.push_back(hashString(u));

    std::mt19937_64 rng(seed);
    for (size_t i = keys.size() - 1; i > 0; i--)
        std::swap(keys[i], keys[rng() % (i + 1)]);

    d.positive.assign(keys.begin(), keys.begin() + n);
    d.negative.assign(keys.begin() + n, keys.begin() + 2 * n);
    return d;
}
