#pragma once
// MinHeap.h
// Binary min-heap written by hand. The heap is stored in an array:
// the parent of position i is (i-1)/2, the children are 2i+1 and 2i+2.
// The comparison function decides which item is the "smallest" (comes first).
// Used for: top-K years (keep a heap of size K, remove the smallest each time).


template <typename T>
class MinHeap {
private:
    DynamicArray<T> items;
    bool (*before)(const T&, const T&);   // returns true if the first item must come before the second

    void swapItems(int a, int b) {
        T temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            comparisons++;
            if (before(items[i], items[parent])) {
                swapItems(i, parent);
                i = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(int i) {
        int n = items.size();
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;
            if (left < n) {
                comparisons++;
                if (before(items[left], items[smallest])) smallest = left;
            }
            if (right < n) {
                comparisons++;
                if (before(items[right], items[smallest])) smallest = right;
            }
            if (smallest == i) break;
            swapItems(i, smallest);
            i = smallest;
        }
    }

public:
    long comparisons;

    MinHeap(bool (*cmp)(const T&, const T&)) : before(cmp), comparisons(0) {}

    // O(log n)
    void insert(const T& value) {
        items.push_back(value);
        siftUp(items.size() - 1);
    }

    // Removes the smallest item and gives it back in 'out'. O(log n)
    bool extractMin(T& out) {
        if (items.isEmpty()) return false;
        out = items[0];
        items[0] = items[items.size() - 1];
        items.removeAt(items.size() - 1);
        if (!items.isEmpty()) siftDown(0);
        return true;
    }

    // O(1)
    bool peek(T& out) {
        if (items.isEmpty()) return false;
        out = items[0];
        return true;
    }

    int size() const { return items.size(); }
    bool isEmpty() const { return items.isEmpty(); }

    // The array form, for showing the heap in the DSA Lab.
    T& itemAt(int i) { return items[i]; }
};
