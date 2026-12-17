#pragma once
// LinkedList.h
// A singly linked list written by hand (no std::list).
// Used for: the sector entries under each GDP component, the basket, and the history.

template <typename T>
class LinkedList {
public:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

private:
    Node* head;
    Node* tail;
    int count;

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    ~LinkedList() { clear(); }

    // Copying is disabled so two lists can never delete the same nodes.
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    // Insert at the front. O(1).
    void insertFront(const T& value) {
        Node* n = new Node(value);
        n->next = head;
        head = n;
        if (tail == nullptr) tail = n;
        count++;
    }

    // Insert at the back. O(1) because we keep a tail pointer.
    void insertBack(const T& value) {
        Node* n = new Node(value);
        if (tail == nullptr) {
            head = n;
            tail = n;
        } else {
            tail->next = n;
            tail = n;
        }
        count++;
    }

    // Remove the node at a position (0 = first). O(n).
    bool removeAt(int index) {
        if (index < 0 || index >= count) return false;
        Node* toDelete;
        if (index == 0) {
            toDelete = head;
            head = head->next;
            if (head == nullptr) tail = nullptr;
        } else {
            Node* before = head;
            for (int i = 0; i < index - 1; i++) before = before->next;
            toDelete = before->next;
            before->next = toDelete->next;
            if (toDelete == tail) tail = before;
        }
        delete toDelete;
        count--;
        return true;
    }

    // Get the data at a position. O(n). The index must be valid.
    T& get(int index) {
        Node* current = head;
        for (int i = 0; i < index; i++) current = current->next;
        return current->data;
    }

    Node* first() { return head; }   // for traversal: for (Node* p = list.first(); p; p = p->next)
    int size() const { return count; }
    bool isEmpty() const { return count == 0; }

    void clear() {
        Node* current = head;
        while (current != nullptr) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        head = nullptr;
        tail = nullptr;
        count = 0;
    }
};
