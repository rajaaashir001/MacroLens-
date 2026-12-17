#pragma once
// DynamicArray.h
// A resizable array written by hand (no std::vector).
// When the array is full, it creates a bigger array (double size) and copies the items.

template <typename T>
class DynamicArray {
private:
    T* data;
    int count;
    int capacity;
    int resizes;   // how many times the array had to grow (shown in the DSA Lab)

    void grow() {
        int newCapacity = capacity * 2;
        T* bigger = new T[newCapacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = data[i];
        }
        delete[] data;
        data = bigger;
        capacity = newCapacity;
        resizes++;
    }

public:
    DynamicArray() {
        capacity = 4;
        count = 0;
        resizes = 0;
        data = new T[capacity];
    }

    ~DynamicArray() {
        delete[] data;
    }

    // Copying is disabled so two arrays can never delete the same memory.
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    // Add at the end. O(1) amortized.
    void push_back(const T& value) {
        if (count == capacity) grow();
        data[count] = value;
        count++;
    }

    // Insert at a position. O(n) because items move to the right.
    void insertAt(int index, const T& value) {
        if (index < 0 || index > count) return;
        if (count == capacity) grow();
        for (int i = count; i > index; i--) {
            data[i] = data[i - 1];
        }
        data[index] = value;
        count++;
    }

    // Remove at a position. O(n) because items move to the left.
    void removeAt(int index) {
        if (index < 0 || index >= count) return;
        for (int i = index; i < count - 1; i++) {
            data[i] = data[i + 1];
        }
        count--;
    }

    // Index access. O(1). The index must be valid (0 to size-1).
    T& at(int index) { return data[index]; }
    T& operator[](int index) { return data[index]; }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    int getCapacity() const { return capacity; }
    int getResizes() const { return resizes; }
    void clear() { count = 0; }
};
