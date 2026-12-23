#ifndef QUEUE_H
#define QUEUE_H

#include <vector>
#include <stdexcept>

// =============================================================
//  Queue (First In, First Out) built from linked nodes
//  Used for: organisations' food requests. The request that
//  arrived first is served first.
// =============================================================

template <typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* frontNode;   // we remove from here
    Node* rearNode;    // we add here
    int count;

public:
    Queue() : frontNode(nullptr), rearNode(nullptr), count(0) {}
    ~Queue() { clear(); }

    // A queue is never copied in this project, so we simply forbid it.
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    // O(1): join at the rear
    void enqueue(const T& value) {
        Node* node = new Node(value);
        if (rearNode == nullptr) {
            frontNode = rearNode = node;
        } else {
            rearNode->next = node;
            rearNode = node;
        }
        count++;
    }

    // O(1): leave from the front. Nobody can leave an empty queue.
    T dequeue() {
        if (frontNode == nullptr) throw std::underflow_error("dequeue on an empty queue");
        Node* oldFront = frontNode;
        T value = oldFront->data;
        frontNode = frontNode->next;
        if (frontNode == nullptr) rearNode = nullptr;
        delete oldFront;
        count--;
        return value;
    }

    T& front() {
        if (frontNode == nullptr) throw std::underflow_error("front of an empty queue");
        return frontNode->data;
    }
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    void clear() {
        while (!isEmpty()) dequeue();
    }

    // Front-to-rear copy of the queue (for showing it in the UI)
    std::vector<T> toVector() const {
        std::vector<T> result;
        for (Node* cur = frontNode; cur != nullptr; cur = cur->next) {
            result.push_back(cur->data);
        }
        return result;
    }
};

#endif
