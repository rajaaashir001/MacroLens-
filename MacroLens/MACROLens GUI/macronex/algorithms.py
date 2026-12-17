"""
algorithms.py - sorting and searching algorithms written by hand (no sorted(), list.sort(), bisect...).

Every sort takes a DynamicArray and a function  less(a, b)  that is True when a must come BEFORE b.
Each one counts its comparisons and swaps in SortStats so the DSA Laboratory can compare them.
"""
from .structures import DynamicArray


class SortStats:
    def __init__(self):
        self.comparisons = 0
        self.swaps = 0


def bubble_sort(a, less, stats):
    """Swap neighbours that are in the wrong order, again and again. O(n^2)."""
    n = a.size()
    for i in range(n - 1):
        swapped = False
        for j in range(n - 1 - i):
            stats.comparisons += 1
            if less(a[j + 1], a[j]):
                t = a[j]
                a[j] = a[j + 1]
                a[j + 1] = t
                stats.swaps += 1
                swapped = True
        if not swapped:
            break


def selection_sort(a, less, stats):
    """Pick the smallest of the rest and put it in place. O(n^2)."""
    n = a.size()
    for i in range(n - 1):
        smallest = i
        for j in range(i + 1, n):
            stats.comparisons += 1
            if less(a[j], a[smallest]):
                smallest = j
        if smallest != i:
            t = a[i]
            a[i] = a[smallest]
            a[smallest] = t
            stats.swaps += 1


def insertion_sort(a, less, stats):
    """Insert each item into the sorted part on its left. O(n^2)."""
    n = a.size()
    for i in range(1, n):
        key = a[i]
        j = i - 1
        while j >= 0:
            stats.comparisons += 1
            if less(key, a[j]):
                a[j + 1] = a[j]
                stats.swaps += 1
                j -= 1
            else:
                break
        a[j + 1] = key


def _merge_parts(a, temp, lo, mid, hi, less, stats):
    i = lo
    j = mid + 1
    k = lo
    while i <= mid and j <= hi:
        stats.comparisons += 1
        # take from the left unless the right item must come first (keeps equal items in order = stable)
        if less(a[j], a[i]):
            temp[k] = a[j]
            j += 1
        else:
            temp[k] = a[i]
            i += 1
        k += 1
    while i <= mid:
        temp[k] = a[i]
        i += 1
        k += 1
    while j <= hi:
        temp[k] = a[j]
        j += 1
        k += 1
    for x in range(lo, hi + 1):
        a[x] = temp[x]
        stats.swaps += 1             # counted as a "move"


def _merge_sort_range(a, temp, lo, hi, less, stats):
    if lo >= hi:
        return
    mid = (lo + hi) // 2
    _merge_sort_range(a, temp, lo, mid, less, stats)
    _merge_sort_range(a, temp, mid + 1, hi, less, stats)
    _merge_parts(a, temp, lo, mid, hi, less, stats)


def merge_sort(a, less, stats):
    """Split in halves, sort each half, merge. O(n log n) and stable."""
    n = a.size()
    if n < 2:
        return
    temp = [None] * n
    _merge_sort_range(a, temp, 0, n - 1, less, stats)


def linear_search(a, key):
    """(index or -1, steps). O(n). Works on any data."""
    steps = 0
    for i in range(a.size()):
        steps += 1
        if a[i] == key:
            return i, steps
    return -1, steps


def binary_search(a, key):
    """(index or -1, steps). O(log n). The array MUST already be sorted ascending."""
    steps = 0
    low = 0
    high = a.size() - 1
    while low <= high:
        mid = (low + high) // 2
        steps += 1
        if a[mid] == key:
            return mid, steps
        if a[mid] < key:
            low = mid + 1
        else:
            high = mid - 1
    return -1, steps


def sort_list(items, less):
    """Merge-sort a plain Python list with the hand-written merge sort; returns a new plain list."""
    arr = DynamicArray.from_list(items)
    merge_sort(arr, less, SortStats())
    return arr.to_list()
