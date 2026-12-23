#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <vector>
#include <stdexcept>

// =============================================================
//  Singly Linked List
//  Used for: hash table chains, graph adjacency lists,
//  delivery history, spoiled food and the activity log.
// =============================================================

template <typename T>
struct ListNode {
    T data;
    ListNode<T>* next;

    ListNode(const T& value) : data(value), next(nullptr) {}
};

template <typename T>
class LinkedList {
private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;

    void copyFrom(const LinkedList& other) {
        for (ListNode<T>* cur = other.head; cur != nullptr; cur = cur->next) {
            pushBack(cur->data);
        }
    }

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    // Copy constructor and assignment make a "deep copy" (new nodes),
    // so two lists never share the same nodes.
    LinkedList(const LinkedList& other) : head(nullptr), tail(nullptr), count(0) {
        copyFrom(other);
    }

    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    ~LinkedList() { clear(); }

    // O(1): add a node at the start
    void pushFront(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        node->next = head;
        head = node;
        if (tail == nullptr) tail = node;
        count++;
    }

    // O(1): add a node at the end (we keep a tail pointer)
    void pushBack(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        if (head == nullptr) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        count++;
    }

    // O(1): remove the first node and return its value.
    // An empty list has no first node, so that is an error.
    T popFront() {
        if (head == nullptr) throw std::underflow_error("popFront on an empty list");
        ListNode<T>* oldHead = head;
        T value = oldHead->data;
        head = head->next;
        if (head == nullptr) tail = nullptr;
        delete oldHead;
        count--;
        return value;
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
    ListNode<T>* getHead() const { return head; }

    void clear() {
        while (!isEmpty()) popFront();
    }

    // Copies the values into a vector (handy for printing / JSON)
    std::vector<T> toVector() const {
        std::vector<T> result;
        for (ListNode<T>* cur = head; cur != nullptr; cur = cur->next) {
            result.push_back(cur->data);
        }
        return result;
    }
};

#endif
