#pragma once
// Queue.h
// A queue (FIFO) written by hand with linked nodes (no std::queue).
// Used for: CSV rows waiting to be validated before they are loaded.

template <typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* front;
    Node* back;
    int count;

public:
    Queue() : front(nullptr), back(nullptr), count(0) {}
    ~Queue() { clear(); }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    // Add at the back. O(1).
    void enqueue(const T& value) {
        Node* n = new Node(value);
        if (back == nullptr) {
            front = n;
            back = n;
        } else {
            back->next = n;
            back = n;
        }
        count++;
    }

    // Remove from the front and give it back in 'out'. O(1).
    bool dequeue(T& out) {
        if (front == nullptr) return false;
        Node* n = front;
        out = n->data;
        front = n->next;
        if (front == nullptr) back = nullptr;
        delete n;
        count--;
        return true;
    }

    // Look at the front item. O(1).
    bool peekFront(T& out) const {
        if (front == nullptr) return false;
        out = front->data;
        return true;
    }

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    void clear() {
        T dummy;
        while (dequeue(dummy)) {}
    }
};
