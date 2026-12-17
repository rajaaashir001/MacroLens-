#pragma once
// Stack.h
// A stack (LIFO) written by hand with linked nodes (no std::stack).
// Used for: Undo of data changes.

template <typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* top;
    int count;

public:
    Stack() : top(nullptr), count(0) {}
    ~Stack() { clear(); }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    // Push on top. O(1).
    void push(const T& value) {
        Node* n = new Node(value);
        n->next = top;
        top = n;
        count++;
    }

    // Remove the top item and give it back in 'out'. O(1).
    bool pop(T& out) {
        if (top == nullptr) return false;
        Node* n = top;
        out = n->data;
        top = n->next;
        delete n;
        count--;
        return true;
    }

    // Look at the top item without removing it. O(1).
    bool peek(T& out) const {
        if (top == nullptr) return false;
        out = top->data;
        return true;
    }

    bool isEmpty() const { return top == nullptr; }
    int size() const { return count; }

    void clear() {
        T dummy;
        while (pop(dummy)) {}
    }
};
