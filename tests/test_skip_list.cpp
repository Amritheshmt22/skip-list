// Tests for the skip list. A CHECK macro and a main() that counts failures,
// so the build stays one command with no framework to install.
#include <algorithm>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "skip_list.hpp"

static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " \
                      << #cond << "\n";                                 \
            ++failures;                                                 \
        }                                                               \
    } while (0)

void test_insert_and_find() {
    skiplist::SkipList<int, std::string> list;
    CHECK(list.insert(5, "five"));
    CHECK(list.insert(1, "one"));
    CHECK(list.insert(9, "nine"));
    CHECK(list.size() == 3);

    const std::string* found = list.find(5);
    CHECK(found != nullptr && *found == "five");
    CHECK(list.contains(1));
    CHECK(!list.contains(7));
    CHECK(list.find(7) == nullptr);
}

void test_entries_are_sorted() {
    skiplist::SkipList<int, int> list;
    for (int key : {7, 3, 9, 1, 5}) {
        list.insert(key, key * 10);
    }
    auto entries = list.entries();
    CHECK(entries.size() == 5);
    CHECK(std::is_sorted(entries.begin(), entries.end(),
                         [](const auto& a, const auto& b) { return a.first < b.first; }));
    CHECK(entries.front().first == 1);
    CHECK(entries.back().first == 9);
}

void test_duplicate_replaces() {
    skiplist::SkipList<int, std::string> list;
    CHECK(list.insert(1, "first"));
    CHECK(!list.insert(1, "second"));  // not a new key
    CHECK(list.size() == 1);
    const std::string* found = list.find(1);
    CHECK(found != nullptr && *found == "second");
}

void test_erase() {
    skiplist::SkipList<int, int> list;
    for (int i = 0; i < 10; ++i) {
        list.insert(i, i);
    }
    CHECK(list.erase(4));
    CHECK(!list.contains(4));
    CHECK(list.size() == 9);
    CHECK(!list.erase(4));  // already gone
    CHECK(!list.erase(100));
    // The neighbours must still be reachable through every level.
    CHECK(list.contains(3));
    CHECK(list.contains(5));
}

void test_erase_everything() {
    skiplist::SkipList<int, int> list;
    for (int i = 0; i < 50; ++i) {
        list.insert(i, i);
    }
    for (int i = 0; i < 50; ++i) {
        CHECK(list.erase(i));
    }
    CHECK(list.empty());
    CHECK(list.size() == 0);
    CHECK(list.entries().empty());
}

void test_empty_list() {
    skiplist::SkipList<int, int> list;
    CHECK(list.empty());
    CHECK(!list.contains(1));
    CHECK(!list.erase(1));
    CHECK(list.find(1) == nullptr);
}

void test_matches_std_map_under_random_operations() {
    // The strongest test here: run the same 20,000 random operations against a
    // std::map and against the skip list, and require identical results.
    skiplist::SkipList<int, int> list;
    std::map<int, int> reference;
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> keyDist(0, 500);
    std::uniform_int_distribution<int> opDist(0, 99);

    for (int i = 0; i < 20000; ++i) {
        const int key = keyDist(rng);
        const int op = opDist(rng);
        if (op < 50) {  // insert
            list.insert(key, i);
            reference[key] = i;
        } else if (op < 80) {  // erase
            const bool erased = list.erase(key);
            const bool expected = reference.erase(key) > 0;
            CHECK(erased == expected);
        } else {  // find
            const int* found = list.find(key);
            auto it = reference.find(key);
            CHECK((found == nullptr) == (it == reference.end()));
            if (found != nullptr && it != reference.end()) {
                CHECK(*found == it->second);
            }
        }
        CHECK(list.size() == reference.size());
    }

    auto entries = list.entries();
    CHECK(entries.size() == reference.size());
    std::size_t i = 0;
    for (const auto& [key, value] : reference) {
        CHECK(entries[i].first == key);
        CHECK(entries[i].second == value);
        ++i;
    }
}

void test_many_keys_are_all_findable() {
    skiplist::SkipList<int, int> list;
    constexpr int kCount = 50000;
    for (int i = 0; i < kCount; ++i) {
        list.insert(i * 3, i);
    }
    CHECK(list.size() == kCount);
    bool allFound = true;
    for (int i = 0; i < kCount; ++i) {
        if (!list.contains(i * 3)) {
            allFound = false;
        }
    }
    CHECK(allFound);
    CHECK(!list.contains(1));  // a key that was never inserted
}

int main() {
    test_insert_and_find();
    test_entries_are_sorted();
    test_duplicate_replaces();
    test_erase();
    test_erase_everything();
    test_empty_list();
    test_matches_std_map_under_random_operations();
    test_many_keys_are_all_findable();

    if (failures == 0) {
        std::cout << "all tests passed\n";
        return 0;
    }
    std::cerr << failures << " check(s) failed\n";
    return 1;
}
