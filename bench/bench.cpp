// Compares the skip list against std::map (a red-black tree) on the same work:
// N inserts, N lookups, N erases.
#include <chrono>
#include <cstdint>
#include <iostream>
#include <map>
#include <random>
#include <vector>

#include "skip_list.hpp"

namespace {

std::vector<int> randomKeys(std::size_t count, unsigned seed = 12345) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(0, 100000000);
    std::vector<int> keys(count);
    for (auto& key : keys) {
        key = dist(rng);
    }
    return keys;
}

template <typename Map>
double run(const std::vector<int>& keys, const char* label) {
    const auto start = std::chrono::steady_clock::now();
    Map map;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        map.insert(keys[i], static_cast<int>(i));
    }
    std::size_t hits = 0;
    for (int key : keys) {
        if (map.find(key) != nullptr) {
            ++hits;
        }
    }
    for (int key : keys) {
        map.erase(key);
    }
    const double seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << label << ": " << seconds * 1000.0 << " ms total, "
              << (3.0 * static_cast<double>(keys.size())) / seconds / 1e6
              << " million ops/s (" << hits << " lookups found)\n";
    return seconds;
}

// Adapters so the same template works for std::map and the skip list.
struct StdMap {
    std::map<int, int> map;
    void insert(int k, int v) { map[k] = v; }
    const int* find(int k) {
        auto it = map.find(k);
        return it == map.end() ? nullptr : &it->second;
    }
    void erase(int k) { map.erase(k); }
};

struct SkipListMap {
    skiplist::SkipList<int, int> list;
    void insert(int k, int v) { list.insert(k, v); }
    const int* find(int k) { return list.find(k); }
    void erase(int k) { list.erase(k); }
};

}  // namespace

int main() {
    constexpr std::size_t kCount = 1000000;
    const auto keys = randomKeys(kCount);
    std::cout << kCount << " random keys: " << kCount << " inserts, "
              << kCount << " lookups, " << kCount << " erases\n";

    const double skipSeconds = run<SkipListMap>(keys, "skip list");
    const double mapSeconds = run<StdMap>(keys, "std::map ");
    std::cout << "ratio (skip list / std::map): " << skipSeconds / mapSeconds << "x\n";
    return 0;
}
