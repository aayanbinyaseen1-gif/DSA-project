#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <vector>
#include "../Aayan_Bin_Yaseen/LinkedList.h"

// =============================================================
//  Hash Table with Separate Chaining
//  Key   : an integer ID (e.g. donor 101)
//  Hash  : h(key) = key mod TABLE_SIZE
//  Each bucket is a linked list, so two keys that land in the
//  same bucket (a "collision") are simply chained together.
//
//  Used for: donors and organisations, looked up by ID.
//  Average lookup time: O(1)
// =============================================================

template <typename T>
class HashTable {
public:
    static const int TABLE_SIZE = 7;   // small prime so you can see collisions

    struct Entry {
        int key;
        T value;
    };

private:
    LinkedList<Entry> buckets[TABLE_SIZE];
    int count;

public:
    HashTable() : count(0) {}

    int hash(int key) const {
        int index = key % TABLE_SIZE;
        if (index < 0) index += TABLE_SIZE;   // safety for negative keys
        return index;
    }

    // Returns a pointer to the stored value, or nullptr if not found.
    T* find(int key) {
        ListNode<Entry>* cur = buckets[hash(key)].getHead();
        while (cur != nullptr) {
            if (cur->data.key == key) return &cur->data.value;
            cur = cur->next;
        }
        return nullptr;
    }

    // Same search, but also counts how many nodes we had to check.
    bool lookup(int key, int& comparisons) const {
        comparisons = 0;
        ListNode<Entry>* cur = buckets[hash(key)].getHead();
        while (cur != nullptr) {
            comparisons++;
            if (cur->data.key == key) return true;
            cur = cur->next;
        }
        return false;
    }

    bool contains(int key) { return find(key) != nullptr; }

    // Insert a new key, or update it if it already exists.
    void insert(int key, const T& value) {
        T* existing = find(key);
        if (existing != nullptr) {
            *existing = value;
            return;
        }
        Entry entry;
        entry.key = key;
        entry.value = value;
        buckets[hash(key)].pushBack(entry);
        count++;
    }

    // Every value in the table (bucket by bucket)
    std::vector<T> getAll() const {
        std::vector<T> result;
        for (int b = 0; b < TABLE_SIZE; b++) {
            for (ListNode<Entry>* cur = buckets[b].getHead(); cur != nullptr; cur = cur->next) {
                result.push_back(cur->data.value);
            }
        }
        return result;
    }

    // Keys stored in one bucket, in chain order (for the UI picture)
    std::vector<int> keysInBucket(int b) const {
        std::vector<int> keys;
        for (ListNode<Entry>* cur = buckets[b].getHead(); cur != nullptr; cur = cur->next) {
            keys.push_back(cur->data.key);
        }
        return keys;
    }

    int size() const { return count; }

    void clear() {
        for (int b = 0; b < TABLE_SIZE; b++) buckets[b].clear();
        count = 0;
    }
};

#endif
