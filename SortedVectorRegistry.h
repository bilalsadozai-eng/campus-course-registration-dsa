#ifndef SORTED_VECTOR_REGISTRY_H
#define SORTED_VECTOR_REGISTRY_H

#include "Registration.h"

#include <algorithm>
#include <vector>

// Approach B: keys kept in ascending order inside a contiguous std::vector.
// Lookup uses std::lower_bound (O(log n)). Insert and erase shift the tail (O(n)).
class SortedVectorRegistry final : public IRegistrationSystem {
private:
    // Functor that counts every key comparison made by std::lower_bound.
    struct CountingLess {
        size_t* counter;
        bool operator()(uint64_t a, uint64_t b) const {
            ++*counter;
            return a < b;
        }
    };

public:
    SortedVectorRegistry() = default;

    bool enroll(uint64_t key) override {
        auto it = std::lower_bound(data_.begin(), data_.end(), key, CountingLess{&ops_});
        if (it != data_.end() && *it == key) {
            return false;  // already enrolled
        }
        data_.insert(it, key);  // shifts the tail right: O(n) worst case
        return true;
    }

    bool drop(uint64_t key) override {
        auto it = std::lower_bound(data_.begin(), data_.end(), key, CountingLess{&ops_});
        if (it == data_.end() || *it != key) {
            return false;
        }
        data_.erase(it);  // shifts the tail left: O(n) worst case
        return true;
    }

    bool isEnrolled(uint64_t key) const override {
        auto it = std::lower_bound(data_.cbegin(), data_.cend(), key, CountingLess{&ops_});
        return it != data_.cend() && *it == key;
    }

    size_t size() const override { return data_.size(); }

    // Formula: capacity() * sizeof(uint64_t). Capacity, not size, is what is actually allocated.
    size_t estimatedMemoryBytes() const override { return data_.capacity() * sizeof(uint64_t); }

    void clear() override {
        data_.clear();
        data_.shrink_to_fit();
    }

    std::string name() const override { return "SortedVector"; }

    size_t operationCount() const override { return ops_; }

    void resetOperationCount() override { ops_ = 0; }

private:
    std::vector<uint64_t> data_;
    mutable size_t ops_ = 0;
};

#endif // SORTED_VECTOR_REGISTRY_H
