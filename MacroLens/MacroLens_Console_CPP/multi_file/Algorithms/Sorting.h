#pragma once
// Sorting.h
// Sorting algorithms written by hand (no std::sort).
// Each function takes a DynamicArray and a comparison function:
//   less(a, b) is true when a must come BEFORE b.
// Each one counts comparisons and swaps in SortStats so the DSA Lab can compare them.


struct SortStats {
    long comparisons;
    long swaps;
    SortStats() : comparisons(0), swaps(0) {}
};

// Bubble sort: repeatedly swap neighbours that are in the wrong order. O(n^2)
template <typename T>
void bubbleSort(DynamicArray<T>& a, bool (*less)(const T&, const T&), SortStats& stats) {
    int n = a.size();
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            stats.comparisons++;
            if (less(a[j + 1], a[j])) {
                T temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
                stats.swaps++;
                swapped = true;
            }
        }
        if (!swapped) break;   // already sorted
    }
}

// Selection sort: pick the smallest of the rest and put it in place. O(n^2)
template <typename T>
void selectionSort(DynamicArray<T>& a, bool (*less)(const T&, const T&), SortStats& stats) {
    int n = a.size();
    for (int i = 0; i < n - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < n; j++) {
            stats.comparisons++;
            if (less(a[j], a[smallest])) smallest = j;
        }
        if (smallest != i) {
            T temp = a[i];
            a[i] = a[smallest];
            a[smallest] = temp;
            stats.swaps++;
        }
    }
}

// Insertion sort: insert each item into the sorted part on its left. O(n^2)
template <typename T>
void insertionSort(DynamicArray<T>& a, bool (*less)(const T&, const T&), SortStats& stats) {
    int n = a.size();
    for (int i = 1; i < n; i++) {
        T key = a[i];
        int j = i - 1;
        while (j >= 0) {
            stats.comparisons++;
            if (less(key, a[j])) {
                a[j + 1] = a[j];   // shift right
                stats.swaps++;
                j--;
            } else {
                break;
            }
        }
        a[j + 1] = key;
    }
}

// Merge sort: split in halves, sort each half, merge. O(n log n) and stable.
template <typename T>
void mergeParts(DynamicArray<T>& a, T* temp, int lo, int mid, int hi,
                bool (*less)(const T&, const T&), SortStats& stats) {
    int i = lo;
    int j = mid + 1;
    int k = lo;
    while (i <= mid && j <= hi) {
        stats.comparisons++;
        // take from the left unless the right item must come first (keeps equal items in order)
        if (less(a[j], a[i])) {
            temp[k] = a[j];
            j++;
        } else {
            temp[k] = a[i];
            i++;
        }
        k++;
    }
    while (i <= mid) { temp[k] = a[i]; i++; k++; }
    while (j <= hi) { temp[k] = a[j]; j++; k++; }
    for (int x = lo; x <= hi; x++) {
        a[x] = temp[x];
        stats.swaps++;   // counted as a "move"
    }
}

template <typename T>
void mergeSortRange(DynamicArray<T>& a, T* temp, int lo, int hi,
                    bool (*less)(const T&, const T&), SortStats& stats) {
    if (lo >= hi) return;
    int mid = (lo + hi) / 2;
    mergeSortRange(a, temp, lo, mid, less, stats);
    mergeSortRange(a, temp, mid + 1, hi, less, stats);
    mergeParts(a, temp, lo, mid, hi, less, stats);
}

template <typename T>
void mergeSort(DynamicArray<T>& a, bool (*less)(const T&, const T&), SortStats& stats) {
    int n = a.size();
    if (n < 2) return;
    T* temp = new T[n];
    mergeSortRange(a, temp, 0, n - 1, less, stats);
    delete[] temp;
}
