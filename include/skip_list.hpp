// A skip list: a sorted map built from linked lists at several levels.
//
// The idea is a shortcut through a linked list. Level 0 contains every node in
// order. Level 1 contains a random subset (about a quarter), level 2 a quarter
// of those, and so on. A search starts at the top level and drops down when it
// overshoots, so it skips most of the list instead of walking it - O(log n)
// expected, like a balanced tree, but with no rotations and no rebalancing.
//
// Where it earns its place: concurrent implementations. Inserting into a skip
// list only touches the neighbours of the new node, so a lock per level (or
// even a lock-free version) is practical, which is why Redis sorted sets and
// several databases use one instead of a red-black tree.
#pragma once

#include <cstddef>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace skiplist {

template <typename Key, typename Value>
class SkipList {
public:
    static constexpr int kMaxLevel = 16;
    static constexpr double kProbability = 0.25;

    explicit SkipList(unsigned seed = 42)
        : head_(new Node(Key{}, Value{}, kMaxLevel)), level_(1), size_(0), rng_(seed) {}

    ~SkipList() {
        Node* node = head_;
        while (node != nullptr) {
            Node* next = node->next[0];
            delete node;
            node = next;
        }
    }

    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    // Inserts or overwrites. Returns true when a new key was added.
    bool insert(const Key& key, const Value& value) {
        std::vector<Node*> update(kMaxLevel, head_);
        Node* current = findGreaterOrEqual(key, &update);

        if (current != nullptr && current->key == key) {
            current->value = value;  // overwrite in place
            return false;
        }

        const int level = randomLevel();
        Node* node = new Node(key, value, level);
        for (int i = 0; i < level; ++i) {
            node->next[i] = update[i]->next[i];
            update[i]->next[i] = node;
        }
        if (level > level_) {
            level_ = level;
        }
        ++size_;
        return true;
    }

    // Returns the value for a key, or nullptr when absent.
    const Value* find(const Key& key) const {
        Node* current = findGreaterOrEqual(key, nullptr);
        if (current != nullptr && current->key == key) {
            return &current->value;
        }
        return nullptr;
    }

    bool contains(const Key& key) const { return find(key) != nullptr; }

    bool erase(const Key& key) {
        std::vector<Node*> update(kMaxLevel, head_);
        Node* current = findGreaterOrEqual(key, &update);
        if (current == nullptr || current->key != key) {
            return false;
        }
        for (int i = 0; i < level_; ++i) {
            if (update[i]->next[i] == current) {
                update[i]->next[i] = current->next[i];
            }
        }
        delete current;
        while (level_ > 1 && head_->next[level_ - 1] == nullptr) {
            --level_;
        }
        --size_;
        return true;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Every entry in key order.
    std::vector<std::pair<Key, Value>> entries() const {
        std::vector<std::pair<Key, Value>> out;
        out.reserve(size_);
        for (Node* node = head_->next[0]; node != nullptr; node = node->next[0]) {
            out.emplace_back(node->key, node->value);
        }
        return out;
    }

private:
    struct Node {
        Key key;
        Value value;
        std::vector<Node*> next;

        Node(const Key& k, const Value& v, int level) : key(k), value(v), next(level, nullptr) {}
    };

    // Walks down the levels and returns the first node with key >= target.
    // When `update` is given it is filled with the last node visited on each
    // level, which is exactly where a new node's pointers have to be spliced in.
    Node* findGreaterOrEqual(const Key& key, std::vector<Node*>* update) const {
        Node* current = head_;
        for (int level = level_ - 1; level >= 0; --level) {
            while (current->next[level] != nullptr && current->next[level]->key < key) {
                current = current->next[level];
            }
            if (update != nullptr) {
                (*update)[level] = current;
            }
        }
        return current->next[0];
    }

    // Coin flips decide how tall a node is: a quarter of nodes reach level 1,
    // a sixteenth reach level 2, and so on. That is what keeps the structure
    // balanced in expectation without any rebalancing code.
    int randomLevel() {
        int level = 1;
        while (level < kMaxLevel && std::uniform_real_distribution<double>(0.0, 1.0)(rng_) < kProbability) {
            ++level;
        }
        return level;
    }

    Node* head_;
    int level_ = 1;
    std::size_t size_;
    std::mt19937 rng_;
};

}  // namespace skiplist
