#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <vector>
#include <stdexcept>
#include <utility>   // std::swap

// =============================================================
//  Min-Heap (stored in an array / vector)
//  The smallest element is always at index 0.
//
//  For index i:   parent = (i - 1) / 2
//                 left   = 2 * i + 1
//                 right  = 2 * i + 2
//
//  Used for:
//   1. Food inventory  -> food closest to expiry is on top.
//   2. Dijkstra        -> the closest unvisited place is on top.
//
//  T must have an operator< (that decides what "smaller" means).
// =============================================================

template <typename T>
class MinHeap {
private:
    std::vector<T> heap;

    int parent(int i) const { return (i - 1) / 2; }
    int left(int i) const { return 2 * i + 1; }
    int right(int i) const { return 2 * i + 2; }

    // Move a new element up until its parent is smaller
    void heapifyUp(int i) {
        while (i > 0 && heap[i] < heap[parent(i)]) {
            std::swap(heap[i], heap[parent(i)]);
            i = parent(i);
        }
    }

    // Move the root down until both children are bigger
    void heapifyDown(int i) {
        int n = (int)heap.size();
        while (true) {
            int smallest = i;
            int l = left(i);
            int r = right(i);

            if (l < n && heap[l] < heap[smallest]) smallest = l;
            if (r < n && heap[r] < heap[smallest]) smallest = r;

            if (smallest == i) break;   // heap property holds
            std::swap(heap[i], heap[smallest]);
            i = smallest;
        }
    }

public:
    // O(log n)
    void insert(const T& value) {
        heap.push_back(value);
        heapifyUp((int)heap.size() - 1);
    }

    // O(log n): remove and return the smallest element.
    // An empty heap has no smallest element, so that is an error.
    T extractMin() {
        if (heap.empty()) throw std::underflow_error("extractMin on an empty heap");
        T minValue = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) heapifyDown(0);
        return minValue;
    }

    // O(1)
    const T& peek() const {
        if (heap.empty()) throw std::underflow_error("peek on an empty heap");
        return heap[0];
    }

    bool isEmpty() const { return heap.empty(); }
    int size() const { return (int)heap.size(); }
    void clear() { heap.clear(); }

    // The raw array, in heap order (used to draw the heap as a tree)
    const std::vector<T>& getArray() const { return heap; }
};

#endif
