#pragma once
// Searching.h
// Searching algorithms written by hand (no std::find, no std::binary_search).


// Linear search: check every item from the start. O(n). Works on any data.
// Returns the index, or -1 if not found. 'steps' counts the comparisons.
template <typename T>
int linearSearch(DynamicArray<T>& a, const T& key, long& steps) {
    steps = 0;
    for (int i = 0; i < a.size(); i++) {
        steps++;
        if (a[i] == key) return i;
    }
    return -1;
}

// Binary search: look at the middle, then keep only the half that can hold the key. O(log n).
// IMPORTANT: the array must already be sorted in ascending order.
template <typename T>
int binarySearch(DynamicArray<T>& a, const T& key, long& steps) {
    steps = 0;
    int low = 0;
    int high = a.size() - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        steps++;
        if (a[mid] == key) return mid;
        if (a[mid] < key) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}
