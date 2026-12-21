#ifndef LINKED_LIST_REGISTRY_H
#define LINKED_LIST_REGISTRY_H

#include "Registration.h"

// Approach A: singly linked list with manual node allocation.
// Enroll performs a full duplicate scan, then inserts at the head in O(1).
// Lookup and drop are O(n).
class LinkedListRegistry final : public IRegistrationSystem {
private:
    struct Node {
        uint64_t key;
        Node* next;
    };

public:
    LinkedListRegistry() = default;

    ~LinkedListRegistry() override { clear(); }

    LinkedListRegistry(const LinkedListRegistry&) = delete;
    LinkedListRegistry& operator=(const LinkedListRegistry&) = delete;

    bool enroll(uint64_t key) override {
        for (Node* cur = head_; cur != nullptr; cur = cur->next) {
            ++ops_;
            if (cur->key == key) {
                return false;  // duplicate registration rejected
            }
        }
        head_ = new Node{key, head_};  // O(1) insert at head after the scan
        ++count_;
        return true;
    }

    bool drop(uint64_t key) override {
        Node* prev = nullptr;
        for (Node* cur = head_; cur != nullptr; prev = cur, cur = cur->next) {
            ++ops_;
            if (cur->key == key) {
                if (prev != nullptr) {
                    prev->next = cur->next;
                } else {
                    head_ = cur->next;
                }
                delete cur;
                --count_;
                return true;
            }
        }
        return false;
    }

    bool isEnrolled(uint64_t key) const override {
        for (const Node* cur = head_; cur != nullptr; cur = cur->next) {
            ++ops_;
            if (cur->key == key) {
                return true;
            }
        }
        return false;
    }

    size_t size() const override { return count_; }

    // Formula: count * sizeof(Node). On a 64-bit build sizeof(Node) = 16 bytes
    // (8-byte key + 8-byte pointer). Allocator bookkeeping is excluded.
    size_t estimatedMemoryBytes() const override { return count_ * sizeof(Node); }

    void clear() override {
        Node* cur = head_;
        while (cur != nullptr) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        head_ = nullptr;
        count_ = 0;
    }

    std::string name() const override { return "LinkedList"; }

    size_t operationCount() const override { return ops_; }

    void resetOperationCount() override { ops_ = 0; }

private:
    Node* head_ = nullptr;
    size_t count_ = 0;
    mutable size_t ops_ = 0;  // mutable so const lookups can still count probes
};

#endif // LINKED_LIST_REGISTRY_H
