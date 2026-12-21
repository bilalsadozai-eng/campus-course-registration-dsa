#ifndef HASH_SET_REGISTRY_H
#define HASH_SET_REGISTRY_H

#include "Registration.h"

#include <algorithm>
#include <vector>

// Approach C: custom hash set with separate chaining.
//  - Bucket count is always a power of two, so index = hash & (buckets - 1)
//    is equivalent to hash % buckets.
//  - Rehash doubles the bucket count when load factor exceeds 0.75.
//    Nodes are relinked, not reallocated.
//  - mixKeys = false: identity hash. Keys that share their low bits collide
//    (this is what the Collision-Heavy workload exposes).
//  - mixKeys = true: splitmix64 finalizer spreads keys uniformly.
//
// Compared to std::unordered_set: this version exposes chain lengths, load factor,
// rehash count, and exact memory accounting. std::unordered_set hides these
// behind the standard library's implementation.
class HashSetRegistry final : public IRegistrationSystem {
private:
    struct Node {
        uint64_t key;
        Node* next;
    };

    static constexpr size_t kInitialBuckets = 16;

public:
    explicit HashSetRegistry(bool mixKeys = false)
        : buckets_(kInitialBuckets, nullptr), mixKeys_(mixKeys) {}

    ~HashSetRegistry() override { clear(); }

    HashSetRegistry(const HashSetRegistry&) = delete;
    HashSetRegistry& operator=(const HashSetRegistry&) = delete;

    bool enroll(uint64_t key) override {
        const size_t idx = bucketIndex(key, buckets_.size());
        for (Node* cur = buckets_[idx]; cur != nullptr; cur = cur->next) {
            ++ops_;
            if (cur->key == key) {
                return false;
            }
        }
        buckets_[idx] = new Node{key, buckets_[idx]};  // insert at chain head
        ++count_;
        // Integer form of load factor > 0.75
        if (count_ * 4 > buckets_.size() * 3) {
            rehash(buckets_.size() * 2);
        }
        return true;
    }

    bool drop(uint64_t key) override {
        const size_t idx = bucketIndex(key, buckets_.size());
        Node* prev = nullptr;
        for (Node* cur = buckets_[idx]; cur != nullptr; prev = cur, cur = cur->next) {
            ++ops_;
            if (cur->key == key) {
                if (prev != nullptr) {
                    prev->next = cur->next;
                } else {
                    buckets_[idx] = cur->next;
                }
                delete cur;
                --count_;
                return true;
            }
        }
        return false;
    }

    bool isEnrolled(uint64_t key) const override {
        const size_t idx = bucketIndex(key, buckets_.size());
        for (const Node* cur = buckets_[idx]; cur != nullptr; cur = cur->next) {
            ++ops_;
            if (cur->key == key) {
                return true;
            }
        }
        return false;
    }

    size_t size() const override { return count_; }

    // Formula: bucketCount * sizeof(Node*) + count * sizeof(Node)
    //        = buckets * 8 + count * 16 (64-bit build).
    size_t estimatedMemoryBytes() const override {
        return buckets_.size() * sizeof(Node*) + count_ * sizeof(Node);
    }

    void clear() override {
        for (Node*& head : buckets_) {
            Node* cur = head;
            while (cur != nullptr) {
                Node* nxt = cur->next;
                delete cur;
                cur = nxt;
            }
            head = nullptr;
        }
        buckets_.assign(kInitialBuckets, nullptr);
        count_ = 0;
    }

    std::string name() const override { return mixKeys_ ? "HashSet-Mixed" : "HashSet"; }

    size_t operationCount() const override { return ops_; }

    void resetOperationCount() override { ops_ = 0; }

    // Diagnostics for the interactive demo and the viva.
    size_t bucketCount() const { return buckets_.size(); }

    double loadFactor() const {
        return static_cast<double>(count_) / static_cast<double>(buckets_.size());
    }

    size_t rehashCount() const { return rehashes_; }

    size_t longestChain() const {
        size_t best = 0;
        for (const Node* head : buckets_) {
            size_t len = 0;
            for (const Node* cur = head; cur != nullptr; cur = cur->next) {
                ++len;
            }
            best = std::max(best, len);
        }
        return best;
    }

private:
    // splitmix64 finalizer
    static uint64_t mix(uint64_t x) {
        x ^= x >> 30;
        x *= 0xbf58476d1ce4e5b9ULL;
        x ^= x >> 27;
        x *= 0x94d049bb133111ebULL;
        x ^= x >> 31;
        return x;
    }

    size_t bucketIndex(uint64_t key, size_t bucketCount) const {
        const uint64_t h = mixKeys_ ? mix(key) : key;
        return static_cast<size_t>(h & (bucketCount - 1));  // == h % bucketCount (power of 2)
    }

    void rehash(size_t newBucketCount) {
        std::vector<Node*> fresh(newBucketCount, nullptr);
        for (Node* head : buckets_) {
            Node* cur = head;
            while (cur != nullptr) {
                Node* nxt = cur->next;
                const size_t idx = bucketIndex(cur->key, newBucketCount);
                cur->next = fresh[idx];
                fresh[idx] = cur;
                cur = nxt;
            }
        }
        buckets_.swap(fresh);
        ++rehashes_;
    }

    std::vector<Node*> buckets_;
    size_t count_ = 0;
    size_t rehashes_ = 0;
    bool mixKeys_;
    mutable size_t ops_ = 0;
};

#endif // HASH_SET_REGISTRY_H
