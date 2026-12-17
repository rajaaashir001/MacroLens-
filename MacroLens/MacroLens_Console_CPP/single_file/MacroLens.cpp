// ====================================================================
//  MACROLENS - Pakistan Macroeconomic Analysis & Intelligence Portal (console, C++17)
//  ONE FILE. DSA project: every data structure and algorithm is written by hand.
//  Compile:  g++ -std=c++17 MacroLens.cpp -o MacroLens
//
//  Contents (search for the "####" banners):
//    1. DATA STRUCTURES  dynamic array, linked list, stack, queue, BST, hash table, min-heap
//    2. ALGORITHMS       bubble / selection / insertion / merge sort, linear / binary search
//    3. ECONOMICS        helpers, data records, DataStore (files, undo), all formulas, tables
//    4. MENUS            GDP, Inflation, Other Analysis, Relationship,
//                        Data Management, DSA Laboratory, Reports, Formulas
//    5. main()           main menu and Exit
//  Libraries: iostream string fstream cmath ctime cstdio cstdlib (no STL containers/algorithms).
// ====================================================================
#include <iostream>
#include <string>
#include <fstream>
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstdlib>

// ######################################################################
// DATA STRUCTURES (written by hand)
// ######################################################################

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

// Bst.h
// Binary Search Tree written by hand. The key is an int (the year).
// Left child = smaller year, right child = bigger year.
// Used for: ordered year records, year-range queries, in-order tables.


template <typename T>
class Bst {
private:
    struct Node {
        int key;
        T value;
        Node* left;
        Node* right;
        Node(int k, const T& v) : key(k), value(v), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int count;

    Node* insertNode(Node* node, int key, const T& value, bool& added) {
        if (node == nullptr) {
            added = true;
            return new Node(key, value);
        }
        if (key < node->key) node->left = insertNode(node->left, key, value, added);
        else if (key > node->key) node->right = insertNode(node->right, key, value, added);
        else added = false;   // duplicate year is rejected
        return node;
    }

    // Remove has three cases: leaf, one child, two children.
    Node* removeNode(Node* node, int key, T& removed, bool& done) {
        if (node == nullptr) return nullptr;
        if (key < node->key) {
            node->left = removeNode(node->left, key, removed, done);
        } else if (key > node->key) {
            node->right = removeNode(node->right, key, removed, done);
        } else {
            done = true;
            removed = node->value;
            if (node->left == nullptr) {            // leaf or only a right child
                Node* r = node->right;
                delete node;
                return r;
            }
            if (node->right == nullptr) {           // only a left child
                Node* l = node->left;
                delete node;
                return l;
            }
            // two children: copy the smallest node of the right subtree, then remove that node
            Node* smallest = node->right;
            while (smallest->left != nullptr) smallest = smallest->left;
            node->key = smallest->key;
            node->value = smallest->value;
            T ignored;
            bool ignoredDone = false;
            node->right = removeNode(node->right, smallest->key, ignored, ignoredDone);
        }
        return node;
    }

    void inorderNode(Node* node, DynamicArray<int>& keys) {
        if (node == nullptr) return;
        inorderNode(node->left, keys);
        keys.push_back(node->key);
        inorderNode(node->right, keys);
    }

    // Skips subtrees that cannot contain a year inside lo..hi.
    void rangeNode(Node* node, int lo, int hi, DynamicArray<int>& keys) {
        if (node == nullptr) return;
        if (lo < node->key) rangeNode(node->left, lo, hi, keys);
        if (lo <= node->key && node->key <= hi) keys.push_back(node->key);
        if (hi > node->key) rangeNode(node->right, lo, hi, keys);
    }

    int heightNode(Node* node) {
        if (node == nullptr) return 0;
        int l = heightNode(node->left);
        int r = heightNode(node->right);
        return 1 + (l > r ? l : r);
    }

    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    Bst() : root(nullptr), count(0) {}
    ~Bst() { destroy(root); }

    Bst(const Bst&) = delete;
    Bst& operator=(const Bst&) = delete;

    // Returns false if the year already exists. Average O(log n).
    bool insert(int key, const T& value) {
        bool added = false;
        root = insertNode(root, key, value, added);
        if (added) count++;
        return added;
    }

    // Returns a pointer to the stored value, or nullptr. Average O(log n).
    T* find(int key) {
        Node* current = root;
        while (current != nullptr) {
            if (key == current->key) return &current->value;
            if (key < current->key) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }

    // Same as find, but also records every key visited (the search path) for the DSA Lab.
    T* findWithPath(int key, DynamicArray<int>& path) {
        Node* current = root;
        while (current != nullptr) {
            path.push_back(current->key);
            if (key == current->key) return &current->value;
            if (key < current->key) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }

    bool remove(int key, T& removed) {
        bool done = false;
        root = removeNode(root, key, removed, done);
        if (done) count--;
        return done;
    }

    // All years in ascending order.
    void inorder(DynamicArray<int>& keys) { inorderNode(root, keys); }

    // All years from lo to hi (inclusive), in ascending order.
    void rangeQuery(int lo, int hi, DynamicArray<int>& keys) { rangeNode(root, lo, hi, keys); }

    int height() { return heightNode(root); }
    int size() const { return count; }
};

// HashTable.h
// Hash table with separate chaining, written by hand (no std::unordered_map).
// The key is an int (the year). The hash function is: key % tableSize.
// Collisions are stored in a chain (linked nodes). When the load factor passes 0.75
// the table is rebuilt with a bigger size (rehash).
// Used for: instant year lookup.


template <typename V>
class HashTable {
private:
    struct Node {
        int key;
        V value;
        Node* next;
        Node(int k, const V& v) : key(k), value(v), next(nullptr) {}
    };

    Node** buckets;
    int tableSize;
    int count;
    int rehashes;

    int hashOf(int key, int size) const {
        int h = key % size;
        if (h < 0) h = h + size;
        return h;
    }

    bool isPrime(int n) const {
        if (n < 2) return false;
        for (int i = 2; i * i <= n; i++) {
            if (n % i == 0) return false;
        }
        return true;
    }

    int nextPrime(int n) const {
        while (!isPrime(n)) n++;
        return n;
    }

    // Build a bigger table and move every node into it.
    void rehash() {
        int newSize = nextPrime(tableSize * 2);
        Node** newBuckets = new Node*[newSize];
        for (int i = 0; i < newSize; i++) newBuckets[i] = nullptr;

        for (int i = 0; i < tableSize; i++) {
            Node* current = buckets[i];
            while (current != nullptr) {
                Node* next = current->next;
                int h = hashOf(current->key, newSize);
                current->next = newBuckets[h];
                newBuckets[h] = current;
                current = next;
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        tableSize = newSize;
        rehashes++;
    }

public:
    HashTable() {
        tableSize = 11;
        count = 0;
        rehashes = 0;
        buckets = new Node*[tableSize];
        for (int i = 0; i < tableSize; i++) buckets[i] = nullptr;
    }

    ~HashTable() {
        for (int i = 0; i < tableSize; i++) {
            Node* current = buckets[i];
            while (current != nullptr) {
                Node* next = current->next;
                delete current;
                current = next;
            }
        }
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Insert, or replace the value if the key already exists. Average O(1).
    void insert(int key, const V& value) {
        int h = hashOf(key, tableSize);
        for (Node* p = buckets[h]; p != nullptr; p = p->next) {
            if (p->key == key) {
                p->value = value;
                return;
            }
        }
        Node* n = new Node(key, value);
        n->next = buckets[h];
        buckets[h] = n;
        count++;
        if ((double)count / tableSize > 0.75) rehash();
    }

    // Returns a pointer to the value or nullptr. Average O(1).
    V* find(int key) {
        int h = hashOf(key, tableSize);
        for (Node* p = buckets[h]; p != nullptr; p = p->next) {
            if (p->key == key) return &p->value;
        }
        return nullptr;
    }

    bool remove(int key) {
        int h = hashOf(key, tableSize);
        Node* before = nullptr;
        for (Node* p = buckets[h]; p != nullptr; p = p->next) {
            if (p->key == key) {
                if (before == nullptr) buckets[h] = p->next;
                else before->next = p->next;
                delete p;
                count--;
                return true;
            }
            before = p;
        }
        return false;
    }

    // ---- statistics for the DSA Lab ----
    int getTableSize() const { return tableSize; }
    int getCount() const { return count; }
    int getRehashes() const { return rehashes; }
    double loadFactor() const { return (double)count / tableSize; }

    int chainLength(int bucket) const {
        int length = 0;
        for (Node* p = buckets[bucket]; p != nullptr; p = p->next) length++;
        return length;
    }

    int longestChain() const {
        int longest = 0;
        for (int i = 0; i < tableSize; i++) {
            int len = chainLength(i);
            if (len > longest) longest = len;
        }
        return longest;
    }

    // Keys stored in one bucket (to show collisions).
    void keysInBucket(int bucket, DynamicArray<int>& keys) const {
        for (Node* p = buckets[bucket]; p != nullptr; p = p->next) keys.push_back(p->key);
    }

    int bucketOf(int key) const { return hashOf(key, tableSize); }
};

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


// ######################################################################
// ALGORITHMS (written by hand)
// ######################################################################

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


// ######################################################################
// ECONOMICS: data, files and calculations
// ######################################################################

// Utils.h
// Small helper functions: reading input safely, text formatting, menus.
// Only basic input/output and string functions are used.


using std::string;
using std::cout;
using std::cin;
using std::endl;
using std::ostream;

// An "optional" number: has = false means the value is MISSING (never treated as zero).
struct Opt {
    bool has;
    double v;
    Opt() : has(false), v(0) {}
    void set(double x) { has = true; v = x; }
    void clear() { has = false; v = 0; }
};

// ---------------------------------------------------------------- text helpers
inline string trim(const string& s) {
    int start = 0;
    int end = (int)s.size() - 1;
    while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) start++;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n')) end--;
    return s.substr(start, end - start + 1);
}

// Commas are used as separators in our files, so a typed name must not contain one.
inline string cleanName(const string& s) {
    string r = s;
    for (int i = 0; i < (int)r.size(); i++) {
        if (r[i] == ',') r[i] = ' ';
    }
    return trim(r);
}

// Split a line at commas into separate pieces.
inline void splitCsv(const string& text, DynamicArray<string>& parts) {
    string piece = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == ',') {
            parts.push_back(trim(piece));
            piece = "";
        } else {
            piece += text[i];
        }
    }
    parts.push_back(trim(piece));
}

// Convert text to a number by hand. Returns false if the text is not a valid number.
inline bool parseDouble(const string& text, double& out) {
    string s = trim(text);
    int n = (int)s.size();
    if (n == 0) return false;
    int i = 0;
    bool negative = false;
    if (s[i] == '-' || s[i] == '+') {
        negative = (s[i] == '-');
        i++;
    }
    double value = 0;
    bool digits = false;
    while (i < n && s[i] >= '0' && s[i] <= '9') {
        value = value * 10 + (s[i] - '0');
        digits = true;
        i++;
    }
    if (i < n && s[i] == '.') {
        i++;
        double place = 0.1;
        while (i < n && s[i] >= '0' && s[i] <= '9') {
            value = value + (s[i] - '0') * place;
            place = place / 10;
            digits = true;
            i++;
        }
    }
    double mult = 1;                 // typing shortcuts: 12.5m, 2.3bn, 31.8tn (also k, million, billion, trillion)
    if (digits && i < n) {
        string w;
        for (int j = i; j < n; j++) w += (char)tolower((unsigned char)s[j]);
        if (w == "k" || w == "thousand") mult = 1e3;
        else if (w == "m" || w == "mn" || w == "million") mult = 1e6;
        else if (w == "b" || w == "bn" || w == "billion") mult = 1e9;
        else if (w == "t" || w == "tn" || w == "trillion") mult = 1e12;
        else return false;
        i = n;
        value = (double)((long long)(value * mult * 100.0 + 0.5)) / 100.0;
    }
    if (!digits || i != n) return false;
    out = negative ? -value : value;
    return true;
}

// ---------------------------------------------------------------- number to text
inline string num(double v, int decimals = 2) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.*f", decimals, v);
    string s = buffer;
    if (s == "-0.00") s = "0.00";
    return s;
}

// Rupee amount for the screen: plain below 1,000; 12,000 with a separator; from a million up it is
// shortened (1.20 million, 2.30 billion, 31.80 trillion).
inline string groupThousands(double v, int decimals) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.*f", decimals, v);
    string s = buffer, sign, frac;
    if (!s.empty() && s[0] == '-') { sign = "-"; s = s.substr(1); }
    size_t dot = s.find('.');
    if (dot != string::npos) { frac = s.substr(dot); s = s.substr(0, dot); }
    string out;
    int count = 0;
    for (int i = (int)s.size() - 1; i >= 0; i--) {
        out.insert(out.begin(), s[i]);
        if (++count % 3 == 0 && i > 0) out.insert(out.begin(), ',');
    }
    return sign + out + frac;
}

inline string money(double v, int decimals = 2) {
    double a = v < 0 ? -v : v;
    if (a < 1000) return num(v, decimals);
    if (a < 1e6) {
        bool whole = (v == (double)(long long)v);
        return groupThousands(v, whole ? 0 : decimals);
    }
    const double size[3] = {1e12, 1e9, 1e6};
    const char* word[3] = {"trillion", "billion", "million"};
    for (int i = 0; i < 3; i++) {
        if (a >= size[i]) {
            int use = i;
            char probe[64];
            snprintf(probe, sizeof(probe), "%.*f", decimals, a / size[i]);
            if (i > 0 && atof(probe) >= 1000) use = i - 1;      // 999.999 million is shown as 1.00 billion
            return groupThousands(v / size[use], decimals) + " " + word[use];
        }
    }
    return num(v, decimals);
}

// Number for saving in files (keeps enough digits).
inline string numRaw(double v) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.10g", v);
    return string(buffer);
}

inline string intText(int v) {
    return std::to_string(v);
}

// "N/A" when the value is missing.
inline string numOrNA(bool ok, double v, int decimals = 2) {
    if (!ok) return "N/A";
    return money(v, decimals);
}

// part / whole as a percentage text, "N/A" when it cannot be calculated.
inline string pctText(bool ok, double part, double whole) {
    if (!ok || whole == 0) return "N/A";
    return money(part / whole * 100.0) + " %";
}

inline string padR(const string& s, int width) {   // left aligned
    string r = s;
    while ((int)r.size() < width) r += ' ';
    return r;
}

inline string padL(const string& s, int width) {   // right aligned
    string r = s;
    while ((int)r.size() < width) r = " " + r;
    return r;
}

inline string rep(char c, int n) {
    string r = "";
    for (int i = 0; i < n; i++) r += c;
    return r;
}

inline string nowText() {
    time_t t = time(nullptr);
    struct tm* info = localtime(&t);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%d-%b-%Y %H:%M", info);
    return string(buffer);
}

inline string fileStamp() {
    time_t t = time(nullptr);
    struct tm* info = localtime(&t);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", info);
    return string(buffer);
}

// ---------------------------------------------------------------- reading input
// main.cpp sets this so unsaved data is saved if the input stream closes.
static void (*g_inputEndHook)() = nullptr;

inline string readLine() {
    string s;
    if (!std::getline(cin, s)) {
        cout << "\nInput ended. Closing the program.\n";
        if (g_inputEndHook != nullptr) g_inputEndHook();
        std::exit(0);
    }
    return s;
}

// Whole number between lo and hi (inclusive). Asks again if the input is wrong.
inline int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        cout << prompt;
        string s = readLine();
        double d;
        if (parseDouble(s, d) && d == (int)d && d >= lo && d <= hi) return (int)d;
        cout << "  Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

// Decimal number. loInclusive = true means lo itself is allowed.
inline double readNumber(const string& prompt, double lo, double hi, bool loInclusive) {
    while (true) {
        cout << prompt;
        string s = readLine();
        double d;
        if (parseDouble(s, d)) {
            bool lowOk = loInclusive ? (d >= lo) : (d > lo);
            if (lowOk && d <= hi) return d;
        }
        if (loInclusive) cout << "  Please enter a number from " << money(lo) << " to " << money(hi) << ".\n";
        else cout << "  Please enter a number greater than " << money(lo) << " (and at most " << money(hi) << ").\n";
    }
}

inline double readPositive(const string& prompt) {
    return readNumber(prompt, 0, 1e15, false);
}

inline double readNonNegative(const string& prompt) {
    return readNumber(prompt, 0, 1e15, true);
}

inline bool askYes(const string& prompt) {
    while (true) {
        cout << prompt << " (Y/N): ";
        string s = trim(readLine());
        if (s == "Y" || s == "y") return true;
        if (s == "N" || s == "n") return false;
        cout << "  Please type Y or N.\n";
    }
}

// ---------------------------------------------------------------- menus
inline void banner(const string& title) {
    cout << "\n" << rep('=', 56) << "\n";
    int space = (56 - (int)title.size()) / 2;
    if (space < 0) space = 0;
    cout << rep(' ', space) << title << "\n";
    cout << rep('=', 56) << "\n";
}

// Shows a numbered menu and returns the choice (0 = back / exit).
inline int showMenu(const string& title, const char* const items[], int n, const char* zeroLabel = "Back") {
    banner(title);
    for (int i = 0; i < n; i++) {
        cout << "  " << (i + 1) << ". " << items[i] << "\n";
    }
    cout << "  0. " << zeroLabel << "\n";
    cout << rep('-', 56) << "\n";
    return readInt("Enter choice: ", 0, n);
}

// Pick one name from a list (a "drop-down"). If allowOther is true the user may type a new name.
inline bool pickFromList(const string& title, const char* const items[], int n, string& out, bool allowOther) {
    cout << "\n" << title << "\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << (i + 1) << ". " << items[i] << "\n";
    }
    if (allowOther) cout << "  " << (n + 1) << ". Other (type a name)\n";
    cout << "  0. Cancel\n";
    int maxChoice = allowOther ? n + 1 : n;
    int c = readInt("Choose: ", 0, maxChoice);
    if (c == 0) return false;
    if (c <= n) {
        out = items[c - 1];
        return true;
    }
    cout << "Type the name: ";
    string typed = cleanName(readLine());
    if (typed.empty()) {
        cout << "  The name cannot be empty.\n";
        return false;
    }
    out = typed;
    return true;
}

// YearRecord.h
// One record per year: everything the user has entered for that year.
// Missing values are stored explicitly (Opt.has = false), never as zero.


// ---------------------------------------------------------------- GDP components
enum { COMP_C = 0, COMP_I = 1, COMP_G = 2, COMP_X = 3, COMP_M = 4 };
const int NCOMP = 5;

static const char* const COMP_NAME[NCOMP] = {
    "Consumption (C)", "Investment (I)", "Government Spending (G)", "Exports (X)", "Imports (M)"
};

// Sector menus (one entry per sector per year; a sector covers all items inside it).
static const char* const SECTORS_C[] = {"Food", "Transport", "Housing", "Health", "Education", "Clothing", "Utilities"};
static const char* const SECTORS_I[] = {"Machinery", "Construction", "Infrastructure", "Housing", "Inventories"};
static const char* const SECTORS_G[] = {"Defence", "Education", "Health", "Infrastructure", "Administration", "Social Services"};
static const char* const SECTORS_X[] = {"Textiles", "Rice", "Leather", "Sports goods", "IT services"};
static const char* const SECTORS_M[] = {"Petroleum", "Machinery", "Edible oil", "Chemicals", "Electronics"};

inline const char* const* sectorList(int comp) {
    if (comp == COMP_C) return SECTORS_C;
    if (comp == COMP_I) return SECTORS_I;
    if (comp == COMP_G) return SECTORS_G;
    if (comp == COMP_X) return SECTORS_X;
    return SECTORS_M;
}

inline int sectorCount(int comp) {
    if (comp == COMP_C) return 7;
    if (comp == COMP_I) return 5;
    if (comp == COMP_G) return 6;
    return 5;
}

// One sector entry: value = price x quantity.
// (In the real GDP list, price means the BASE-YEAR price.)
struct Entry {
    string sector;
    double price;
    double qty;
    Entry() : price(0), qty(0) {}
    double value() const { return price * qty; }
};

// A current-year price of one basket item (for the CPI).
struct PriceEntry {
    string name;
    double price;
    PriceEntry() : price(0) {}
};

// A stored price of one PBS item (cov is always 0 now; idx = position in PBS_ITEMS).
struct PbsPrice {
    int cov;
    int idx;
    double price;
    PbsPrice() : cov(0), idx(0), price(0) {}
};

// ---------------------------------------------------------------- simple input fields
enum {
    F_POP = 0, F_UNEMP, F_CPI, F_DEFL, F_TAX, F_TRANS, F_GOVREV, F_GOVEXP, F_INTEREST
};
const int NFIELDS = 9;

static const char* const FIELD_NAME[NFIELDS] = {
    "Population (millions)", "Unemployment rate (%)", "CPI index (manually entered)", "GDP deflator (typed)",
    "Tax revenue", "Transfers", "Government revenue (total)", "Government expenditure (override)",
    "Nominal interest rate (%)"
};
static const double FIELD_MIN[NFIELDS] = {0, 0, 0, 0, 0, 0, 0, 0, -100};
static const double FIELD_MAX[NFIELDS] = {1e9, 100, 1e9, 1e9, 1e15, 1e15, 1e15, 1e15, 10000};
static const bool FIELD_MIN_INCLUSIVE[NFIELDS] = {false, true, false, false, true, true, true, true, false};

// ---------------------------------------------------------------- the record
class YearRecord {
public:
    int year;

    // Nominal GDP. mode: 0 = nothing entered, 1 = full amount, 2 = by sector entries
    int nomMode;
    double nomFull;
    LinkedList<Entry> nomItems[NCOMP];
    bool nomZero[NCOMP];      // the user explicitly said "this component is zero"

    // Real GDP (same idea, with a base year)
    int realMode;
    double realFull;
    int realBase;
    LinkedList<Entry> realItems[NCOMP];
    bool realZero[NCOMP];

    Opt f[NFIELDS];                       // simple inputs
    LinkedList<PriceEntry> basketPrices;  // current-year prices for the custom CPI basket
    LinkedList<PbsPrice> pbsPrices;       // current-year prices of the PBS commodities

    YearRecord(int y) {
        year = y;
        nomMode = 0;
        nomFull = 0;
        realMode = 0;
        realFull = 0;
        realBase = 0;
        for (int i = 0; i < NCOMP; i++) {
            nomZero[i] = false;
            realZero[i] = false;
        }
    }

    YearRecord(const YearRecord&) = delete;
    YearRecord& operator=(const YearRecord&) = delete;
};

// Find a sector entry by name. Returns its position or -1.
inline int findEntry(LinkedList<Entry>& list, const string& sector) {
    int i = 0;
    for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) {
        if (p->data.sector == sector) return i;
        i++;
    }
    return -1;
}

// ---------------------------------------------------------------- PBS CPI groups and weights
// The 12 official expenditure groups of the PBS CPI (base 2015-16, Laspeyres).
const int NGROUPS = 12;

static const char* const GROUP_NAME[NGROUPS] = {
    "Food and Non-Alcoholic Beverages", "Alcoholic Beverages and Tobacco", "Clothing and Footwear",
    "Housing, Water, Electricity, Gas and Other Fuels", "Furnishing and Household Equipment Maintenance",
    "Health", "Transport", "Communication", "Recreation and Culture", "Education",
    "Restaurants and Hotels", "Miscellaneous Goods and Services"
};

// Official PBS national weights of the 12 expenditure groups (CPI base 2015-16, PBS Monthly Review,
// Table 1). They are FIXED: the user never types a weight. They add up to 100 (rounding: 100.01).
static const double NATIONAL_GROUP_WEIGHT[NGROUPS] = {
    34.58, 1.02, 8.60, 23.63, 4.10, 2.79, 5.91, 2.21, 1.59, 3.79, 6.92, 4.87
};

// Items offered inside each group (commodity names of the PBS CPI basket). PBS publishes the
// weights per GROUP for the national index, so inside a group every item counts equally.
struct PbsItem {
    int group;           // 0 .. 11, position in GROUP_NAME
    const char* name;
};

static const PbsItem PBS_ITEMS[94] = {
    {0, "Wheat"},
    {0, "Wheat flour"},
    {0, "Wheat products"},
    {0, "Besan"},
    {0, "Rice"},
    {0, "Bakery and confectionary"},
    {0, "Nimco"},
    {0, "Meat"},
    {0, "Chicken"},
    {0, "Fish"},
    {0, "Milk fresh"},
    {0, "Milk products"},
    {0, "Milk powder"},
    {0, "Eggs"},
    {0, "Butter"},
    {0, "Mustard oil"},
    {0, "Cooking oil"},
    {0, "Vegetable ghee"},
    {0, "Dry fruits"},
    {0, "Fresh fruits"},
    {0, "Pulse masoor"},
    {0, "Pulse moong"},
    {0, "Pulse mash"},
    {0, "Pulse gram"},
    {0, "Gram whole"},
    {0, "Beans"},
    {0, "Potatoes"},
    {0, "Onions"},
    {0, "Tomatoes"},
    {0, "Fresh vegetables"},
    {0, "Sugar"},
    {0, "Gur"},
    {0, "Honey"},
    {0, "Sweetmeat"},
    {0, "Ice cream"},
    {0, "Condiments and Spices"},
    {0, "Dessert preparation"},
    {0, "Tea"},
    {0, "Beverages"},
    {1, "Cigarettes"},
    {1, "Pan prepared"},
    {2, "Cotton cloth"},
    {2, "Woolen cloth"},
    {2, "Readymade garments"},
    {2, "Woolen readymade garments"},
    {2, "Tailoring"},
    {2, "Hosiry"},
    {2, "Dopatta"},
    {2, "Cleaning and laundring"},
    {2, "Footware"},
    {3, "House rent"},
    {3, "Construcion input items"},
    {3, "Construction wage rates"},
    {3, "Water supply"},
    {3, "Garbage collection"},
    {3, "Electricity charges"},
    {3, "Gas charges"},
    {3, "Liquified Hydrocarbons"},
    {3, "Solid Fuel"},
    {4, "Furniture and furnishing"},
    {4, "Carpets"},
    {4, "Household textiles"},
    {4, "Household equipments"},
    {4, "Plastic products"},
    {4, "Major tools & equipments"},
    {4, "Washing soap/detergents/match box"},
    {4, "Household servant"},
    {5, "Drugs and medicines"},
    {5, "Therapeutic Appliances and Equipments"},
    {5, "Doctor (MBBS) clinic fee"},
    {5, "Dental services"},
    {5, "Medical tests"},
    {5, "Hospitals services"},
    {6, "Motor vehicles"},
    {6, "Motor vehicle accessories"},
    {6, "Motor fuel"},
    {6, "Mechanical services"},
    {6, "Motor vehicle tax"},
    {6, "Transport services"},
    {7, "Postal services"},
    {7, "Communication apparatus"},
    {7, "Communication Services"},
    {8, "Recreation and culture"},
    {8, "Text books"},
    {8, "Newspapers"},
    {8, "stationery"},
    {9, "Education"},
    {10, "Readymade food"},
    {10, "Marriage Hall Charges"},
    {10, "Accommodation Services"},
    {11, "Personal Grooming Services"},
    {11, "Electrical Appliances for Personal Care"},
    {11, "Appliances/Articles/Products for Personal Care"},
    {11, "Personal Effects n.e.c."},
};

const int N_ITEMS = 94;

inline double groupWeightTotal() {
    double sum = 0;
    for (int g = 0; g < NGROUPS; g++) sum += NATIONAL_GROUP_WEIGHT[g];
    return sum;
}

// DataStore.h
// Owns ALL data of the program. The menus only talk to this class.
//   - BST (key = year)       : ordered years, year ranges, in-order tables
//   - Hash table (key = year): instant lookup of one year
//   - Stack                  : undo of the last changes
//   - Linked lists           : basket items, base-year prices, history
// It also saves and loads the data file and the settings file.


const char* const DATA_FILE = "economic_ledger.dat";
const char* const SETTINGS_FILE = "settings.txt";
const char* const HISTORY_FILE = "history.txt";

// One item of the CUSTOM Laspeyres basket: name, unit, fixed base quantity Q0 (chosen by the user,
// NOT an official PBS quantity) and base-year price P0. Current prices are stored per year.
struct BasketItem {
    int group;        // kept only so old data files stay readable
    string name;
    string unit;
    double qty;       // Q0, 0 = not entered (old data files)
    double basePrice;
    BasketItem() : group(0), qty(0), basePrice(0) {}
};

// A base-year price used to calculate real GDP.
struct BasePrice {
    int baseYear;
    int comp;
    string sector;
    double price;
    BasePrice() : baseYear(0), comp(0), price(0) {}
};

// ---------------------------------------------------------------- undo records
enum { UA_FIELD, UA_ENTRY_ADD, UA_ENTRY_UPD, UA_ENTRY_DEL, UA_MODE, UA_DELYEAR };

struct UndoAction {
    int type;
    int year;
    int mode;        // 0 = nominal GDP, 1 = real GDP
    int comp;
    string sector;
    double a;        // old price / old value
    double b;        // old quantity
    int field;
    bool flag;       // field: did it have a value before?
    int oldMode;
    int oldBase;
    YearRecord* rec; // used when a whole year was deleted
    UndoAction() : type(0), year(0), mode(0), comp(0), a(0), b(0), field(0), flag(false),
                   oldMode(0), oldBase(0), rec(nullptr) {}
};

inline bool recordBefore(YearRecord* const& a, YearRecord* const& b) {
    return a->year < b->year;
}

class DataStore {
public:
    Bst<YearRecord*> tree;
    HashTable<YearRecord*> index;
    Stack<UndoAction> undo;
    LinkedList<BasketItem> basket;
    int basketBase;                       // base year of the custom basket (0 = not chosen yet)
    LinkedList<PbsPrice> pbsBase;         // base-year prices of the PBS commodities
    int pbsBaseYear;                      // base year of the PBS prices (0 = not chosen)
    LinkedList<BasePrice> basePrices;
    string scaleLabel;
    bool dirty;                           // unsaved changes?
    LinkedList<string> history;           // calculation history lines

    DataStore() {
        basketBase = 0;
        pbsBaseYear = 0;
        scaleLabel = "Rs.";
        dirty = false;
    }

    ~DataStore() {
        clearAll();
    }

    // ------------------------------------------------------------ years
    YearRecord* find(int year) {
        YearRecord** p = index.find(year);
        if (p == nullptr) return nullptr;
        return *p;
    }

    YearRecord* getOrCreate(int year) {
        YearRecord* r = find(year);
        if (r != nullptr) return r;
        r = new YearRecord(year);
        tree.insert(year, r);
        index.insert(year, r);
        dirty = true;
        return r;
    }

    void years(DynamicArray<int>& out) { tree.inorder(out); }
    void yearsInRange(int lo, int hi, DynamicArray<int>& out) { tree.rangeQuery(lo, hi, out); }
    int yearCount() { return tree.size(); }

    // Delete a whole year. The record is kept on the undo stack so Undo can bring it back.
    bool deleteYear(int year) {
        YearRecord* r = find(year);
        if (r == nullptr) return false;
        YearRecord* removed = nullptr;
        tree.remove(year, removed);
        index.remove(year);
        UndoAction u;
        u.type = UA_DELYEAR;
        u.year = year;
        u.rec = r;
        undo.push(u);
        dirty = true;
        return true;
    }

    // ------------------------------------------------------------ lists of entries
    LinkedList<Entry>& items(YearRecord* r, int mode, int comp) {
        if (mode == 0) return r->nomItems[comp];
        return r->realItems[comp];
    }

    int modeOf(YearRecord* r, int mode) { return (mode == 0) ? r->nomMode : r->realMode; }

    // Change the entry mode (0 none, 1 full, 2 items) with undo.
    void setMode(YearRecord* r, int mode, int newMode, double newFull, int newBase) {
        UndoAction u;
        u.type = UA_MODE;
        u.year = r->year;
        u.mode = mode;
        if (mode == 0) {
            u.oldMode = r->nomMode;
            u.a = r->nomFull;
        } else {
            u.oldMode = r->realMode;
            u.a = r->realFull;
            u.oldBase = r->realBase;
        }
        undo.push(u);
        if (mode == 0) {
            r->nomMode = newMode;
            r->nomFull = newFull;
        } else {
            r->realMode = newMode;
            r->realFull = newFull;
            r->realBase = newBase;
        }
        dirty = true;
    }

    void addEntry(YearRecord* r, int mode, int comp, const string& sector, double price, double qty) {
        Entry e;
        e.sector = sector;
        e.price = price;
        e.qty = qty;
        items(r, mode, comp).insertBack(e);
        UndoAction u;
        u.type = UA_ENTRY_ADD;
        u.year = r->year;
        u.mode = mode;
        u.comp = comp;
        u.sector = sector;
        undo.push(u);
        if (mode == 0) r->nomZero[comp] = false; else r->realZero[comp] = false;
        dirty = true;
    }

    void updateEntry(YearRecord* r, int mode, int comp, int position, double price, double qty) {
        Entry& e = items(r, mode, comp).get(position);
        UndoAction u;
        u.type = UA_ENTRY_UPD;
        u.year = r->year;
        u.mode = mode;
        u.comp = comp;
        u.sector = e.sector;
        u.a = e.price;
        u.b = e.qty;
        undo.push(u);
        e.price = price;
        e.qty = qty;
        dirty = true;
    }

    void deleteEntry(YearRecord* r, int mode, int comp, int position) {
        Entry& e = items(r, mode, comp).get(position);
        UndoAction u;
        u.type = UA_ENTRY_DEL;
        u.year = r->year;
        u.mode = mode;
        u.comp = comp;
        u.sector = e.sector;
        u.a = e.price;
        u.b = e.qty;
        undo.push(u);
        items(r, mode, comp).removeAt(position);
        dirty = true;
    }

    // ------------------------------------------------------------ simple fields
    void setField(YearRecord* r, int field, double value) {
        UndoAction u;
        u.type = UA_FIELD;
        u.year = r->year;
        u.field = field;
        u.flag = r->f[field].has;
        u.a = r->f[field].v;
        undo.push(u);
        r->f[field].set(value);
        dirty = true;
    }

    void clearField(YearRecord* r, int field) {
        UndoAction u;
        u.type = UA_FIELD;
        u.year = r->year;
        u.field = field;
        u.flag = r->f[field].has;
        u.a = r->f[field].v;
        undo.push(u);
        r->f[field].clear();
        dirty = true;
    }

    // ------------------------------------------------------------ undo
    bool undoLast(string& message) {
        UndoAction u;
        if (!undo.pop(u)) {
            message = "Nothing to undo.";
            return false;
        }
        if (u.type == UA_DELYEAR) {
            tree.insert(u.year, u.rec);
            index.insert(u.year, u.rec);
            message = "Undone: year " + intText(u.year) + " was brought back.";
            dirty = true;
            return true;
        }
        YearRecord* r = find(u.year);
        if (r == nullptr) {
            message = "That change belonged to a year that no longer exists.";
            return false;
        }
        if (u.type == UA_FIELD) {
            if (u.flag) r->f[u.field].set(u.a); else r->f[u.field].clear();
            message = "Undone: " + string(FIELD_NAME[u.field]) + " for " + intText(u.year) + " restored.";
        } else if (u.type == UA_MODE) {
            if (u.mode == 0) {
                r->nomMode = u.oldMode;
                r->nomFull = u.a;
            } else {
                r->realMode = u.oldMode;
                r->realFull = u.a;
                r->realBase = u.oldBase;
            }
            message = "Undone: GDP entry mode for " + intText(u.year) + " restored.";
        } else {
            LinkedList<Entry>& list = items(r, u.mode, u.comp);
            int pos = findEntry(list, u.sector);
            if (u.type == UA_ENTRY_ADD) {
                if (pos >= 0) list.removeAt(pos);
                message = "Undone: entry '" + u.sector + "' was removed.";
            } else if (u.type == UA_ENTRY_UPD) {
                if (pos >= 0) {
                    list.get(pos).price = u.a;
                    list.get(pos).qty = u.b;
                }
                message = "Undone: entry '" + u.sector + "' restored to its old values.";
            } else if (u.type == UA_ENTRY_DEL) {
                Entry e;
                e.sector = u.sector;
                e.price = u.a;
                e.qty = u.b;
                list.insertBack(e);
                message = "Undone: entry '" + u.sector + "' was brought back.";
            }
        }
        dirty = true;
        return true;
    }

    // ------------------------------------------------------------ base prices and basket
    bool findStoredBasePrice(int baseYear, int comp, const string& sector, double& price) {
        for (LinkedList<BasePrice>::Node* p = basePrices.first(); p != nullptr; p = p->next) {
            if (p->data.baseYear == baseYear && p->data.comp == comp && p->data.sector == sector) {
                price = p->data.price;
                return true;
            }
        }
        return false;
    }

    void saveBasePrice(int baseYear, int comp, const string& sector, double price) {
        for (LinkedList<BasePrice>::Node* p = basePrices.first(); p != nullptr; p = p->next) {
            if (p->data.baseYear == baseYear && p->data.comp == comp && p->data.sector == sector) {
                p->data.price = price;
                dirty = true;
                return;
            }
        }
        BasePrice b;
        b.baseYear = baseYear;
        b.comp = comp;
        b.sector = sector;
        b.price = price;
        basePrices.insertBack(b);
        dirty = true;
    }

    int findBasketItem(const string& name) {
        int i = 0;
        for (LinkedList<BasketItem>::Node* p = basket.first(); p != nullptr; p = p->next) {
            if (p->data.name == name) return i;
            i++;
        }
        return -1;
    }

    // ------------------------------------------------------------ history
    void addHistory(const string& text) {
        string lineText = nowText() + " | " + text;
        history.insertBack(lineText);
        std::ofstream out(HISTORY_FILE, std::ios::app);
        if (out) out << lineText << "\n";
    }

    void loadHistory() {
        std::ifstream in(HISTORY_FILE);
        if (!in) return;
        string lineText;
        while (std::getline(in, lineText)) {
            lineText = trim(lineText);
            if (!lineText.empty()) history.insertBack(lineText);
        }
    }

    // ------------------------------------------------------------ settings file
    void saveSettings() {
        std::ofstream out(SETTINGS_FILE);
        if (!out) {
            cout << "  Could not write " << SETTINGS_FILE << ".\n";
            return;
        }
        out << "SCALE," << scaleLabel << "\n";
    }

    void loadSettings() {
        std::ifstream in(SETTINGS_FILE);
        if (!in) return;
        string lineText;
        while (std::getline(in, lineText)) {
            DynamicArray<string> p;
            splitCsv(trim(lineText), p);
            if (p[0] == "SCALE" && p.size() >= 2 && !p[1].empty()) {
                scaleLabel = p[1];
            }   // old WEIGHT lines are ignored: the weights are now the official PBS weights
        }
    }

    // ------------------------------------------------------------ data file: save
    bool save() {
        std::ofstream out(DATA_FILE);
        if (!out) return false;
        out << "LEDGER_DATA,1\n";
        out << "BASKET_BASE," << basketBase << "\n";
        for (LinkedList<BasketItem>::Node* p = basket.first(); p != nullptr; p = p->next) {
            out << "BASKETITEM," << p->data.group << "," << p->data.name << "," << numRaw(p->data.basePrice)
                << "," << numRaw(p->data.qty) << "," << p->data.unit << "\n";
        }
        out << "PBS_BASE_YEAR," << pbsBaseYear << "\n";
        for (LinkedList<PbsPrice>::Node* p = pbsBase.first(); p != nullptr; p = p->next) {
            out << "PBSBASE," << p->data.cov << "," << p->data.idx << "," << numRaw(p->data.price) << "\n";
        }
        for (LinkedList<BasePrice>::Node* p = basePrices.first(); p != nullptr; p = p->next) {
            out << "BASEPRICE," << p->data.baseYear << "," << p->data.comp << "," << p->data.sector
                << "," << numRaw(p->data.price) << "\n";
        }
        DynamicArray<int> ys;
        years(ys);
        for (int i = 0; i < ys.size(); i++) {
            YearRecord* r = find(ys[i]);
            out << "YEAR," << r->year << "\n";
            out << "NOM," << r->nomMode << "," << numRaw(r->nomFull) << "\n";
            out << "REAL," << r->realMode << "," << numRaw(r->realFull) << "," << r->realBase << "\n";
            for (int c = 0; c < NCOMP; c++) {
                if (r->nomZero[c]) out << "NOMZERO," << c << "\n";
                if (r->realZero[c]) out << "REALZERO," << c << "\n";
                for (LinkedList<Entry>::Node* p = r->nomItems[c].first(); p != nullptr; p = p->next) {
                    out << "NOMENTRY," << c << "," << p->data.sector << "," << numRaw(p->data.price)
                        << "," << numRaw(p->data.qty) << "\n";
                }
                for (LinkedList<Entry>::Node* p = r->realItems[c].first(); p != nullptr; p = p->next) {
                    out << "REALENTRY," << c << "," << p->data.sector << "," << numRaw(p->data.price)
                        << "," << numRaw(p->data.qty) << "\n";
                }
            }
            for (int k = 0; k < NFIELDS; k++) {
                if (r->f[k].has) out << "FIELD," << k << "," << numRaw(r->f[k].v) << "\n";
            }
            for (LinkedList<PriceEntry>::Node* p = r->basketPrices.first(); p != nullptr; p = p->next) {
                out << "BPRICE," << p->data.name << "," << numRaw(p->data.price) << "\n";
            }
            for (LinkedList<PbsPrice>::Node* p = r->pbsPrices.first(); p != nullptr; p = p->next) {
                out << "PBSPRICE," << p->data.cov << "," << p->data.idx << "," << numRaw(p->data.price) << "\n";
            }
            out << "END_YEAR\n";
        }
        out.flush();
        if (!out) return false;
        dirty = false;
        return true;
    }

    // ------------------------------------------------------------ data file: load
    // Years are inserted "median first" so the BST stays balanced even though the file is sorted.
    void insertMedianFirst(DynamicArray<YearRecord*>& recs, int lo, int hi) {
        if (lo > hi) return;
        int mid = (lo + hi) / 2;
        YearRecord* r = recs[mid];
        if (tree.insert(r->year, r)) {
            index.insert(r->year, r);
        } else {
            delete r;   // duplicate year in the file
        }
        insertMedianFirst(recs, lo, mid - 1);
        insertMedianFirst(recs, mid + 1, hi);
    }

    // Rebuild the tree so its height is small again. Sorted input (for example a CSV file with
    // years in order) turns a BST into a chain, which makes searching O(n). Inserting the median
    // first, then the medians of each half, gives a balanced tree. The records are not copied.
    void rebalance() {
        DynamicArray<int> ys;
        years(ys);
        DynamicArray<YearRecord*> recs;
        for (int i = 0; i < ys.size(); i++) recs.push_back(find(ys[i]));
        for (int i = 0; i < ys.size(); i++) {
            YearRecord* removed = nullptr;
            tree.remove(ys[i], removed);   // only the tree node is removed, the record stays alive
        }
        insertMedianFirst(recs, 0, recs.size() - 1);
    }

    // Returns false if the file does not exist.
    bool load() {
        std::ifstream in(DATA_FILE);
        if (!in) return false;

        DynamicArray<YearRecord*> recs;
        YearRecord* cur = nullptr;
        int lineNo = 0;
        string lineText;
        while (std::getline(in, lineText)) {
            lineNo++;
            lineText = trim(lineText);
            if (lineText.empty()) continue;
            DynamicArray<string> p;
            splitCsv(lineText, p);
            const string tag = p[0];
            bool ok = true;
            double d1 = 0, d2 = 0, d3 = 0;

            if (tag == "LEDGER_DATA") {
                // header line
            } else if (tag == "BASKET_BASE" && p.size() >= 2) {
                ok = parseDouble(p[1], d1);
                if (ok) basketBase = (int)d1;
            } else if (tag == "BASKETITEM" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[3], d2);
                if (ok) {
                    BasketItem b;
                    b.group = (int)d1;
                    b.name = p[2];
                    b.basePrice = d2;
                    double q = 0;
                    if (p.size() >= 5 && parseDouble(p[4], q) && q > 0) b.qty = q;   // old files have no quantity
                    if (p.size() >= 6) b.unit = p[5];
                    basket.insertBack(b);
                }
            } else if (tag == "PBS_BASE_YEAR" && p.size() >= 2) {
                ok = parseDouble(p[1], d1);
                if (ok) pbsBaseYear = (int)d1;
            } else if (tag == "PBSBASE" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[3], d3)
                     && d1 == 0 && d2 >= 0 && d2 < N_ITEMS;
                if (ok) {
                    PbsPrice e;
                    e.cov = (int)d1;
                    e.idx = (int)d2;
                    e.price = d3;
                    pbsBase.insertBack(e);
                }
            } else if (tag == "BASEPRICE" && p.size() >= 5) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[4], d3);
                if (ok) {
                    BasePrice b;
                    b.baseYear = (int)d1;
                    b.comp = (int)d2;
                    b.sector = p[3];
                    b.price = d3;
                    basePrices.insertBack(b);
                }
            } else if (tag == "YEAR" && p.size() >= 2) {
                ok = parseDouble(p[1], d1);
                if (ok) {
                    cur = new YearRecord((int)d1);
                    recs.push_back(cur);
                }
            } else if (cur == nullptr) {
                ok = false;
            } else if (tag == "END_YEAR") {
                cur = nullptr;
            } else if (tag == "NOM" && p.size() >= 3) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2);
                if (ok) { cur->nomMode = (int)d1; cur->nomFull = d2; }
            } else if (tag == "REAL" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[3], d3);
                if (ok) { cur->realMode = (int)d1; cur->realFull = d2; cur->realBase = (int)d3; }
            } else if ((tag == "NOMZERO" || tag == "REALZERO") && p.size() >= 2) {
                ok = parseDouble(p[1], d1) && d1 >= 0 && d1 < NCOMP;
                if (ok) {
                    if (tag == "NOMZERO") cur->nomZero[(int)d1] = true;
                    else cur->realZero[(int)d1] = true;
                }
            } else if ((tag == "NOMENTRY" || tag == "REALENTRY") && p.size() >= 5) {
                ok = parseDouble(p[1], d1) && parseDouble(p[3], d2) && parseDouble(p[4], d3) && d1 >= 0 && d1 < NCOMP;
                if (ok) {
                    Entry e;
                    e.sector = p[2];
                    e.price = d2;
                    e.qty = d3;
                    if (tag == "NOMENTRY") cur->nomItems[(int)d1].insertBack(e);
                    else cur->realItems[(int)d1].insertBack(e);
                }
            } else if (tag == "FIELD" && p.size() >= 3) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && d1 >= 0 && d1 < NFIELDS;
                if (ok) cur->f[(int)d1].set(d2);
            } else if (tag == "PBSPRICE" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[3], d3)
                     && d1 == 0 && d2 >= 0 && d2 < N_ITEMS;
                if (ok) {
                    PbsPrice e;
                    e.cov = (int)d1;
                    e.idx = (int)d2;
                    e.price = d3;
                    cur->pbsPrices.insertBack(e);
                }
            } else if (tag == "BPRICE" && p.size() >= 3) {
                ok = parseDouble(p[2], d1);
                if (ok) {
                    PriceEntry e;
                    e.name = p[1];
                    e.price = d1;
                    cur->basketPrices.insertBack(e);
                }
            } else {
                ok = false;
            }
            if (!ok) cout << "  Skipped damaged line " << lineNo << " of " << DATA_FILE << ".\n";
        }

        SortStats stats;
        mergeSort(recs, recordBefore, stats);
        insertMedianFirst(recs, 0, recs.size() - 1);
        dirty = false;
        return true;
    }

    // Remove everything (used before reloading and when the program closes).
    void clearAll() {
        DynamicArray<int> ys;
        tree.inorder(ys);
        for (int i = 0; i < ys.size(); i++) {
            YearRecord* r = find(ys[i]);
            YearRecord* removed = nullptr;
            tree.remove(ys[i], removed);
            index.remove(ys[i]);
            delete r;
        }
        UndoAction u;
        while (undo.pop(u)) {
            if (u.type == UA_DELYEAR) delete u.rec;
        }
        basket.clear();
        basePrices.clear();
        pbsBase.clear();
        pbsBaseYear = 0;
        basketBase = 0;
    }
};

// The one and only data store used by the whole program.
static DataStore store;

// Calc.h
// All the economic calculations. These functions NEVER print or ask the user anything.
// They return true when the answer could be calculated, and false (with a reason in 'why')
// when something is missing. Missing is never treated as zero.


// ================================================================= GDP
inline double listTotal(LinkedList<Entry>& list) {
    double total = 0;
    for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) total += p->data.value();
    return total;
}

// mode 0 = nominal, 1 = real. Total of one component (needs entries or an explicit "zero").
inline bool compTotal(YearRecord* r, int mode, int comp, double& out) {
    if (store.modeOf(r, mode) != 2) return false;
    LinkedList<Entry>& list = store.items(r, mode, comp);
    if (list.size() > 0) {
        out = listTotal(list);
        return true;
    }
    bool zero = (mode == 0) ? r->nomZero[comp] : r->realZero[comp];
    if (zero) {
        out = 0;
        return true;
    }
    return false;
}

// GDP of a year. Full amount, or C + I + G + (X - M) from sector entries.
inline bool gdpOf(YearRecord* r, int mode, double& out, string& why) {
    if (r == nullptr) {
        why = "no data for this year";
        return false;
    }
    int m = store.modeOf(r, mode);
    if (m == 0) {
        why = string(mode == 0 ? "nominal" : "real") + " GDP not entered";
        return false;
    }
    if (m == 1) {
        out = (mode == 0) ? r->nomFull : r->realFull;
        return true;
    }
    double t[NCOMP];
    for (int c = 0; c < NCOMP; c++) {
        if (!compTotal(r, mode, c, t[c])) {
            why = string(COMP_NAME[c]) + " not entered";
            return false;
        }
    }
    out = t[COMP_C] + t[COMP_I] + t[COMP_G] + (t[COMP_X] - t[COMP_M]);
    return true;
}

inline bool nominalGdp(int year, double& out, string& why) {
    return gdpOf(store.find(year), 0, out, why);
}

inline bool realGdp(int year, double& out, string& why) {
    return gdpOf(store.find(year), 1, out, why);
}

// Nominal component value (only when GDP was entered by sector).
inline bool nominalComp(int year, int comp, double& out) {
    YearRecord* r = store.find(year);
    if (r == nullptr) return false;
    return compTotal(r, 0, comp, out);
}

// Net exports = X - M
inline bool netExports(int year, double& out) {
    double x, m;
    if (!nominalComp(year, COMP_X, x) || !nominalComp(year, COMP_M, m)) return false;
    out = x - m;
    return true;
}

// GDP deflator = nominal / real x 100 (or the typed deflator).
inline bool deflatorOf(int year, double& out, string& why) {
    YearRecord* r = store.find(year);
    if (r != nullptr && r->f[F_DEFL].has) {
        out = r->f[F_DEFL].v;
        return true;
    }
    double n, re;
    string w1, w2;
    if (!nominalGdp(year, n, w1)) { why = w1; return false; }
    if (!realGdp(year, re, w2)) { why = w2; return false; }
    if (re <= 0) { why = "real GDP is zero"; return false; }
    out = n / re * 100.0;
    return true;
}

// Growth % between year-1 and year. mode 0 = nominal, 1 = real.
inline bool gdpGrowth(int year, int mode, double& out, string& why) {
    double now, before;
    string w;
    if (!gdpOf(store.find(year), mode, now, w)) { why = intText(year) + ": " + w; return false; }
    if (!gdpOf(store.find(year - 1), mode, before, w)) { why = intText(year - 1) + ": " + w; return false; }
    if (before == 0) { why = "previous year GDP is zero"; return false; }
    out = (now - before) / before * 100.0;
    return true;
}

inline bool perCapita(int year, int mode, double& out, string& why) {
    double g;
    if (!gdpOf(store.find(year), mode, g, why)) return false;
    YearRecord* r = store.find(year);
    if (!r->f[F_POP].has || r->f[F_POP].v <= 0) {
        why = "population missing";
        return false;
    }
    out = g / (r->f[F_POP].v * 1e6);   // GDP in Rs. / people = Rs. per person
    return true;
}

// ================================================================= CPI
// Three kinds of CPI exist. They are NEVER added together or mixed in one calculation:
//   1. PBS-weighted CPI   : fixed official PBS 2015-16 national group weights with price relatives
//   2. Custom Laspeyres   : the user's own basket with fixed user-defined base quantities
//   3. Manually entered   : a published CPI index typed by the user (an aggregate value only)
enum { SRC_NONE = 0, SRC_MANUAL, SRC_CUSTOM, SRC_PBS };

inline string srcName(int s) {
    if (s == SRC_MANUAL) return "Manually entered historical CPI";
    if (s == SRC_CUSTOM) return "Custom Laspeyres CPI";
    if (s == SRC_PBS) return "PBS-weighted CPI";
    return "none";
}

// Find the current-year price of a custom basket item in a year record.
inline bool basketPriceOf(YearRecord* r, const string& name, double& price) {
    for (LinkedList<PriceEntry>::Node* p = r->basketPrices.first(); p != nullptr; p = p->next) {
        if (p->data.name == name) {
            price = p->data.price;
            return true;
        }
    }
    return false;
}

// Find the stored price of one PBS commodity (in the base-year list or in a year's list).
inline bool pbsFind(LinkedList<PbsPrice>& list, int cov, int idx, double& price) {
    for (LinkedList<PbsPrice>::Node* p = list.first(); p != nullptr; p = p->next) {
        if (p->data.cov == cov && p->data.idx == idx) {
            price = p->data.price;
            return true;
        }
    }
    return false;
}

struct PbsResult {
    int used;           // items with both a base price and a price for the year
    int missing;        // items without one of the two prices
    int groupsUsed;     // groups that have at least one usable item
    double weightUsed;  // sum of the official weights of those groups
    double cpi;
    PbsResult() : used(0), missing(0), groupsUsed(0), weightUsed(0), cpi(0) {}
};

// Group index = average of the price relatives (Pit / Pi0 x 100) of the items entered in the group.
// PBS-weighted CPI = sum(Wg x group index) / sum(Wg) over the groups that have items, where Wg is
// the FIXED official national weight of the group. Missing prices are left out (never zero).
inline bool pbsGroupIndex(YearRecord* r, int g, double& index, int& used, int& missing) {
    double sum = 0;
    used = 0;
    missing = 0;
    for (int i = 0; i < N_ITEMS; i++) {
        if (PBS_ITEMS[i].group != g) continue;
        double p0 = 0, pt = 0;
        if (pbsFind(store.pbsBase, 0, i, p0) && pbsFind(r->pbsPrices, 0, i, pt) && p0 > 0) {
            sum += pt / p0 * 100.0;
            used++;
        } else {
            missing++;
        }
    }
    if (used == 0) return false;
    index = sum / used;
    return true;
}

inline bool cpiPbs(YearRecord* r, PbsResult& res, string& why) {
    res = PbsResult();
    if (store.pbsBaseYear == 0) {
        why = "no PBS base year / base prices entered";
        return false;
    }
    if (r->year == store.pbsBaseYear) {   // the base year is 100 by definition
        res.used = N_ITEMS;
        res.groupsUsed = NGROUPS;
        res.weightUsed = groupWeightTotal();
        res.cpi = 100;
        return true;
    }
    double top = 0;
    for (int g = 0; g < NGROUPS; g++) {
        double index = 0;
        int used = 0, missing = 0;
        bool ok = pbsGroupIndex(r, g, index, used, missing);
        res.used += used;
        res.missing += missing;
        if (!ok) continue;
        top += NATIONAL_GROUP_WEIGHT[g] * index;
        res.weightUsed += NATIONAL_GROUP_WEIGHT[g];
        res.groupsUsed++;
    }
    if (res.groupsUsed == 0) {
        why = "no item has both a base price and a " + intText(r->year) + " price";
        return false;
    }
    res.cpi = top / res.weightUsed;
    return true;
}

// Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100. Every item needs Q0, P0 and Pt.
inline bool cpiCustom(YearRecord* r, double& out, string& why) {
    if (store.basket.size() == 0) {
        why = "no custom basket created";
        return false;
    }
    if (store.basketBase == 0) {
        why = "no base year chosen for the custom basket";
        return false;
    }
    double sumBase = 0, sumNow = 0;
    for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
        if (p->data.qty <= 0 || p->data.basePrice <= 0) {
            why = "base quantity or base price of '" + p->data.name + "' is missing";
            return false;
        }
        double price = 0;
        if (r->year == store.basketBase) {
            price = p->data.basePrice;
        } else if (!basketPriceOf(r, p->data.name, price)) {
            why = "price of '" + p->data.name + "' missing for " + intText(r->year);
            return false;
        }
        sumBase += p->data.basePrice * p->data.qty;
        sumNow += price * p->data.qty;
    }
    out = sumNow / sumBase * 100.0;
    return true;
}

// CPI of a year with its kind: a typed index if there is one, otherwise a calculated one.
inline bool cpiOfSrc(int year, double& out, string& why, int& src) {
    src = SRC_NONE;
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        why = "no data for " + intText(year);
        return false;
    }
    if (r->f[F_CPI].has) {
        out = r->f[F_CPI].v;
        src = SRC_MANUAL;
        return true;
    }
    string whyCustom, whyPbs;
    if (cpiCustom(r, out, whyCustom)) { src = SRC_CUSTOM; return true; }
    PbsResult res;
    if (cpiPbs(r, res, whyPbs)) { out = res.cpi; src = SRC_PBS; return true; }
    if (store.basket.size() > 0) why = whyCustom;
    else if (store.pbsBaseYear != 0) why = whyPbs;
    else why = "no CPI entered or calculated";
    return false;
}

inline bool cpiOf(int year, double& out, string& why) {
    int src = SRC_NONE;
    return cpiOfSrc(year, out, why, src);
}

// Inflation = (CPI now - CPI before) / CPI before x 100. Both CPIs must be of the same kind.
inline bool cpiInflation(int year, double& out, string& why) {
    double now = 0, before = 0;
    int s1 = SRC_NONE, s2 = SRC_NONE;
    string w;
    if (!cpiOfSrc(year, now, w, s1)) { why = "CPI " + intText(year) + ": " + w; return false; }
    if (!cpiOfSrc(year - 1, before, w, s2)) { why = "CPI " + intText(year - 1) + ": " + w; return false; }
    if (s1 != s2) {
        why = "CPI " + intText(year) + " is a " + srcName(s1) + " but CPI " + intText(year - 1) + " is a " + srcName(s2)
              + " (different kinds are not mixed)";
        return false;
    }
    if (before == 0) { why = "previous CPI is zero"; return false; }
    out = (now - before) / before * 100.0;
    return true;
}

inline bool deflatorInflation(int year, double& out, string& why) {
    double now, before;
    string w;
    if (!deflatorOf(year, now, w)) { why = "deflator " + intText(year) + ": " + w; return false; }
    if (!deflatorOf(year - 1, before, w)) { why = "deflator " + intText(year - 1) + ": " + w; return false; }
    if (before == 0) { why = "previous deflator is zero"; return false; }
    out = (now - before) / before * 100.0;
    return true;
}

// ================================================================= other analysis
// National saving: needs GDP (as income Y), C, G, tax revenue and transfers.
struct SavingResult {
    double Y, C, G, T, tax, transfers;
    double privateSaving, publicSaving, nationalSaving, rate;
};

inline bool nationalSaving(int year, SavingResult& s, string& missing) {
    YearRecord* r = store.find(year);
    missing = "";
    if (r == nullptr) {
        missing = "no data for this year";
        return false;
    }
    string w;
    bool ok = true;
    if (!nominalGdp(year, s.Y, w)) { missing += "nominal GDP, "; ok = false; }
    if (!nominalComp(year, COMP_C, s.C)) { missing += "consumption (by sector), "; ok = false; }
    if (!nominalComp(year, COMP_G, s.G)) { missing += "government spending (by sector), "; ok = false; }
    if (!r->f[F_TAX].has) { missing += "tax revenue, "; ok = false; }
    if (!r->f[F_TRANS].has) { missing += "transfers, "; ok = false; }
    if (!ok) return false;
    s.tax = r->f[F_TAX].v;
    s.transfers = r->f[F_TRANS].v;
    s.T = s.tax - s.transfers;
    s.privateSaving = s.Y - s.T - s.C;
    s.publicSaving = s.T - s.G;
    s.nationalSaving = s.Y - s.C - s.G;
    s.rate = (s.Y != 0) ? s.nationalSaving / s.Y * 100.0 : 0;
    return true;
}

// ================================================================= statistics
inline double meanOf(double* a, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) s += a[i];
    return n > 0 ? s / n : 0;
}

// Pearson correlation r, and the regression line y = a + b x.
struct Fit {
    double a, b, r, r2;
    int n;
};

inline bool linearFit(double* x, double* y, int n, Fit& f) {
    f.n = n;
    if (n < 2) return false;
    double sx = 0, sy = 0, sxy = 0, sxx = 0, syy = 0;
    for (int i = 0; i < n; i++) {
        sx += x[i];
        sy += y[i];
        sxy += x[i] * y[i];
        sxx += x[i] * x[i];
        syy += y[i] * y[i];
    }
    double denX = n * sxx - sx * sx;
    double denY = n * syy - sy * sy;
    if (denX == 0) return false;
    f.b = (n * sxy - sx * sy) / denX;
    f.a = sy / n - f.b * (sx / n);
    if (denY == 0) {
        f.r = 0;      // y never changes: no correlation can be measured
        f.r2 = 0;
        return true;
    }
    f.r = (n * sxy - sx * sy) / std::sqrt(denX * denY);
    f.r2 = f.r * f.r;
    return true;
}

// ================================================================= indicators (for ranking and relationships)
enum {
    IND_REAL_GROWTH = 0, IND_NOM_GROWTH, IND_CPI_INFL, IND_DEFL_INFL, IND_NOM_GDP, IND_REAL_GDP,
    IND_POP, IND_UNEMP, IND_INV_SHARE, IND_EXP_SHARE, IND_CONS_SHARE, IND_PERCAPITA
};
const int NIND = 12;
static const char* const IND_NAME[NIND] = {
    "Real GDP growth (%)", "Nominal GDP growth (%)", "CPI inflation (%)", "Deflator inflation (%)",
    "Nominal GDP", "Real GDP", "Population (millions)", "Unemployment (%)",
    "Investment (% of GDP)", "Exports (% of GDP)", "Consumption (% of GDP)", "GDP per capita (nominal)"
};

inline bool shareOfGdp(int year, int comp, double& out) {
    double c, g;
    string w;
    if (!nominalComp(year, comp, c)) return false;
    if (!nominalGdp(year, g, w) || g == 0) return false;
    out = c / g * 100.0;
    return true;
}

inline bool indicatorValue(int ind, int year, double& out) {
    string w;
    YearRecord* r = store.find(year);
    if (r == nullptr) return false;
    switch (ind) {
        case IND_REAL_GROWTH: return gdpGrowth(year, 1, out, w);
        case IND_NOM_GROWTH: return gdpGrowth(year, 0, out, w);
        case IND_CPI_INFL: return cpiInflation(year, out, w);
        case IND_DEFL_INFL: return deflatorInflation(year, out, w);
        case IND_NOM_GDP: return nominalGdp(year, out, w);
        case IND_REAL_GDP: return realGdp(year, out, w);
        case IND_POP:
            if (!r->f[F_POP].has) return false;
            out = r->f[F_POP].v;
            return true;
        case IND_UNEMP:
            if (!r->f[F_UNEMP].has) return false;
            out = r->f[F_UNEMP].v;
            return true;
        case IND_INV_SHARE: return shareOfGdp(year, COMP_I, out);
        case IND_EXP_SHARE: return shareOfGdp(year, COMP_X, out);
        case IND_CONS_SHARE: return shareOfGdp(year, COMP_C, out);
        case IND_PERCAPITA: return perCapita(year, 0, out, w);
    }
    return false;
}

// ================================================================= ranking
struct YearValue {
    int year;
    double value;
    YearValue() : year(0), value(0) {}
};

inline bool lowToHigh(const YearValue& a, const YearValue& b) { return a.value < b.value; }
inline bool highToLow(const YearValue& a, const YearValue& b) { return a.value > b.value; }

// Top-K using a heap of size K. highest = true gives the K biggest values (best first).
inline void topK(DynamicArray<YearValue>& all, int k, bool highest, DynamicArray<YearValue>& result, long& comparisons) {
    // For the K biggest we keep a min-heap (the smallest kept value sits on top and is thrown out).
    // For the K smallest we keep a max-heap (the biggest kept value sits on top and is thrown out).
    MinHeap<YearValue> heap(highest ? lowToHigh : highToLow);
    for (int i = 0; i < all.size(); i++) {
        heap.insert(all[i]);
        if (heap.size() > k) {
            YearValue thrown;
            heap.extractMin(thrown);
        }
    }
    comparisons = heap.comparisons;
    DynamicArray<YearValue> reversed;
    YearValue v;
    while (heap.extractMin(v)) reversed.push_back(v);
    for (int i = reversed.size() - 1; i >= 0; i--) result.push_back(reversed[i]);   // best first
}

// Table.h
// A small table: header names and rows of text cells.
// Used to show tables on screen and to export them as CSV files (fstream).


struct Table {
    string title;
    string head[14];
    int cols;
    DynamicArray<string> cells;   // row r, column c  ->  cells[r * cols + c]

    Table() : cols(0) {}

    void setHeaders(int n, const char* const names[]) {
        cols = n;
        for (int i = 0; i < n; i++) head[i] = names[i];
    }

    int rows() { return cols == 0 ? 0 : cells.size() / cols; }

    void addCell(const string& s) { cells.push_back(s); }

    void print() {
        cout << "\n" << title << "\n";
        int width[14];
        for (int c = 0; c < cols; c++) {
            width[c] = (int)head[c].size();
            for (int r = 0; r < rows(); r++) {
                int len = (int)cells[r * cols + c].size();
                if (len > width[c]) width[c] = len;
            }
        }
        int total = 0;
        for (int c = 0; c < cols; c++) total += width[c] + 2;
        cout << rep('-', total) << "\n";
        for (int c = 0; c < cols; c++) cout << padL(head[c], width[c]) << "  ";
        cout << "\n" << rep('-', total) << "\n";
        if (rows() == 0) cout << "(no rows)\n";
        for (int r = 0; r < rows(); r++) {
            for (int c = 0; c < cols; c++) cout << padL(cells[r * cols + c], width[c]) << "  ";
            cout << "\n";
        }
        cout << rep('-', total) << "\n";
    }

    bool exportCsv(const string& fileName) {
        std::ofstream out(fileName.c_str());
        if (!out) return false;
        for (int c = 0; c < cols; c++) {
            out << cleanName(head[c]);
            if (c < cols - 1) out << ",";
        }
        out << "\n";
        for (int r = 0; r < rows(); r++) {
            for (int c = 0; c < cols; c++) {
                out << cleanName(cells[r * cols + c]);
                if (c < cols - 1) out << ",";
            }
            out << "\n";
        }
        out.flush();
        return (bool)out;
    }

    // Show it, then offer to save as a CSV file.
    void showAndOffer(const string& fileBase) {
        print();
        if (rows() > 0 && askYes("Save this table as a CSV file?")) {
            string name = fileBase + "_" + fileStamp() + ".csv";
            if (exportCsv(name)) cout << "  Saved as " << name << "\n";
            else cout << "  Could not write the file " << name << ".\n";
        }
    }
};


// ######################################################################
// MENUS (one module each)
// ######################################################################

// Common.h
// Helpers shared by the menus: choosing a year, asking for a missing number, ranking screen.


// "+ 1.2345" or "- 1.2345", so a negative slope does not print as "+ -1.2345".
inline string signedTerm(double b) {
    if (b < 0) return "- " + money(-b, 4);
    return "+ " + money(b, 4);
}

// Defined later in ReportMenu.h
inline void saveYearSummaryReport(int year);

// Ask for a year. Returns 0 if the user cancels.
inline int askYear(const string& prompt) {
    DynamicArray<int> ys;
    store.years(ys);
    if (ys.size() > 0) {
        cout << "Years with data: ";
        for (int i = 0; i < ys.size(); i++) cout << ys[i] << " ";
        cout << "\n";
    }
    while (true) {
        int y = readInt(prompt + " (1960-2100, 0 = cancel): ", 0, 2100);
        if (y == 0) return 0;
        if (y >= 1960) return y;
        cout << "  The year must be from 1960 to 2100.\n";
    }
}

// If a simple input (population, tax, ...) is missing, ask for it here and save it.
inline bool ensureField(int year, int field, double& v) {
    YearRecord* r = store.find(year);
    if (r != nullptr && r->f[field].has) {
        v = r->f[field].v;
        return true;
    }
    cout << "  " << FIELD_NAME[field] << " for " << year << " is missing.\n";
    if (!askYes("  Enter it now (it will be saved)?")) return false;
    v = readNumber(string("  ") + FIELD_NAME[field] + ": ", FIELD_MIN[field], FIELD_MAX[field],
                   FIELD_MIN_INCLUSIVE[field]);
    store.setField(store.getOrCreate(year), field, v);
    cout << "  Saved.\n";
    return true;
}

// Short text for a GDP calculation result.
inline string gdpText(int year, int mode) {
    double v = 0;
    string w;
    if (gdpOf(store.find(year), mode, v, w)) return money(v);
    return "N/A";
}

// ---------------------------------------------------------------- ranking screen
// Used by GDP Management and Inflation. 'inds' are the indicators the user may rank.
inline void rankingScreen(const string& title, const int inds[], int nInds) {
    cout << "\n" << title << "\nChoose the measure:\n";
    for (int i = 0; i < nInds; i++) cout << "  " << (i + 1) << ". " << IND_NAME[inds[i]] << "\n";
    cout << "  0. Back\n";
    int c = readInt("Choose: ", 0, nInds);
    if (c == 0) return;
    int ind = inds[c - 1];

    DynamicArray<int> ys;
    store.years(ys);
    DynamicArray<YearValue> all;
    int skipped = 0;
    for (int i = 0; i < ys.size(); i++) {
        double v = 0;
        if (indicatorValue(ind, ys[i], v)) {
            YearValue yv;
            yv.year = ys[i];
            yv.value = v;
            all.push_back(yv);
        } else {
            skipped++;
        }
    }
    if (all.size() == 0) {
        cout << "  No year has this value yet (" << IND_NAME[ind] << ").\n";
        return;
    }
    if (skipped > 0) cout << "  " << skipped << " year(s) skipped because the value is missing.\n";

    SortStats stats;
    mergeSort(all, lowToHigh, stats);   // merge sort: O(n log n), stable
    int n = all.size();
    cout << "\nLowest : " << all[0].year << "  (" << money(all[0].value) << ")\n";
    cout << "Highest: " << all[n - 1].year << "  (" << money(all[n - 1].value) << ")\n";

    cout << "\n1. Rank lowest to highest\n2. Rank highest to lowest\n";
    int order = readInt("Choose: ", 1, 2);
    const char* heads[3] = {"Rank", "Year", IND_NAME[ind]};
    Table t;
    t.title = string("RANKING OF YEARS BY ") + IND_NAME[ind] + (order == 1 ? " (lowest first)" : " (highest first)");
    t.setHeaders(3, heads);
    for (int i = 0; i < n; i++) {
        int pos = (order == 1) ? i : n - 1 - i;
        t.addCell(intText(i + 1));
        t.addCell(intText(all[pos].year));
        t.addCell(money(all[pos].value));
    }
    t.showAndOffer("Ranking");
    cout << "Merge sort used " << stats.comparisons << " comparisons.\n";

    int k = readInt("\nTop-K with a min-heap: enter K (0 to skip): ", 0, n);
    if (k > 0) {
        cout << "1. K highest   2. K lowest\n";
        int which = readInt("Choose: ", 1, 2);
        DynamicArray<YearValue> best;
        long comps = 0;
        topK(all, k, which == 1, best, comps);
        cout << "\n" << (which == 1 ? "Top " : "Bottom ") << k << " years (heap comparisons: " << comps << ")\n";
        for (int i = 0; i < best.size(); i++) {
            cout << "  " << (i + 1) << ". " << best[i].year << "  " << money(best[i].value) << "\n";
        }
    }
    store.addHistory(string("Ranking of years by ") + IND_NAME[ind] + " | merge sort | " + intText(n) + " years ranked");
}

// GdpMenu.h
// Module 1: GDP Management


// ------------------------------------------------------------------ base-year price
// Order: (1) the base year's own sector data, (2) the stored base-year prices, (3) ask the user.
inline double getBasePrice(int baseYear, int comp, const string& sector) {
    YearRecord* b = store.find(baseYear);
    if (b != nullptr && b->nomMode == 2) {
        int pos = findEntry(b->nomItems[comp], sector);
        if (pos >= 0) return b->nomItems[comp].get(pos).price;
    }
    double p = 0;
    if (store.findStoredBasePrice(baseYear, comp, sector, p)) return p;
    cout << "  The " << baseYear << " price of '" << sector << "' is not stored.\n";
    p = readPositive("  Enter the base-year price: ");
    store.saveBasePrice(baseYear, comp, sector, p);
    return p;
}

// ------------------------------------------------------------------ GDP total screen
inline void showGdpTotal(YearRecord* r, int mode) {
    cout << "\n" << (mode == 0 ? "NOMINAL" : "REAL") << " GDP for " << r->year;
    if (mode == 1 && r->realBase > 0) cout << " (base year " << r->realBase << ")";
    cout << "\n" << rep('-', 56) << "\n";
    if (store.modeOf(r, mode) == 1) {
        cout << "Entered as a full amount.\n";
    } else if (store.modeOf(r, mode) == 2) {
        for (int c = 0; c < NCOMP; c++) {
            double t = 0;
            cout << "  " << padR(COMP_NAME[c], 28);
            if (compTotal(r, mode, c, t)) cout << padL(money(t), 16) << "\n";
            else cout << padL("not entered", 16) << "\n";
        }
        double x = 0, m = 0;
        if (compTotal(r, mode, COMP_X, x) && compTotal(r, mode, COMP_M, m)) {
            cout << "  " << padR("Net exports (X - M)", 28) << padL(money(x - m), 16) << "\n";
        }
    }
    double g = 0;
    string why;
    cout << rep('-', 56) << "\n";
    if (gdpOf(r, mode, g, why)) {
        cout << "  " << padR(mode == 0 ? "NOMINAL GDP" : "REAL GDP", 28) << padL(money(g), 16) << "  " << store.scaleLabel << "\n";
    } else {
        cout << "  GDP cannot be calculated yet: " << why << ".\n";
    }
}

// ------------------------------------------------------------------ sector entries of one component
inline void showEntries(YearRecord* r, int mode, int comp) {
    LinkedList<Entry>& list = store.items(r, mode, comp);
    cout << "\n" << COMP_NAME[comp] << " - " << (mode == 0 ? "nominal" : "real (base year " + intText(r->realBase) + ")") << "\n";
    if (list.size() == 0) {
        bool zero = (mode == 0) ? r->nomZero[comp] : r->realZero[comp];
        cout << (zero ? "  Marked as zero.\n" : "  No data entered.\n");
        return;
    }
    cout << "  " << padR("No.", 4) << padR("Sector", 18) << padL(mode == 0 ? "Price" : "Base price", 12)
         << padL("Quantity", 12) << padL("Value", 16) << "\n";
    int i = 1;
    for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) {
        cout << "  " << padR(intText(i), 4) << padR(p->data.sector, 18) << padL(money(p->data.price), 12)
             << padL(money(p->data.qty), 12) << padL(money(p->data.value()), 16) << "\n";
        i++;
    }
    cout << "  " << padR("", 46) << padL(money(listTotal(list)), 16) << "  (total)\n";
}

inline void compItemsMenu(YearRecord* r, int mode, int comp) {
    const char* nomItems[] = {"Add a sector", "Update a sector", "Delete a sector", "Mark this component as zero"};
    const char* realItems[] = {"Add a sector", "Update a sector", "Delete a sector", "Mark this component as zero",
                               "Fill sectors from this year's nominal data"};
    while (true) {
        showEntries(r, mode, comp);
        int n = (mode == 0) ? 4 : 5;
        int c = showMenu(string(COMP_NAME[comp]), mode == 0 ? nomItems : realItems, n, "Return");
        LinkedList<Entry>& list = store.items(r, mode, comp);
        if (c == 0) return;

        if (c == 1) {   // ---- add
            string sector;
            if (!pickFromList(string("Choose the sector for ") + COMP_NAME[comp], sectorList(comp), sectorCount(comp), sector, true)) continue;
            if (findEntry(list, sector) >= 0) {
                cout << "  '" << sector << "' already exists for this year. Use Update instead.\n";
                continue;
            }
            double price = 0, qty = 0;
            if (mode == 0) {
                price = readPositive("  Price per unit: ");
            } else {
                price = getBasePrice(r->realBase, comp, sector);
                cout << "  Base-year price: " << money(price) << "\n";
            }
            qty = readPositive(mode == 0 ? "  Quantity: " : "  Quantity in this year: ");
            store.addEntry(r, mode, comp, sector, price, qty);
            cout << "  Value = " << money(price) << " x " << money(qty) << " = " << money(price * qty) << "\n";
            cout << "  Component total so far: " << money(listTotal(list)) << " " << store.scaleLabel << "\n";
        } else if (c == 2) {   // ---- update
            if (list.size() == 0) { cout << "  Nothing to update.\n"; continue; }
            int pos = readInt("  Number of the sector to update (0 = cancel): ", 0, list.size());
            if (pos == 0) continue;
            double price = 0, qty = 0;
            if (mode == 0) price = readPositive("  New price per unit: ");
            else price = readPositive("  New base-year price: ");
            qty = readPositive("  New quantity: ");
            store.updateEntry(r, mode, comp, pos - 1, price, qty);
            if (mode == 1) store.saveBasePrice(r->realBase, comp, list.get(pos - 1).sector, price);
            cout << "  Updated. Component total: " << money(listTotal(list)) << " " << store.scaleLabel << "\n";
        } else if (c == 3) {   // ---- delete
            if (list.size() == 0) { cout << "  Nothing to delete.\n"; continue; }
            int pos = readInt("  Number of the sector to delete (0 = cancel): ", 0, list.size());
            if (pos == 0) continue;
            if (askYes("  Delete '" + list.get(pos - 1).sector + "'?")) {
                store.deleteEntry(r, mode, comp, pos - 1);
                cout << "  Deleted.\n";
            }
        } else if (c == 4) {   // ---- explicit zero
            if (list.size() > 0) {
                cout << "  This component has sectors. Delete them first.\n";
            } else if (askYes("  Confirm that " + string(COMP_NAME[comp]) + " is zero for this year?")) {
                if (mode == 0) r->nomZero[comp] = true; else r->realZero[comp] = true;
                store.dirty = true;
                cout << "  Marked as zero.\n";
            }
        } else if (c == 5) {   // ---- real GDP: copy the sectors of the nominal data
            if (r->nomMode != 2 || r->nomItems[comp].size() == 0) {
                cout << "  This year has no nominal sector entries for this component.\n";
                continue;
            }
            int added = 0;
            for (LinkedList<Entry>::Node* p = r->nomItems[comp].first(); p != nullptr; p = p->next) {
                if (findEntry(list, p->data.sector) >= 0) continue;
                double price = getBasePrice(r->realBase, comp, p->data.sector);
                store.addEntry(r, 1, comp, p->data.sector, price, p->data.qty);
                added++;
            }
            cout << "  " << added << " sector(s) added using the nominal quantities and base-year prices.\n";
        }
    }
}

// ------------------------------------------------------------------ add GDP (full or by item)
inline int chooseBaseYear(YearRecord* r) {
    if (r != nullptr && r->realMode == 2 && r->realBase > 0) {
        bool hasItems = false;
        for (int c = 0; c < NCOMP; c++) {
            if (r->realItems[c].size() > 0) hasItems = true;
        }
        if (hasItems) {
            cout << "  This year's real GDP already uses base year " << r->realBase << ".\n";
            return r->realBase;
        }
    }
    int b = askYear("  Select the BASE year");
    return b;
}

inline void gdpEntryFlow(int mode, int year) {
    const char* items[] = {"Add Full (type the total amount)", "Add by Item (sector by sector)"};
    string name = (mode == 0) ? "NOMINAL GDP" : "REAL GDP";
    while (true) {
        int c = showMenu(name + " - " + intText(year), items, 2);
        if (c == 0) return;
        YearRecord* existing = store.find(year);
        int base = 0;
        if (mode == 1) {
            base = chooseBaseYear(existing);
            if (base == 0) continue;
        }
        if (c == 1) {
            if (existing != nullptr && store.modeOf(existing, mode) == 2) {
                if (!askYes("  Sector entries exist. A full amount will replace them (they are kept but not used). Continue?")) continue;
            }
            double amount = readPositive("  Total " + name + " (" + store.scaleLabel + "): ");
            YearRecord* r = store.getOrCreate(year);
            store.setMode(r, mode, 1, amount, base);
            cout << "  Saved: " << name << " " << year << " = " << money(amount) << "\n";
            store.addHistory(name + " " + intText(year) + " | entered in full | " + money(amount));
            return;
        }
        // add by item
        YearRecord* r = store.getOrCreate(year);
        if (store.modeOf(r, mode) != 2 || (mode == 1 && r->realBase != base)) {
            store.setMode(r, mode, 2, 0, base);
        }
        while (true) {
            const char* comps[] = {COMP_NAME[0], COMP_NAME[1], COMP_NAME[2], COMP_NAME[3], COMP_NAME[4], "Show GDP total"};
            int k = showMenu(name + " by item - " + intText(year), comps, 6, "Return");
            if (k == 0) break;
            if (k == 6) showGdpTotal(r, mode);
            else compItemsMenu(r, mode, k - 1);
        }
        showGdpTotal(r, mode);
        double g = 0;
        string why;
        if (gdpOf(r, mode, g, why)) store.addHistory(name + " " + intText(year) + " | C + I + G + (X - M) | " + money(g));
        return;
    }
}

// If GDP is missing for a year, offer to enter it and try again.
inline bool ensureGdp(int year, int mode, double& out) {
    string why;
    if (gdpOf(store.find(year), mode, out, why)) return true;
    cout << "  " << (mode == 0 ? "Nominal" : "Real") << " GDP for " << year << " is not available (" << why << ").\n";
    if (!askYes("  Enter it now?")) return false;
    gdpEntryFlow(mode, year);
    return gdpOf(store.find(year), mode, out, why);
}

// ------------------------------------------------------------------ 3. deflator
inline void deflatorScreen() {
    banner("GDP DEFLATOR");
    int year = askYear("Year");
    if (year == 0) return;
    YearRecord* r = store.find(year);
    if (r != nullptr && r->f[F_DEFL].has) {
        cout << "Typed deflator for " << year << ": " << money(r->f[F_DEFL].v) << "\n";
        return;
    }
    double n = 0, re = 0;
    if (!ensureGdp(year, 0, n)) return;
    if (!ensureGdp(year, 1, re)) return;
    if (re <= 0) {
        cout << "  Real GDP is zero, so the deflator cannot be calculated.\n";
        return;
    }
    double d = n / re * 100.0;
    r = store.find(year);
    cout << "\nGDP Deflator = (Nominal GDP / Real GDP) x 100\n";
    cout << "             = (" << money(n) << " / " << money(re) << ") x 100 = " << money(d) << "\n";
    cout << "Real GDP base year: " << (r->realBase > 0 ? intText(r->realBase) : "not stated") << "\n";
    if (d > 100) cout << "Prices are " << money(d - 100) << "% above the base-year level.\n";
    else if (d < 100) cout << "Prices are " << money(100 - d) << "% below the base-year level.\n";
    else cout << "Prices are at the base-year level.\n";
    store.addHistory("GDP deflator " + intText(year) + " | nominal / real x 100 | " + money(d));
}

// ------------------------------------------------------------------ 4. search
inline void showYearGdp(int year) {
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        cout << "\nNo data entered for " << year << ".\n";
        return;
    }
    banner("GDP DETAILS - " + intText(year));
    string w;
    double v = 0;
    cout << "  " << padR("Nominal GDP", 26) << padL(nominalGdp(year, v, w) ? money(v) : "N/A", 14) << "  " << (nominalGdp(year, v, w) ? "" : "(" + w + ")") << "\n";
    cout << "  " << padR("Real GDP", 26) << padL(realGdp(year, v, w) ? money(v) : "N/A", 14) << "  "
         << (realGdp(year, v, w) ? (r->realBase > 0 ? "(base year " + intText(r->realBase) + ")" : "") : "(" + w + ")") << "\n";
    cout << "  " << padR("GDP deflator", 26) << padL(deflatorOf(year, v, w) ? money(v) : "N/A", 14) << "\n";
    cout << "  " << padR("Nominal growth", 26) << padL(gdpGrowth(year, 0, v, w) ? money(v) + " %" : "N/A", 14) << "\n";
    cout << "  " << padR("Real growth", 26) << padL(gdpGrowth(year, 1, v, w) ? money(v) + " %" : "N/A", 14) << "\n";
    cout << "  " << padR("Population (millions)", 26) << padL(r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A", 14) << "\n";
    cout << "  " << padR("GDP per capita (nominal)", 26) << padL(perCapita(year, 0, v, w) ? money(v) : "N/A", 14) << "\n";

    double gdp = 0;
    bool gdpOk = nominalGdp(year, gdp, w);
    cout << "\n  " << padR("Component", 26) << padL("Amount", 14) << padL("% of GDP", 12) << "\n";
    for (int c = 0; c < 3; c++) {
        double a = 0;
        bool ok = nominalComp(year, c, a);
        cout << "  " << padR(COMP_NAME[c], 26) << padL(ok ? money(a) : "N/A", 14) << padL(pctText(ok && gdpOk, a, gdp), 12) << "\n";
    }
    double nx = 0;
    bool nxOk = netExports(year, nx);
    cout << "  " << padR("Net exports (NX)", 26) << padL(nxOk ? money(nx) : "N/A", 14) << padL(pctText(nxOk && gdpOk, nx, gdp), 12) << "\n";
}

inline void searchGdp() {
    const char* items[] = {"Search a specific year", "Search the last (latest) year", "Show all years in a table"};
    while (true) {
        int c = showMenu("SEARCH GDP", items, 3);
        if (c == 0) return;
        DynamicArray<int> ys;
        store.years(ys);
        if (c == 1) {
            int y = askYear("Year");
            if (y != 0) showYearGdp(y);
        } else if (c == 2) {
            if (ys.size() == 0) cout << "\nNo data entered yet.\n";
            else showYearGdp(ys[ys.size() - 1]);
        } else {
            const char* heads[9] = {"Year", "Nominal", "Real", "Deflator", "C %", "I %", "G %", "NX %", "Per capita"};
            Table t;
            t.title = "ALL GDP VALUES (" + store.scaleLabel + ")";
            t.setHeaders(9, heads);
            for (int i = 0; i < ys.size(); i++) {
                int y = ys[i];
                string w;
                double v = 0, gdp = 0;
                bool gdpOk = nominalGdp(y, gdp, w);
                t.addCell(intText(y));
                t.addCell(gdpOk ? money(gdp) : "N/A");
                t.addCell(realGdp(y, v, w) ? money(v) : "N/A");
                t.addCell(deflatorOf(y, v, w) ? money(v) : "N/A");
                for (int k = 0; k < 3; k++) {
                    double a = 0;
                    t.addCell(pctText(nominalComp(y, k, a) && gdpOk, a, gdp));
                }
                double nx = 0;
                t.addCell(pctText(netExports(y, nx) && gdpOk, nx, gdp));
                t.addCell(perCapita(y, 0, v, w) ? money(v) : "N/A");
            }
            t.showAndOffer("GDP_All");
        }
    }
}

// ------------------------------------------------------------------ 5. per capita
inline void perCapitaScreen() {
    const char* items[] = {"GDP per capita for one year", "Compare per-capita GDP of all years"};
    while (true) {
        int c = showMenu("GDP PER CAPITA", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0) continue;
            cout << "1. Nominal GDP   2. Real GDP\n";
            int mode = readInt("Choose: ", 1, 2) - 1;
            double g = 0, pop = 0;
            if (!ensureGdp(year, mode, g)) continue;
            if (!ensureField(year, F_POP, pop)) continue;
            double pc = g / (pop * 1e6);
            cout << "\nGDP per capita = GDP / (Population x 1,000,000)\n";
            cout << "               = " << money(g) << " / " << money(pop) << " = " << money(pc) << "\n";
            cout << "Unit: Rs. per person (GDP in rupees divided by population x 1,000,000; population is typed in millions).\n";
            store.addHistory(string("GDP per capita ") + intText(year) + (mode == 0 ? " nominal" : " real") + " | GDP / population | " + money(pc));
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[4] = {"Year", "Population", "Nominal per capita", "Real per capita"};
            Table t;
            t.title = "GDP PER CAPITA BY YEAR";
            t.setHeaders(4, heads);
            for (int i = 0; i < ys.size(); i++) {
                double v = 0;
                string w;
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A");
                t.addCell(perCapita(ys[i], 0, v, w) ? money(v) : "N/A");
                t.addCell(perCapita(ys[i], 1, v, w) ? money(v) : "N/A");
            }
            t.showAndOffer("PerCapita");
        }
    }
}

// ------------------------------------------------------------------ 6. growth
inline void growthScreen() {
    const char* items[] = {"Growth rate for one year", "Compare growth of all years"};
    while (true) {
        int c = showMenu("GDP GROWTH RATE", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0) continue;
            cout << "1. Real GDP growth (recommended)   2. Nominal GDP growth\n";
            int mode = (readInt("Choose: ", 1, 2) == 1) ? 1 : 0;
            double now = 0, before = 0;
            if (!ensureGdp(year, mode, now)) continue;
            if (!ensureGdp(year - 1, mode, before)) continue;
            if (before == 0) { cout << "  Previous year GDP is zero.\n"; continue; }
            double g = (now - before) / before * 100.0;
            cout << "\nGrowth = ((GDP " << year << " - GDP " << (year - 1) << ") / GDP " << (year - 1) << ") x 100\n";
            cout << "       = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(g) << " %\n";
            if (mode == 0) cout << "Note: nominal growth includes price changes. Real growth shows the change in output.\n";
            cout << (g >= 0 ? "The economy grew" : "The economy shrank") << " by " << money(g < 0 ? -g : g) << " % compared with " << (year - 1) << ".\n";
            store.addHistory(string("GDP growth ") + intText(year) + (mode == 0 ? " nominal" : " real") + " | (GDPt - GDPt-1) / GDPt-1 x 100 | " + money(g) + " %");
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[3] = {"Year", "Nominal growth %", "Real growth %"};
            Table t;
            t.title = "GDP GROWTH RATES";
            t.setHeaders(3, heads);
            int bestYear = 0, worstYear = 0;
            double best = 0, worst = 0;
            for (int i = 0; i < ys.size(); i++) {
                double n = 0, re = 0;
                string w;
                bool okN = gdpGrowth(ys[i], 0, n, w);
                bool okR = gdpGrowth(ys[i], 1, re, w);
                t.addCell(intText(ys[i]));
                t.addCell(okN ? money(n) : "N/A");
                t.addCell(okR ? money(re) : "N/A");
                if (okR) {
                    if (bestYear == 0 || re > best) { best = re; bestYear = ys[i]; }
                    if (worstYear == 0 || re < worst) { worst = re; worstYear = ys[i]; }
                }
            }
            t.print();
            if (bestYear != 0) {
                cout << "Highest real growth: " << bestYear << " (" << money(best) << " %)\n";
                cout << "Lowest real growth : " << worstYear << " (" << money(worst) << " %)\n";
            }
        }
    }
}

// ------------------------------------------------------------------ 7. component contribution
inline void contributionScreen() {
    banner("GDP COMPONENT CONTRIBUTION");
    int year = askYear("Year");
    if (year == 0) return;
    double gdp = 0;
    if (!ensureGdp(year, 0, gdp)) return;
    YearRecord* r = store.find(year);
    if (r->nomMode != 2) {
        cout << "  GDP for " << year << " was entered as a full amount, so the components are not available.\n";
        return;
    }
    if (gdp == 0) { cout << "  GDP is zero.\n"; return; }
    cout << "\n  " << padR("Component", 26) << padL("Amount", 14) << padL("% of GDP", 12) << "\n";
    for (int c = 0; c < 3; c++) {
        double a = 0;
        bool ok = nominalComp(year, c, a);
        cout << "  " << padR(COMP_NAME[c], 26) << padL(ok ? money(a) : "N/A", 14) << padL(pctText(ok, a, gdp), 12) << "\n";
    }
    double nx = 0;
    bool nxOk = netExports(year, nx);
    cout << "  " << padR("Net exports (X - M)", 26) << padL(nxOk ? money(nx) : "N/A", 14) << padL(pctText(nxOk, nx, gdp), 12) << "\n";
    if (nxOk && nx < 0) cout << "  Net exports are negative: imports are larger than exports (a trade deficit).\n";
    cout << "\nSector shares inside each component:\n";
    for (int c = 0; c < NCOMP; c++) {
        double total = 0;
        if (!compTotal(r, 0, c, total) || total == 0) continue;
        cout << "  " << COMP_NAME[c] << " (" << money(total) << ")\n";
        for (LinkedList<Entry>::Node* p = r->nomItems[c].first(); p != nullptr; p = p->next) {
            cout << "     " << padR(p->data.sector, 18) << padL(money(p->data.value()), 14) << padL(pctText(true, p->data.value(), total), 12) << "\n";
        }
    }
}

// ------------------------------------------------------------------ 8. ranking
inline void gdpRankingScreen() {
    int inds[5] = {IND_NOM_GDP, IND_REAL_GDP, IND_NOM_GROWTH, IND_REAL_GROWTH, IND_PERCAPITA};
    rankingScreen("GDP MAX / MIN AND RANKING", inds, 5);
}

// ------------------------------------------------------------------ 9. summary
inline void summaryScreen() {
    banner("GDP SUMMARY AND DETAILED ANALYSIS");
    int year = askYear("Year");
    if (year == 0) return;
    showYearGdp(year);
    YearRecord* r = store.find(year);
    if (r == nullptr) return;
    cout << "\nObservations:\n";
    string w;
    double gdp = 0, v = 0;
    bool any = false;
    if (nominalGdp(year, gdp, w) && r->nomMode == 2) {
        int bigComp = -1;
        double bigVal = 0;
        for (int c = 0; c < 3; c++) {
            double a = 0;
            if (nominalComp(year, c, a) && (bigComp < 0 || a > bigVal)) { bigComp = c; bigVal = a; }
        }
        if (bigComp >= 0 && gdp != 0) {
            cout << "  - " << COMP_NAME[bigComp] << " is the largest component at " << money(bigVal / gdp * 100) << " % of GDP.\n";
            any = true;
        }
        double nx = 0;
        if (netExports(year, nx)) {
            cout << "  - Net exports are " << (nx >= 0 ? "positive (trade surplus)." : "negative (trade deficit).") << "\n";
            any = true;
        }
    }
    if (gdpGrowth(year, 1, v, w)) {
        cout << "  - Real GDP " << (v >= 0 ? "grew" : "fell") << " by " << money(v < 0 ? -v : v) << " % compared with " << (year - 1) << ".\n";
        any = true;
    } else if (gdpGrowth(year, 0, v, w)) {
        cout << "  - Nominal GDP " << (v >= 0 ? "grew" : "fell") << " by " << money(v < 0 ? -v : v) << " % (real growth needs real GDP for both years).\n";
        any = true;
    }
    if (deflatorOf(year, v, w)) {
        cout << "  - The GDP deflator is " << money(v) << ", so prices are " << (v >= 100 ? "above" : "below") << " the base-year level.\n";
        any = true;
    }
    if (!any) cout << "  - Not enough data yet. Enter more GDP data for this year.\n";
    if (askYes("\nSave this summary as a report file?")) saveYearSummaryReport(year);
}

// ------------------------------------------------------------------ module menu
inline void gdpMenu() {
    const char* items[] = {"Nominal GDP", "Real GDP", "GDP Deflator", "Search GDP", "GDP Per Capita", "GDP Growth Rate",
                           "GDP Component Contribution", "Max / Min and Ranking", "Summary and Detailed Analysis"};
    while (true) {
        int c = showMenu("PAKISTAN GDP MANAGEMENT", items, 9);
        if (c == 0) return;
        if (c == 1 || c == 2) {
            int year = askYear("Year");
            if (year != 0) gdpEntryFlow(c - 1, year);
        } else if (c == 3) deflatorScreen();
        else if (c == 4) searchGdp();
        else if (c == 5) perCapitaScreen();
        else if (c == 6) growthScreen();
        else if (c == 7) contributionScreen();
        else if (c == 8) gdpRankingScreen();
        else if (c == 9) summaryScreen();
    }
}

// InflationMenu.h
// Module 2: Inflation (GDP deflator method and CPI method, CPI by basket)


// Blank input = skip. Otherwise a number greater than 0.
inline bool readOptionalPositive(const string& prompt, double& v) {
    while (true) {
        cout << prompt;
        string s = trim(readLine());
        if (s.empty()) return false;
        double d = 0;
        if (parseDouble(s, d) && d > 0) {
            v = d;
            return true;
        }
        cout << "  Enter a number greater than 0, or press Enter to skip.\n";
    }
}

// ------------------------------------------------------------------ CPI module
// Entry point for each kind of CPI. They share a few small helpers.
const char* const NO_UNIT_TEXT = "not published in the PBS weight table (PBS weights are per commodity)";

inline void pbsSetPrice(LinkedList<PbsPrice>& list, int cov, int idx, double price) {
    for (LinkedList<PbsPrice>::Node* p = list.first(); p != nullptr; p = p->next) {
        if (p->data.cov == cov && p->data.idx == idx) {
            p->data.price = price;
            return;
        }
    }
    PbsPrice e;
    e.cov = cov;
    e.idx = idx;
    e.price = price;
    list.insertBack(e);
}

inline bool yearHasItemPrices(YearRecord* r) {
    return r->basketPrices.size() > 0 || r->pbsPrices.size() > 0;
}

// A manually entered CPI and item prices are never mixed in the same year.
inline bool allowItemPrices(int year) {
    YearRecord* r = store.getOrCreate(year);
    if (!r->f[F_CPI].has) return true;
    cout << "  " << year << " already holds a MANUALLY ENTERED CPI (" << money(r->f[F_CPI].v) << "). Item prices are not mixed with it.\n";
    if (!askYes("  Remove the manual CPI of " + intText(year) + " so item prices can be used?")) return false;
    store.clearField(r, F_CPI);
    return true;
}

inline void showInflationLine(int year, bool prevOk, double now, double prev) {
    if (prevOk && prev != 0) {
        double rate = (now - prev) / prev * 100.0;
        cout << "  Inflation " << (year - 1) << " -> " << year << " = (" << money(now) << " - " << money(prev) << ") / " << money(prev)
             << " x 100 = " << money(rate) << " %\n";
    } else {
        cout << "  Inflation " << (year - 1) << " -> " << year << " = N/A (a CPI of the same kind for " << (year - 1) << " is not available)\n";
    }
}

// ---------------------------------------------- manual (published aggregate) CPI
inline void manualCpiFlow(int year) {
    if (year == 0) year = askYear("Year of the published CPI");
    if (year == 0) return;
    YearRecord* r = store.getOrCreate(year);
    if (yearHasItemPrices(r)) {
        cout << "  " << year << " already has item prices, so its CPI is calculated from them.\n";
        cout << "  A manually entered aggregate CPI is never mixed with an item-calculated CPI.\n";
        return;
    }
    if (r->f[F_CPI].has) cout << "  Current manual CPI of " << year << ": " << money(r->f[F_CPI].v) << " (it will be replaced).\n";
    double v = readPositive("  Published CPI index for " + intText(year) + ": ");
    store.setField(r, F_CPI, v);
    cout << "  Stored as MANUALLY ENTERED historical CPI. It is one aggregate number: it has no item prices or\n";
    cout << "  quantities, so it cannot be used to calculate the CPI of later years.\n";
    store.addHistory("Manual CPI " + intText(year) + " | typed published index | " + money(v));
}

// ---------------------------------------------- PBS-weighted CPI (fixed national group weights)
inline void showPbsGroupItems(int g, LinkedList<PbsPrice>& cur, bool baseMode, DynamicArray<int>& idx) {
    idx.clear();
    cout << "\n" << GROUP_NAME[g] << "  (official national weight " << money(NATIONAL_GROUP_WEIGHT[g]) << ")\n";
    cout << "  " << padR("No.", 5) << padR("Item", 42) << padL("Base price", 12) << padL(baseMode ? "" : "Price", 12) << "\n";
    for (int i = 0; i < N_ITEMS; i++) {
        if (PBS_ITEMS[i].group != g) continue;
        idx.push_back(i);
        double b = 0, c = 0;
        bool hb = pbsFind(store.pbsBase, 0, i, b);
        bool hc = pbsFind(cur, 0, i, c);
        cout << "  " << padR(intText(idx.size()), 5) << padR(PBS_ITEMS[i].name, 42)
             << padL(hb ? money(b) : "N/A", 12) << padL(baseMode ? "" : (hc ? money(c) : "N/A"), 12) << "\n";
    }
}

// group -> item -> price. In base mode the prices entered are the BASE-year prices.
inline void pbsPriceFlow(int year, bool baseMode) {
    YearRecord* r = store.getOrCreate(year);
    LinkedList<PbsPrice>& target = baseMode ? store.pbsBase : r->pbsPrices;
    string what = baseMode ? "base-year (" + intText(year) + ")" : intText(year);
    while (true) {
        cout << "\nPBS CPI groups - entering " << what << " prices\n";
        cout << "  " << padR("No.", 5) << padR("Group", 50) << padL("Weight", 8) << padL("Prices", 9) << "\n";
        for (int g = 0; g < NGROUPS; g++) {
            int total = 0, have = 0;
            for (int i = 0; i < N_ITEMS; i++) {
                if (PBS_ITEMS[i].group != g) continue;
                total++;
                double tmp = 0;
                if (pbsFind(target, 0, i, tmp)) have++;
            }
            cout << "  " << padR(intText(g + 1), 5) << padR(GROUP_NAME[g], 50) << padL(money(NATIONAL_GROUP_WEIGHT[g]), 8)
                 << padL(intText(have) + "/" + intText(total), 9) << "\n";
        }
        int g = readInt("Choose a group (0 = finish): ", 0, NGROUPS);
        if (g == 0) return;
        g--;
        while (true) {
            DynamicArray<int> idx;
            showPbsGroupItems(g, target, baseMode, idx);
            int n = idx.size();
            int c = readInt("Item number (0 = back, " + intText(n + 1) + " = enter every item of this group): ", 0, n + 1);
            if (c == 0) break;
            int from = (c == n + 1) ? 0 : c - 1;
            int to = (c == n + 1) ? n - 1 : c - 1;
            for (int k = from; k <= to; k++) {
                int i = idx[k];
                double b = 0, cur = 0;
                bool hb = pbsFind(store.pbsBase, 0, i, b);
                bool hc = pbsFind(target, 0, i, cur);
                if (c != n + 1) {
                    cout << "\n  Item             : " << PBS_ITEMS[i].name << "\n";
                    cout << "  Group            : " << GROUP_NAME[g] << "\n";
                    cout << "  Official weight  : " << money(NATIONAL_GROUP_WEIGHT[g]) << " (group weight, fixed by PBS 2015-16)\n";
                    cout << "  Stored base price: " << (hb ? money(b) : "N/A") << "\n";
                    if (!baseMode) cout << "  Stored " << year << " price: " << (hc ? money(cur) : "N/A") << "\n";
                }
                string prompt = "  " + string(PBS_ITEMS[i].name) + " - " + what + " price (Rs., Enter = skip): ";
                double price = 0;
                if (!readOptionalPositive(prompt, price)) continue;
                pbsSetPrice(target, 0, i, price);
                store.dirty = true;
            }
        }
    }
}

inline void showPbsResult(int year) {
    YearRecord* r = store.find(year);
    if (r == nullptr) { cout << "  No data for " << year << ".\n"; return; }
    PbsResult res;
    string why;
    if (!cpiPbs(r, res, why)) {
        cout << "\n  CPI: N/A - " << why << ".\n";
        return;
    }
    cout << "\nPBS-WEIGHTED CPI RESULT\n";
    cout << "  Weights          : official PBS 2015-16 national group weights (fixed)\n";
    cout << "  Base year        : " << store.pbsBaseYear << " (CPI = 100)\n";
    cout << "  Selected year    : " << year << "\n";
    cout << "  Method           : PBS-weighted CPI\n";
    if (year == store.pbsBaseYear) {
        cout << "  The CPI of the base year is 100 by definition.\n";
    } else {
        cout << "  Items available  : " << res.used << " of " << N_ITEMS << "\n";
        cout << "  Missing prices   : " << res.missing << " (left out, never treated as zero)\n";
        cout << "  Weight coverage  : " << money(res.weightUsed / groupWeightTotal() * 100.0) << " % (" << res.groupsUsed << " of "
             << NGROUPS << " groups have prices)\n\n";
        cout << "  " << padR("Group", 50) << padL("Weight", 8) << padL("Items", 7) << padL("Index", 9) << padL("Contrib.", 10) << "\n";
        for (int g = 0; g < NGROUPS; g++) {
            double index = 0;
            int used = 0, missing = 0;
            bool ok = pbsGroupIndex(r, g, index, used, missing);
            cout << "  " << padR(GROUP_NAME[g], 50) << padL(money(NATIONAL_GROUP_WEIGHT[g]), 8) << padL(intText(used) + "/" + intText(used + missing), 7)
                 << padL(ok ? money(index) : "N/A", 9) << padL(ok ? money(NATIONAL_GROUP_WEIGHT[g] * index / res.weightUsed) : "N/A", 10) << "\n";
        }
        cout << "\n  Group index = average of its item price relatives (Pit / Pi0 x 100)\n";
        cout << "  CPI = sum(Wg x group index) / sum(Wg) over the groups with prices\n";
    }
    cout << "  PBS-weighted CPI " << year << " = " << money(res.cpi) << "\n";
    PbsResult prev;
    string w2;
    YearRecord* rp = store.find(year - 1);
    bool ok = rp != nullptr && cpiPbs(rp, prev, w2);
    showInflationLine(year, ok, res.cpi, prev.cpi);
    store.addHistory("PBS-weighted CPI " + intText(year) + " | sum(Wg x group index)/sum(Wg) | " + money(res.cpi));
}

inline void pbsFlow(int year) {
    if (year == 0) year = askYear("Selected year");
    if (year == 0) return;
    cout << "\nFixed official PBS 2015-16 national group weights are used. You only enter prices.\n";
    if (store.pbsBaseYear == 0) {
        cout << "\nNo base year or base prices exist for the PBS basket yet.\n";
        const char* items[] = {"Enter a full published CPI value with its year", "Enter the base-year prices item by item"};
        int m = showMenu("MISSING BASE-YEAR DATA", items, 2, "Cancel");
        if (m == 0) return;
        if (m == 1) { manualCpiFlow(year); return; }
        int by = askYear("Base year (its prices become CPI = 100)");
        if (by == 0) return;
        store.pbsBaseYear = by;
        store.getOrCreate(by);
        store.dirty = true;
        pbsPriceFlow(by, true);
    }
    const char* items[] = {"Enter or edit prices for the selected year", "Show the CPI result",
                           "Enter or edit base-year prices"};
    while (true) {
        cout << "\nBase year " << store.pbsBaseYear << " | selected year " << year << "\n";
        int m = showMenu("PBS-WEIGHTED CPI", items, 3, "Return");
        if (m == 0) return;
        if (m == 1) {
            if (year == store.pbsBaseYear) { cout << "  " << year << " is the base year: its CPI is 100.\n"; continue; }
            if (!allowItemPrices(year)) continue;
            pbsPriceFlow(year, false);
            showPbsResult(year);
        } else if (m == 2) {
            showPbsResult(year);
        } else {
            pbsPriceFlow(store.pbsBaseYear, true);
        }
    }
}

// ---------------------------------------------- custom Laspeyres CPI
inline void showCustomBasket() {
    cout << "\nCUSTOM BASKET (base year " << (store.basketBase > 0 ? intText(store.basketBase) : "not chosen") << ")\n";
    if (store.basket.size() == 0) {
        cout << "  The basket is empty.\n";
        return;
    }
    cout << "  " << padR("No.", 4) << padR("Item", 22) << padR("Unit", 10) << padL("Q0 (user)", 12) << padL("P0 base", 12) << "\n";
    int i = 1;
    for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
        cout << "  " << padR(intText(i), 4) << padR(p->data.name, 22) << padR(p->data.unit.empty() ? "-" : p->data.unit, 10)
             << padL(p->data.qty > 0 ? money(p->data.qty) : "N/A", 12) << padL(money(p->data.basePrice), 12) << "\n";
        i++;
    }
    cout << "  Q0 = fixed base quantity defined by the user (NOT an official PBS quantity).\n";
}

inline bool customPricesExist() {
    DynamicArray<int> ys;
    store.years(ys);
    for (int i = 0; i < ys.size(); i++) {
        if (store.find(ys[i])->basketPrices.size() > 0) return true;
    }
    return false;
}

inline void addCustomItem() {
    cout << "  Item name (Enter = stop): ";
    string name = trim(readLine());
    if (name.empty()) return;
    if (name.find(',') != string::npos) { cout << "  Please do not use commas in the name.\n"; return; }
    if (store.findBasketItem(name) >= 0) { cout << "  '" << name << "' is already in the basket.\n"; return; }
    cout << "  Unit (for example kg, litre, dozen): ";
    string unit = trim(readLine());
    if (unit.find(',') != string::npos) { cout << "  Please do not use commas in the unit.\n"; return; }
    BasketItem b;
    b.group = 0;
    b.name = name;
    b.unit = unit;
    b.qty = readPositive("  Fixed base quantity Q0 (your own figure): ");
    b.basePrice = readPositive("  Base-year (" + intText(store.basketBase) + ") price P0: ");
    store.basket.insertBack(b);
    store.dirty = true;
    cout << "  Added.\n";
}

inline void showCustomResult(int year) {
    YearRecord* r = store.find(year);
    if (r == nullptr) { cout << "  No data for " << year << ".\n"; return; }
    cout << "\nCUSTOM LASPEYRES CPI - " << year << " (base year " << store.basketBase << ")\n";
    cout << "  " << padR("Item", 18) << padR("Unit", 7) << padL("Q0", 9) << padL("P0", 9) << padL("Pt", 9) << padL("P0 x Q0", 11) << padL("Pt x Q0", 11) << "\n";
    double sumBase = 0, sumNow = 0;
    int missing = 0;
    for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
        double pt = 0;
        bool has = (year == store.basketBase) ? (pt = p->data.basePrice, true) : basketPriceOf(r, p->data.name, pt);
        bool full = has && p->data.qty > 0;
        cout << "  " << padR(p->data.name, 18) << padR(p->data.unit.empty() ? "-" : p->data.unit, 7)
             << padL(p->data.qty > 0 ? money(p->data.qty) : "N/A", 9) << padL(money(p->data.basePrice), 9)
             << padL(has ? money(pt) : "N/A", 9)
             << padL(p->data.qty > 0 ? money(p->data.basePrice * p->data.qty) : "N/A", 11)
             << padL(full ? money(pt * p->data.qty) : "N/A", 11) << "\n";
        if (full) { sumBase += p->data.basePrice * p->data.qty; sumNow += pt * p->data.qty; }
        else missing++;
    }
    double cpi = 0;
    string why;
    if (!cpiCustom(r, cpi, why)) {
        cout << "\n  CPI: N/A - " << why << ". No CPI is calculated from incomplete data.\n";
        return;
    }
    cout << "\n  Method          : Custom Laspeyres CPI (quantities are user-defined)\n";
    cout << "  Items available : " << store.basket.size() - missing << " of " << store.basket.size() << "\n";
    cout << "  Sum(P0 x Q0) = " << money(sumBase) << "     Sum(Pt x Q0) = " << money(sumNow) << "\n";
    cout << "  CPI = Sum(Pt x Q0) / Sum(P0 x Q0) x 100 = " << money(sumNow) << " / " << money(sumBase) << " x 100 = " << money(cpi) << "\n";
    YearRecord* rp = store.find(year - 1);
    double prev = 0;
    string w2;
    bool ok = rp != nullptr && cpiCustom(rp, prev, w2);
    showInflationLine(year, ok, cpi, prev);
    store.addHistory("Custom Laspeyres CPI " + intText(year) + " | sum(Pt x Q0)/sum(P0 x Q0) x 100 | " + money(cpi));
}

inline void customFlow(int year) {
    if (year == 0) year = askYear("Selected year");
    if (year == 0) return;
    if (store.basket.size() == 0 || store.basketBase == 0) {
        cout << "\nNo reference basket (base-year items, quantities and prices) exists yet.\n";
        const char* items[] = {"Enter a full published CPI value with its year", "Enter the base basket item by item"};
        int m = showMenu("MISSING BASE-YEAR DATA", items, 2, "Cancel");
        if (m == 0) return;
        if (m == 1) { manualCpiFlow(year); return; }
        if (store.basketBase == 0) {
            int by = askYear("Base year of the basket (its prices become CPI = 100)");
            if (by == 0) return;
            store.basketBase = by;
            store.getOrCreate(by);
            store.dirty = true;
        }
        cout << "  Add the base items (press Enter on the name to stop).\n";
        while (true) {
            int before = store.basket.size();
            addCustomItem();
            if (store.basket.size() == before) break;
        }
    }
    const char* items[] = {"Add a basket item", "Correct an item's base price", "Delete a basket item",
                           "Enter current-year prices", "Show the CPI calculation"};
    while (true) {
        showCustomBasket();
        int c = showMenu("CUSTOM LASPEYRES CPI - year " + intText(year), items, 5, "Return");
        if (c == 0) return;
        if ((c == 1 || c == 2 || c == 3) && customPricesExist()) {
            cout << "  The basket is fixed once prices exist for any year (so old results stay valid).\n";
            continue;
        }
        if (c == 1) {
            addCustomItem();
        } else if (c == 2) {
            if (store.basket.size() == 0) { cout << "  The basket is empty.\n"; continue; }
            int pos = readInt("  Number of the item (0 = cancel): ", 0, store.basket.size());
            if (pos == 0) continue;
            store.basket.get(pos - 1).basePrice = readPositive("  New base price: ");
            store.dirty = true;
        } else if (c == 3) {
            if (store.basket.size() == 0) { cout << "  The basket is empty.\n"; continue; }
            int pos = readInt("  Number of the item to delete (0 = cancel): ", 0, store.basket.size());
            if (pos == 0) continue;
            if (askYes("  Delete '" + store.basket.get(pos - 1).name + "'?")) {
                store.basket.removeAt(pos - 1);
                store.dirty = true;
            }
        } else if (c == 4) {
            if (store.basket.size() == 0) { cout << "  Add basket items first.\n"; continue; }
            if (year == store.basketBase) { cout << "  " << year << " is the base year: its CPI is 100.\n"; continue; }
            if (!allowItemPrices(year)) continue;
            YearRecord* r = store.getOrCreate(year);
            cout << "  Enter the " << year << " price of each item (press Enter to leave it missing).\n";
            for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
                double old = 0;
                bool has = basketPriceOf(r, p->data.name, old);
                string prompt = "  " + p->data.name + " (base " + money(p->data.basePrice) + ")" + (has ? " [now " + money(old) + "]" : "") + ": ";
                double price = 0;
                if (!readOptionalPositive(prompt, price)) continue;
                bool updated = false;
                for (LinkedList<PriceEntry>::Node* q = r->basketPrices.first(); q != nullptr; q = q->next) {
                    if (q->data.name == p->data.name) { q->data.price = price; updated = true; }
                }
                if (!updated) {
                    PriceEntry e;
                    e.name = p->data.name;
                    e.price = price;
                    r->basketPrices.insertBack(e);
                }
                store.dirty = true;
            }
            showCustomResult(year);
        } else {
            showCustomResult(year);
        }
    }
}

// ---------------------------------------------- stored CPI values and inflation between two years
inline void cpiOverview() {
    DynamicArray<int> ys;
    store.years(ys);
    const char* heads[4] = {"Year", "CPI", "Kind of CPI", "Inflation %"};
    Table t;
    t.title = "STORED CPI VALUES";
    t.setHeaders(4, heads);
    for (int i = 0; i < ys.size(); i++) {
        double v = 0, f = 0;
        string w;
        int src = SRC_NONE;
        bool ok = cpiOfSrc(ys[i], v, w, src);
        t.addCell(intText(ys[i]));
        t.addCell(ok ? money(v) : "N/A");
        t.addCell(ok ? srcName(src) : "-");
        t.addCell(cpiInflation(ys[i], f, w) ? money(f) : "N/A");
    }
    t.print();
    if (ys.size() < 2) return;
    if (!askYes("Compare the CPI of two years?")) return;
    int a = askYear("Earlier (previous) year");
    if (a == 0) return;
    int b = askYear("Later (current) year");
    if (b == 0) return;
    double ca = 0, cb = 0;
    string w;
    int sa = SRC_NONE, sb = SRC_NONE;
    if (!cpiOfSrc(a, ca, w, sa)) { cout << "  CPI " << a << ": N/A (" << w << ")\n"; return; }
    if (!cpiOfSrc(b, cb, w, sb)) { cout << "  CPI " << b << ": N/A (" << w << ")\n"; return; }
    if (sa != sb) {
        cout << "  CPI " << a << " is a " << srcName(sa) << " and CPI " << b << " is a " << srcName(sb) << ".\n";
        cout << "  Different kinds of CPI are not compared.\n";
        return;
    }
    cout << "  Inflation = (CPI " << b << " - CPI " << a << ") / CPI " << a << " x 100 = (" << money(cb) << " - " << money(ca) << ") / "
         << money(ca) << " x 100 = " << money((cb - ca) / ca * 100.0) << " %   [" << srcName(sa) << "]\n";
}

inline void cpiMenu() {
    const char* items[] = {"PBS-weighted CPI (fixed official PBS weights)", "Custom Laspeyres basket",
                           "Enter a published CPI value (manual aggregate)", "Stored CPI values and inflation between years"};
    while (true) {
        int c = showMenu("CONSUMER PRICE INDEX (CPI)", items, 4);
        if (c == 0) return;
        if (c == 1) pbsFlow(0);
        else if (c == 2) customFlow(0);
        else if (c == 3) manualCpiFlow(0);
        else cpiOverview();
    }
}

// ------------------------------------------------------------------ make sure a CPI / deflator exists
inline bool ensureCpi(int year, double& out) {
    string why;
    if (cpiOf(year, out, why)) return true;
    cout << "  CPI for " << year << " is not available (" << why << ").\n";
    const char* items[] = {"Enter a published CPI value (manual)", "PBS-weighted CPI (fixed official weights)", "Custom Laspeyres basket"};
    int c = showMenu("CPI FOR " + intText(year), items, 3, "Cancel");
    if (c == 0) return false;
    if (c == 1) manualCpiFlow(year);
    else if (c == 2) pbsFlow(year);
    else customFlow(year);
    return cpiOf(year, out, why);
}

// Two CPI values may only be compared when they are of the same kind (never mixed).
inline bool sameCpiKind(int y1, int y2) {
    double v = 0;
    string w;
    int s1 = SRC_NONE, s2 = SRC_NONE;
    if (!cpiOfSrc(y1, v, w, s1) || !cpiOfSrc(y2, v, w, s2)) return false;
    if (s1 == s2) return true;
    cout << "  CPI " << y1 << " is a " << srcName(s1) << " but CPI " << y2 << " is a " << srcName(s2) << ".\n";
    cout << "  Different kinds of CPI are never mixed, so this cannot be calculated.\n";
    return false;
}

inline bool ensureDeflator(int year, double& out) {
    string why;
    if (deflatorOf(year, out, why)) return true;
    cout << "  Deflator for " << year << " is not available (" << why << ").\n";
    const char* items[] = {"Type the deflator directly", "Enter nominal and real GDP (whole or by item)"};
    int c = showMenu("DEFLATOR FOR " + intText(year), items, 2, "Cancel");
    if (c == 0) return false;
    if (c == 1) {
        double v = readPositive("  GDP deflator for " + intText(year) + ": ");
        store.setField(store.getOrCreate(year), F_DEFL, v);
    } else {
        double tmp = 0;
        if (!ensureGdp(year, 0, tmp)) return false;
        if (!ensureGdp(year, 1, tmp)) return false;
    }
    return deflatorOf(year, out, why);
}

inline string inflationMeaning(double rate) {
    if (rate > 0) return "Prices rose by " + money(rate) + " % compared with the previous year.";
    if (rate < 0) return "Prices fell by " + money(-rate) + " % (deflation).";
    return "Prices did not change.";
}

// ------------------------------------------------------------------ 1. calculate inflation
inline void calculateInflation() {
    banner("CALCULATE INFLATION FOR A YEAR");
    int year = askYear("Year");
    if (year == 0) return;
    cout << "1. By GDP deflator   2. By Consumer Price Index (CPI)\n";
    int method = readInt("Choose: ", 1, 2);
    double now = 0, before = 0;
    if (method == 1) {
        if (!ensureDeflator(year, now)) return;
        if (!ensureDeflator(year - 1, before)) return;
    } else {
        if (!ensureCpi(year, now)) return;
        if (!ensureCpi(year - 1, before)) return;
        if (!sameCpiKind(year, year - 1)) return;
    }
    if (before == 0) { cout << "  The previous value is zero, so inflation cannot be calculated.\n"; return; }
    double rate = (now - before) / before * 100.0;
    string name = (method == 1) ? "Deflator" : "CPI";
    cout << "\nInflation = ((" << name << " " << year << " - " << name << " " << (year - 1) << ") / " << name << " " << (year - 1) << ") x 100\n";
    cout << "          = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(rate) << " %\n";
    cout << inflationMeaning(rate) << "\n";
    store.addHistory(string(name) + " inflation " + intText(year) + " | (Pt - Pt-1) / Pt-1 x 100 | " + money(rate) + " %");
}

// ------------------------------------------------------------------ 2. annual history
inline void annualHistory() {
    DynamicArray<int> ys;
    store.years(ys);
    const char* heads[5] = {"Year", "CPI", "CPI inflation %", "Deflator", "Deflator inflation %"};
    Table t;
    t.title = "ANNUAL INFLATION HISTORY";
    t.setHeaders(5, heads);
    for (int i = 0; i < ys.size(); i++) {
        double v = 0;
        string w;
        t.addCell(intText(ys[i]));
        t.addCell(cpiOf(ys[i], v, w) ? money(v) : "N/A");
        t.addCell(cpiInflation(ys[i], v, w) ? money(v) : "N/A");
        t.addCell(deflatorOf(ys[i], v, w) ? money(v) : "N/A");
        t.addCell(deflatorInflation(ys[i], v, w) ? money(v) : "N/A");
    }
    t.showAndOffer("InflationHistory");
}

// ------------------------------------------------------------------ 3. compare years
inline void compareInflation() {
    banner("COMPARE INFLATION BETWEEN YEARS");
    cout << "1. CPI inflation   2. Deflator inflation\n";
    int method = readInt("Choose: ", 1, 2);
    int n = readInt("How many years to compare (2 to 10)? ", 2, 10);
    const char* heads[3] = {"Year", "Inflation %", "Change from previous row"};
    Table t;
    t.title = string("INFLATION COMPARISON (") + (method == 1 ? "CPI" : "GDP deflator") + ")";
    t.setHeaders(3, heads);
    bool havePrev = false;
    double prev = 0;
    for (int i = 0; i < n; i++) {
        int y = askYear("Year " + intText(i + 1));
        if (y == 0) return;
        double v = 0;
        string w;
        bool ok = (method == 1) ? cpiInflation(y, v, w) : deflatorInflation(y, v, w);
        t.addCell(intText(y));
        t.addCell(ok ? money(v) : "N/A");
        if (ok && havePrev) t.addCell(money(v - prev) + " points");
        else t.addCell("-");
        if (ok) { prev = v; havePrev = true; }
    }
    t.showAndOffer("InflationCompare");
}

// ------------------------------------------------------------------ 4. ranking
inline void inflationRanking() {
    int inds[2] = {IND_CPI_INFL, IND_DEFL_INFL};
    rankingScreen("INFLATION MAX / MIN AND RANKING", inds, 2);
}

// ------------------------------------------------------------------ 5. purchasing power
inline void purchasingPower() {
    banner("PURCHASING POWER CALCULATOR");
    double amount = readPositive("Amount (Rs.): ");
    int a = askYear("Year of the amount");
    if (a == 0) return;
    int b = askYear("Compare with year");
    if (b == 0) return;
    double cpiA = 0, cpiB = 0;
    if (!ensureCpi(a, cpiA)) return;
    if (!ensureCpi(b, cpiB)) return;
    if (!sameCpiKind(a, b)) return;
    double valueInB = amount * cpiB / cpiA;
    cout << "\nValue in year B = Amount x (CPI B / CPI A)\n";
    cout << "                = " << money(amount) << " x (" << money(cpiB) << " / " << money(cpiA) << ") = " << money(valueInB) << "\n";
    cout << "Rs. " << money(amount) << " in " << a << " has the same buying power as Rs. " << money(valueInB) << " in " << b << ".\n";
    double change = (cpiA / cpiB - 1.0) * 100.0;
    if (change < 0) cout << "Rs. " << money(amount) << " from " << a << " buys " << money(-change) << " % LESS in " << b << ".\n";
    else if (change > 0) cout << "Rs. " << money(amount) << " from " << a << " buys " << money(change) << " % MORE in " << b << ".\n";
    else cout << "The buying power is the same.\n";
    store.addHistory("Purchasing power " + intText(a) + " to " + intText(b) + " | amount x CPIb / CPIa | " + money(valueInB));
}

// ------------------------------------------------------------------ 6. summary
inline void inflationSummary() {
    banner("INFLATION SUMMARY AND ANALYSIS");
    cout << "1. CPI inflation   2. Deflator inflation\n";
    int method = readInt("Choose: ", 1, 2);
    DynamicArray<int> ys;
    store.years(ys);
    int count = 0, minYear = 0, maxYear = 0, lastYear = 0, prevYear = 0;
    double sum = 0, minV = 0, maxV = 0, last = 0, prev = 0;
    for (int i = 0; i < ys.size(); i++) {
        double v = 0;
        string w;
        bool ok = (method == 1) ? cpiInflation(ys[i], v, w) : deflatorInflation(ys[i], v, w);
        if (!ok) continue;
        count++;
        sum += v;
        if (count == 1 || v < minV) { minV = v; minYear = ys[i]; }
        if (count == 1 || v > maxV) { maxV = v; maxYear = ys[i]; }
        prev = last; prevYear = lastYear;
        last = v; lastYear = ys[i];
    }
    if (count == 0) {
        cout << "  No inflation values can be calculated yet. Enter CPI or GDP data for consecutive years.\n";
        return;
    }
    cout << "\nYears with an inflation value: " << count << "\n";
    cout << "Average inflation : " << money(sum / count) << " %\n";
    cout << "Lowest            : " << money(minV) << " % in " << minYear << "\n";
    cout << "Highest           : " << money(maxV) << " % in " << maxYear << "\n";
    cout << "Latest            : " << money(last) << " % in " << lastYear << "\n";
    if (count >= 2) {
        cout << "Trend             : inflation " << (last > prev ? "rose" : (last < prev ? "fell" : "stayed the same"))
             << " from " << money(prev) << " % (" << prevYear << ") to " << money(last) << " % (" << lastYear << ").\n";
    }
}

// ------------------------------------------------------------------ 7. interest rates
// Fisher relation (percent converted to decimal and back):
//   Nominal = (1 + Real) x (1 + Inflation) - 1        Real = (1 + Nominal) / (1 + Inflation) - 1
inline void interestRates() {
    const char* items[] = {"Real interest rate (from nominal rate and inflation)", "Nominal interest rate (from real rate and inflation)"};
    while (true) {
        int c = showMenu("INTEREST RATES", items, 2);
        if (c == 0) return;
        double infl = 0;
        int year = 0;
        cout << "Inflation: 1. use CPI inflation of a year   2. type it\n";
        if (readInt("Choose: ", 1, 2) == 1) {
            year = askYear("Year");
            if (year == 0) continue;
            string w;
            if (!cpiInflation(year, infl, w)) {
                double tmp = 0;
                int src = SRC_NONE;
                if (!cpiOfSrc(year - 1, tmp, w, src)) {
                    cout << "  Annual inflation requires CPI data for both the selected year and the previous year. "
                         << "The previous year's CPI is not available.\n";
                } else {
                    cout << "  CPI inflation for " << year << " is not available (" << w << ").\n";
                }
                cout << "  You can add the missing CPI now: type the full published value, or enter the basket and calculate it.\n";
                if (askYes("  Add the missing CPI now?") && ensureCpi(year, tmp) && ensureCpi(year - 1, tmp)
                    && sameCpiKind(year, year - 1)) {
                    cpiInflation(year, infl, w);
                } else {
                    year = 0;
                    infl = readNumber("  Type the inflation rate (%): ", -99.99, 10000, true);
                }
            }
            if (year != 0) cout << "  CPI inflation " << year << " = " << money(infl) << " %  (use it to estimate the interest rate)\n";
        } else {
            infl = readNumber("  Inflation rate (%): ", -99.99, 10000, true);
        }
        double inflDec = infl / 100.0;
        if (c == 1) {
            double nominal = readNumber("  Nominal interest rate (%): ", -99.99, 10000, true);
            double nomDec = nominal / 100.0;
            double realDec = (1 + nomDec) / (1 + inflDec) - 1;
            cout << "\nInputs : nominal = " << money(nominal) << " %, inflation = " << money(infl) << " %\n";
            cout << "Formula: Real = (1 + Nominal) / (1 + Inflation) - 1\n";
            cout << "       = (1 + " << money(nomDec, 4) << ") / (1 + " << money(inflDec, 4) << ") - 1 = " << money(realDec, 4) << "\n";
            cout << "Real interest rate = " << money(realDec * 100.0) << " %\n";
            if (realDec < 0) cout << "The real rate is negative: inflation is eroding the return.\n";
            if (year != 0 && askYes("Save the nominal rate for " + intText(year) + "?")) {
                store.setField(store.getOrCreate(year), F_INTEREST, nominal);
            }
            store.addHistory("Real interest rate | (1+Nominal)/(1+Inflation)-1 | " + money(realDec * 100.0) + " %");
        } else {
            double real = readNumber("  Real interest rate (%): ", -99.99, 10000, true);
            double realDec = real / 100.0;
            double nomDec = (1 + realDec) * (1 + inflDec) - 1;
            cout << "\nInputs : real = " << money(real) << " %, inflation = " << money(infl) << " %\n";
            cout << "Formula: Nominal = (1 + Real) x (1 + Inflation) - 1\n";
            cout << "       = (1 + " << money(realDec, 4) << ") x (1 + " << money(inflDec, 4) << ") - 1 = " << money(nomDec, 4) << "\n";
            cout << "Nominal interest rate = " << money(nomDec * 100.0) << " %\n";
            if (year != 0 && askYes("Save this nominal rate for " + intText(year) + "?")) {
                store.setField(store.getOrCreate(year), F_INTEREST, nomDec * 100.0);
            }
            store.addHistory("Nominal interest rate | (1+Real)(1+Inflation)-1 | " + money(nomDec * 100.0) + " %");
        }
    }
}

// ------------------------------------------------------------------ module menu
inline void inflationMenu() {
    const char* items[] = {"Calculate Inflation for a Year", "Annual Inflation History", "Compare Inflation Between Years",
                           "Max / Min and Ranking", "Purchasing Power Calculator", "Inflation Summary and Analysis",
                           "Interest Rates (real and nominal)", "Consumer Price Index (CPI) Module"};
    while (true) {
        int c = showMenu("PAKISTAN INFLATION", items, 8);
        if (c == 0) return;
        if (c == 1) calculateInflation();
        else if (c == 2) annualHistory();
        else if (c == 3) compareInflation();
        else if (c == 4) inflationRanking();
        else if (c == 5) purchasingPower();
        else if (c == 6) inflationSummary();
        else if (c == 7) interestRates();
        else if (c == 8) cpiMenu();
    }
}

// OtherMenu.h
// Module 3: Other Economic Analysis (trade, budget, consumption, national saving, ratios, misery index)


// Some analyses need the GDP components. If they are missing, offer to enter GDP by item.
inline bool ensureComponents(int year) {
    double gdp = 0;
    string w;
    YearRecord* r = store.find(year);
    if (r != nullptr && r->nomMode == 2 && nominalGdp(year, gdp, w)) return true;
    cout << "  This analysis needs nominal GDP entered BY ITEM for " << year << " (all five components).\n";
    if (!askYes("  Enter or complete it now?")) return false;
    gdpEntryFlow(0, year);
    r = store.find(year);
    return r != nullptr && r->nomMode == 2 && nominalGdp(year, gdp, w);
}

// ------------------------------------------------------------------ 1. trade balance
inline void tradeBalance() {
    const char* items[] = {"Trade balance for one year", "Trade balance for all years"};
    while (true) {
        int c = showMenu("TRADE BALANCE", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0 || !ensureComponents(year)) continue;
            double x = 0, m = 0, gdp = 0;
            string w;
            nominalComp(year, COMP_X, x);
            nominalComp(year, COMP_M, m);
            nominalGdp(year, gdp, w);
            double tb = x - m;
            cout << "\nTrade balance = Exports - Imports = " << money(x) << " - " << money(m) << " = " << money(tb) << " " << store.scaleLabel << "\n";
            cout << (tb > 0 ? "Trade SURPLUS: exports are larger than imports." : (tb < 0 ? "Trade DEFICIT: imports are larger than exports." : "Trade is balanced.")) << "\n";
            cout << "As a share of GDP: " << pctText(true, tb, gdp) << "\n";
            store.addHistory("Trade balance " + intText(year) + " | X - M | " + money(tb));
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[5] = {"Year", "Exports", "Imports", "Trade balance", "% of GDP"};
            Table t;
            t.title = "TRADE BALANCE (" + store.scaleLabel + ")";
            t.setHeaders(5, heads);
            for (int i = 0; i < ys.size(); i++) {
                double x = 0, m = 0, gdp = 0;
                string w;
                bool ok = nominalComp(ys[i], COMP_X, x) && nominalComp(ys[i], COMP_M, m);
                bool gOk = nominalGdp(ys[i], gdp, w);
                t.addCell(intText(ys[i]));
                t.addCell(ok ? money(x) : "N/A");
                t.addCell(ok ? money(m) : "N/A");
                t.addCell(ok ? money(x - m) : "N/A");
                t.addCell(pctText(ok && gOk, x - m, gdp));
            }
            t.showAndOffer("TradeBalance");
        }
    }
}

// ------------------------------------------------------------------ 2. budget balance
inline void budgetBalance() {
    banner("BUDGET BALANCE");
    int year = askYear("Year");
    if (year == 0) return;
    double revenue = 0;
    if (!ensureField(year, F_GOVREV, revenue)) return;
    YearRecord* r = store.find(year);
    double expenditure = 0;
    string basis;
    if (r->f[F_GOVEXP].has) {
        expenditure = r->f[F_GOVEXP].v;
        basis = "typed total government expenditure";
    } else {
        double g = 0;
        if (!nominalComp(year, COMP_G, g)) {
            cout << "  Government expenditure is not available for " << year << ".\n";
            cout << "  1. Type the total expenditure   2. Enter GDP by item (uses Government Spending G)   0. Cancel\n";
            int c = readInt("Choose: ", 0, 2);
            if (c == 0) return;
            if (c == 1) {
                double v = readNonNegative("  Total government expenditure: ");
                store.setField(r, F_GOVEXP, v);
            } else {
                gdpEntryFlow(0, year);
            }
            r = store.find(year);
        }
        if (r->f[F_GOVEXP].has) {
            expenditure = r->f[F_GOVEXP].v;
            basis = "typed total government expenditure";
        } else if (nominalComp(year, COMP_G, expenditure)) {
            basis = "based on government purchases (G) from GDP";
        } else {
            cout << "  Still not available.\n";
            return;
        }
    }
    double balance = revenue - expenditure;
    cout << "\nBudget balance = Government revenue - Government expenditure\n";
    cout << "               = " << money(revenue) << " - " << money(expenditure) << " = " << money(balance) << "\n";
    cout << "Expenditure basis: " << basis << ".\n";
    cout << (balance > 0 ? "Budget SURPLUS." : (balance < 0 ? "Budget DEFICIT." : "The budget is balanced.")) << "\n";
    double gdp = 0;
    string w;
    if (nominalGdp(year, gdp, w)) cout << "As a share of GDP: " << pctText(true, balance, gdp) << "\n";
    store.addHistory("Budget balance " + intText(year) + " | revenue - expenditure | " + money(balance));
}

// ------------------------------------------------------------------ 3. consumption analysis
inline void consumptionAnalysis() {
    const char* items[] = {"Consumption analysis for one year", "Compare consumption across years"};
    while (true) {
        int c = showMenu("CONSUMPTION ANALYSIS", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0 || !ensureComponents(year)) continue;
            double gdp = 0, cons = 0;
            string w;
            nominalGdp(year, gdp, w);
            nominalComp(year, COMP_C, cons);
            YearRecord* r = store.find(year);
            cout << "\nYear: " << year << "    Country: Pakistan\n";
            cout << "Total GDP        : " << money(gdp) << " " << store.scaleLabel << "\n";
            cout << "Consumption      : " << money(cons) << "\n";
            cout << "Consumption % GDP: " << pctText(true, cons, gdp) << "\n";
            cout << "\n  " << padR("Item (sector)", 20) << padL("Value", 14) << padL("% of consumption", 20) << "\n";
            for (LinkedList<Entry>::Node* p = r->nomItems[COMP_C].first(); p != nullptr; p = p->next) {
                cout << "  " << padR(p->data.sector, 20) << padL(money(p->data.value()), 14) << padL(pctText(true, p->data.value(), cons), 20) << "\n";
            }
            store.addHistory("Consumption analysis " + intText(year) + " | C / GDP | " + pctText(true, cons, gdp));
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[4] = {"Year", "GDP", "Consumption", "C % of GDP"};
            Table t;
            t.title = "CONSUMPTION BY YEAR (" + store.scaleLabel + ")";
            t.setHeaders(4, heads);
            for (int i = 0; i < ys.size(); i++) {
                double gdp = 0, cons = 0;
                string w;
                bool gOk = nominalGdp(ys[i], gdp, w);
                bool cOk = nominalComp(ys[i], COMP_C, cons);
                t.addCell(intText(ys[i]));
                t.addCell(gOk ? money(gdp) : "N/A");
                t.addCell(cOk ? money(cons) : "N/A");
                t.addCell(pctText(gOk && cOk, cons, gdp));
            }
            t.showAndOffer("Consumption");
        }
    }
}

// ------------------------------------------------------------------ 4. national saving
inline void nationalSavingScreen() {
    banner("NATIONAL SAVING ANALYSIS");
    int year = askYear("Year");
    if (year == 0) return;
    double tax = 0, transfers = 0;
    cout << "Net taxes T = tax revenue - transfers (enter 0 for transfers if there are none).\n";
    if (!ensureField(year, F_TAX, tax)) return;
    if (!ensureField(year, F_TRANS, transfers)) return;
    SavingResult s;
    string missing;
    if (!nationalSaving(year, s, missing)) {
        YearRecord* r = store.find(year);
        if (r != nullptr && r->nomMode != 2) {
            if (askYes("  Consumption and government spending need GDP entered by item. Enter it now?")) gdpEntryFlow(0, year);
        } else {
            cout << "  Missing: " << missing << "\n";
            if (askYes("  Complete the GDP items now?")) gdpEntryFlow(0, year);
        }
        if (!nationalSaving(year, s, missing)) {
            cout << "  Cannot calculate yet. Missing: " << missing << "\n";
            return;
        }
    }
    cout << "\nYear " << year << " (GDP is used as a proxy for national income Y)\n";
    cout << "  Net taxes T       = " << money(s.tax) << " - " << money(s.transfers) << " = " << money(s.T) << "\n";
    cout << "  Private saving    = Y - T - C = " << money(s.Y) << " - " << money(s.T) << " - " << money(s.C) << " = " << money(s.privateSaving) << "\n";
    cout << "  Public saving     = T - G     = " << money(s.T) << " - " << money(s.G) << " = " << money(s.publicSaving) << "\n";
    cout << "  National saving   = Y - C - G = " << money(s.Y) << " - " << money(s.C) << " - " << money(s.G) << " = " << money(s.nationalSaving) << "\n";
    cout << "  Saving rate       = National saving / GDP x 100 = " << money(s.rate) << " %\n";
    if (s.publicSaving < 0) cout << "  Public saving is negative: the government is spending more than it collects in net taxes.\n";
    store.addHistory("National saving " + intText(year) + " | Y - C - G | " + money(s.nationalSaving) + " (rate " + money(s.rate) + " %)");
}

// ------------------------------------------------------------------ 5. ratios
inline void ratiosScreen() {
    banner("ECONOMIC RATIOS");
    int year = askYear("Year");
    if (year == 0 || !ensureComponents(year)) return;
    double gdp = 0, x = 0, m = 0, inv = 0, g = 0;
    string w;
    nominalGdp(year, gdp, w);
    nominalComp(year, COMP_X, x);
    nominalComp(year, COMP_M, m);
    nominalComp(year, COMP_I, inv);
    nominalComp(year, COMP_G, g);
    cout << "\nRatios for " << year << " (GDP = " << money(gdp) << ")\n";
    cout << "  Trade openness  = (X + M) / GDP x 100 = " << pctText(true, x + m, gdp) << "\n";
    cout << "  Investment rate = I / GDP x 100       = " << pctText(true, inv, gdp) << "\n";
    cout << "  Government size = G / GDP x 100       = " << pctText(true, g, gdp) << "\n";
}

// ------------------------------------------------------------------ 6. misery index
inline void miseryIndex() {
    banner("MISERY INDEX");
    int year = askYear("Year");
    if (year == 0) return;
    cout << "Inflation from: 1. CPI   2. GDP deflator\n";
    int method = readInt("Choose: ", 1, 2);
    double now = 0, before = 0;
    bool ok = (method == 1) ? (ensureCpi(year, now) && ensureCpi(year - 1, before))
                            : (ensureDeflator(year, now) && ensureDeflator(year - 1, before));
    if (!ok) return;
    if (method == 1 && !sameCpiKind(year, year - 1)) return;
    if (before == 0) { cout << "  The previous value is zero.\n"; return; }
    double infl = (now - before) / before * 100.0;
    double unemp = 0;
    if (!ensureField(year, F_UNEMP, unemp)) return;
    cout << "\nMisery index = inflation + unemployment = " << money(infl) << " + " << money(unemp) << " = " << money(infl + unemp) << "\n";
    cout << "A higher value means more economic hardship for households.\n";
    store.addHistory("Misery index " + intText(year) + " | inflation + unemployment | " + money(infl + unemp));
}

// ------------------------------------------------------------------ module menu
inline void otherMenu() {
    const char* items[] = {"Trade Balance", "Budget Balance", "Consumption Analysis", "National Saving Analysis",
                           "Economic Ratios", "Misery Index"};
    while (true) {
        int c = showMenu("OTHER ECONOMIC ANALYSIS", items, 6);
        if (c == 0) return;
        if (c == 1) tradeBalance();
        else if (c == 2) budgetBalance();
        else if (c == 3) consumptionAnalysis();
        else if (c == 4) nationalSavingScreen();
        else if (c == 5) ratiosScreen();
        else if (c == 6) miseryIndex();
    }
}

// RelationshipMenu.h
// Module 4: Relationship Analysis


// ================================================================== Relationship analysis
inline string strengthLabel(double r) {
    double a = r < 0 ? -r : r;
    if (a < 0.3) return "weak";
    if (a <= 0.7) return "moderate";
    return "strong";
}

// Simple text scatter plot with the regression line drawn with dots.
inline void scatterPlot(double* x, double* y, int n, const Fit& f) {
    const int W = 50, H = 15;
    double minX = x[0], maxX = x[0], minY = y[0], maxY = y[0];
    for (int i = 1; i < n; i++) {
        if (x[i] < minX) minX = x[i];
        if (x[i] > maxX) maxX = x[i];
        if (y[i] < minY) minY = y[i];
        if (y[i] > maxY) maxY = y[i];
    }
    if (maxX == minX) { minX -= 1; maxX += 1; }
    if (maxY == minY) { minY -= 1; maxY += 1; }
    char grid[H][W];
    for (int r = 0; r < H; r++) {
        for (int c = 0; c < W; c++) grid[r][c] = ' ';
    }
    // regression line
    for (int c = 0; c < W; c++) {
        double xv = minX + (maxX - minX) * c / (W - 1);
        double yv = f.a + f.b * xv;
        if (yv < minY || yv > maxY) continue;
        int r = (int)((maxY - yv) / (maxY - minY) * (H - 1) + 0.5);
        grid[r][c] = '.';
    }
    // points
    for (int i = 0; i < n; i++) {
        int c = (int)((x[i] - minX) / (maxX - minX) * (W - 1) + 0.5);
        int r = (int)((maxY - y[i]) / (maxY - minY) * (H - 1) + 0.5);
        grid[r][c] = '*';
    }
    cout << "\nScatter plot (* = year, . = regression line)\n";
    for (int r = 0; r < H; r++) {
        double label = maxY - (maxY - minY) * r / (H - 1);
        cout << padL(money(label, 1), 8) << " |";
        for (int c = 0; c < W; c++) cout << grid[r][c];
        cout << "\n";
    }
    cout << rep(' ', 9) << "+" << rep('-', W) << "\n";
    cout << rep(' ', 10) << padR(money(minX, 1), W - 8) << padL(money(maxX, 1), 8) << "\n";
}

inline void relationshipMenu() {
    const char* items[] = {"GDP growth vs unemployment", "Inflation vs GDP growth", "Investment vs GDP growth",
                           "Exports vs GDP growth", "Consumption vs GDP growth"};
    while (true) {
        int c = showMenu("RELATIONSHIP ANALYSIS", items, 5);
        if (c == 0) return;
        int xInd = IND_UNEMP;
        if (c == 2) {
            cout << "Inflation measure: 1. CPI inflation   2. Deflator inflation\n";
            xInd = (readInt("Choose: ", 1, 2) == 1) ? IND_CPI_INFL : IND_DEFL_INFL;
        } else if (c == 3) xInd = IND_INV_SHARE;
        else if (c == 4) xInd = IND_EXP_SHARE;
        else if (c == 5) xInd = IND_CONS_SHARE;
        int yInd = IND_REAL_GROWTH;

        int lo = readInt("Start year (1960-2100): ", 1960, 2100);
        int hi = readInt("End year: ", lo, 2100);
        DynamicArray<int> ys;
        store.yearsInRange(lo, hi, ys);

        // Only years where BOTH values exist are used.
        DynamicArray<double> xs, vs, used;
        string skippedText = "";
        int skipped = 0;
        for (int i = 0; i < ys.size(); i++) {
            double xv = 0, yv = 0;
            if (indicatorValue(xInd, ys[i], xv) && indicatorValue(yInd, ys[i], yv)) {
                xs.push_back(xv);
                vs.push_back(yv);
                used.push_back(ys[i]);
            } else {
                skipped++;
                skippedText += intText(ys[i]) + " ";
            }
        }
        int n = xs.size();
        banner("RELATIONSHIP: " + string(IND_NAME[xInd]) + " vs " + IND_NAME[yInd]);
        cout << "Years used (n = " << n << "): ";
        for (int i = 0; i < used.size(); i++) cout << (int)used[i] << " ";
        cout << "\n";
        if (skipped > 0) cout << "Years skipped (a value is missing): " << skippedText << "\n";
        if (n < 3) {
            cout << "At least 3 matching years are needed.\n";
            continue;
        }
        if (n < 5) cout << "Warning: n is below 5, so the result is not reliable.\n";

        Fit f;
        if (!linearFit(&xs[0], &vs[0], n, f)) {
            cout << "The x values never change, so no regression can be calculated.\n";
            continue;
        }
        cout << "\nPearson r  = " << money(f.r, 4) << "  (" << strengthLabel(f.r) << (f.r < 0 ? " negative" : " positive") << " relationship)\n";
        cout << "Regression : " << IND_NAME[yInd] << " = " << money(f.a, 4) << " " << signedTerm(f.b) << " x (" << IND_NAME[xInd] << ")\n";
        cout << "R-squared  = " << money(f.r2, 4) << "  (" << money(f.r2 * 100, 1) << " % of the variation in y is explained by x)\n";
        scatterPlot(&xs[0], &vs[0], n, f);

        if (askYes("\nPredict y for a chosen x value?")) {
            double xv = readNumber("  x value: ", -1e9, 1e9, true);
            cout << "  Predicted " << IND_NAME[yInd] << " = " << money(f.a + f.b * xv, 4) << "\n";
        }
        cout << "\nNOTE: correlation does not prove causation. Two series can move together by coincidence\n";
        cout << "or because a third factor drives both.\n";
        store.addHistory(string("Relationship ") + IND_NAME[xInd] + " vs " + IND_NAME[yInd] + " | Pearson r | " + money(f.r, 4) + " (n=" + intText(n) + ")");
    }
}

// DataMenu.h
// Module 7: Data Management (browse, completeness, edit simple inputs, delete, undo, CSV, search, save)


// ------------------------------------------------------------------ 1. browse tables
inline void browseTables() {
    const char* items[] = {"Nominal GDP", "Real GDP", "Deflator and growth", "Population and per capita",
                           "CPI and inflation", "National saving", "Government finance", "Unemployment and interest rate",
                           "Sector entries (read-only)", "Custom CPI basket (read-only)"};
    while (true) {
        int c = showMenu("BROWSE TABLES (view only; columns marked 'calc' are calculated)", items, 10);
        if (c == 0) return;
        DynamicArray<int> ys;
        store.years(ys);
        Table t;
        string w;
        double v = 0;
        if (c == 1) {
            const char* h[4] = {"Year", "Entry mode", "Nominal GDP (calc)", "Per capita (calc)"};
            t.title = "NOMINAL GDP (" + store.scaleLabel + ")";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->nomMode == 0 ? "none" : (r->nomMode == 1 ? "full" : "by item"));
                t.addCell(nominalGdp(ys[i], v, w) ? money(v) : "N/A");
                t.addCell(perCapita(ys[i], 0, v, w) ? money(v) : "N/A");
            }
        } else if (c == 2) {
            const char* h[4] = {"Year", "Entry mode", "Base year", "Real GDP (calc)"};
            t.title = "REAL GDP (" + store.scaleLabel + ")";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->realMode == 0 ? "none" : (r->realMode == 1 ? "full" : "by item"));
                t.addCell(r->realBase > 0 ? intText(r->realBase) : "N/A");
                t.addCell(realGdp(ys[i], v, w) ? money(v) : "N/A");
            }
        } else if (c == 3) {
            const char* h[4] = {"Year", "Deflator (calc)", "Nominal growth % (calc)", "Real growth % (calc)"};
            t.title = "DEFLATOR AND GROWTH";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                t.addCell(intText(ys[i]));
                t.addCell(deflatorOf(ys[i], v, w) ? money(v) : "N/A");
                t.addCell(gdpGrowth(ys[i], 0, v, w) ? money(v) : "N/A");
                t.addCell(gdpGrowth(ys[i], 1, v, w) ? money(v) : "N/A");
            }
        } else if (c == 4) {
            const char* h[3] = {"Year", "Population (millions)", "Per capita (calc)"};
            t.title = "POPULATION AND PER CAPITA GDP";
            t.setHeaders(3, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A");
                t.addCell(perCapita(ys[i], 0, v, w) ? money(v) : "N/A");
            }
        } else if (c == 5) {
            const char* h[4] = {"Year", "CPI", "CPI inflation % (calc)", "Kind"};
            t.title = "CPI AND INFLATION";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                t.addCell(intText(ys[i]));
                t.addCell(cpiOf(ys[i], v, w) ? money(v) : "N/A");
                t.addCell(cpiInflation(ys[i], v, w) ? money(v) : "N/A");
                { int sr = SRC_NONE; t.addCell(cpiOfSrc(ys[i], v, w, sr) ? (sr == SRC_MANUAL ? "manual" : (sr == SRC_CUSTOM ? "custom" : "PBS")) : "-"); }
            }
        } else if (c == 6) {
            const char* h[5] = {"Year", "Private saving (calc)", "Public saving (calc)", "National saving (calc)", "Saving rate % (calc)"};
            t.title = "NATIONAL SAVING (" + store.scaleLabel + ")";
            t.setHeaders(5, h);
            for (int i = 0; i < ys.size(); i++) {
                SavingResult s;
                string missing;
                bool ok = nationalSaving(ys[i], s, missing);
                t.addCell(intText(ys[i]));
                t.addCell(ok ? money(s.privateSaving) : "N/A");
                t.addCell(ok ? money(s.publicSaving) : "N/A");
                t.addCell(ok ? money(s.nationalSaving) : "N/A");
                t.addCell(ok ? money(s.rate) : "N/A");
            }
        } else if (c == 7) {
            const char* h[5] = {"Year", "Tax revenue", "Transfers", "Govt revenue", "Govt expenditure (override)"};
            t.title = "GOVERNMENT FINANCE (" + store.scaleLabel + ")";
            t.setHeaders(5, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_TAX].has ? money(r->f[F_TAX].v) : "N/A");
                t.addCell(r->f[F_TRANS].has ? money(r->f[F_TRANS].v) : "N/A");
                t.addCell(r->f[F_GOVREV].has ? money(r->f[F_GOVREV].v) : "N/A");
                t.addCell(r->f[F_GOVEXP].has ? money(r->f[F_GOVEXP].v) : "N/A");
            }
        } else if (c == 8) {
            const char* h[3] = {"Year", "Unemployment %", "Nominal interest rate %"};
            t.title = "UNEMPLOYMENT AND INTEREST RATE";
            t.setHeaders(3, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_UNEMP].has ? money(r->f[F_UNEMP].v) : "N/A");
                t.addCell(r->f[F_INTEREST].has ? money(r->f[F_INTEREST].v) : "N/A");
            }
        } else if (c == 9) {
            const char* h[7] = {"Year", "Type", "Component", "Sector", "Price", "Quantity", "Value"};
            t.title = "SECTOR ENTRIES (edit them in GDP Management)";
            t.setHeaders(7, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                for (int mode = 0; mode < 2; mode++) {
                    for (int comp = 0; comp < NCOMP; comp++) {
                        for (LinkedList<Entry>::Node* p = store.items(r, mode, comp).first(); p != nullptr; p = p->next) {
                            t.addCell(intText(ys[i]));
                            t.addCell(mode == 0 ? "nominal" : "real");
                            t.addCell(COMP_NAME[comp]);
                            t.addCell(p->data.sector);
                            t.addCell(money(p->data.price));
                            t.addCell(money(p->data.qty));
                            t.addCell(money(p->data.value()));
                        }
                    }
                }
            }
        } else {
            const char* h[5] = {"Item", "Unit", "Q0 (user-defined)", "Base price", "Base year"};
            t.title = "CUSTOM CPI BASKET (edit it in Inflation > CPI module)";
            t.setHeaders(5, h);
            for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
                t.addCell(p->data.name);
                t.addCell(p->data.unit.empty() ? "-" : p->data.unit);
                t.addCell(p->data.qty > 0 ? money(p->data.qty) : "N/A");
                t.addCell(money(p->data.basePrice));
                t.addCell(intText(store.basketBase));
            }
        }
        t.showAndOffer("Table");
    }
}

// ------------------------------------------------------------------ 2. completeness check
inline void completenessCheck() {
    DynamicArray<int> ys;
    store.years(ys);
    if (ys.size() == 0) {
        cout << "\nNo data entered yet.\n";
        return;
    }
    const char* h[8] = {"Year", "Nominal GDP", "Real GDP", "Population", "CPI", "Unemployment", "Tax+Transfers", "Govt revenue"};
    Table t;
    t.title = "COMPLETENESS CHECK (ok = available, MISSING = to be entered)";
    t.setHeaders(8, h);
    for (int i = 0; i < ys.size(); i++) {
        YearRecord* r = store.find(ys[i]);
        double v = 0;
        string w;
        t.addCell(intText(ys[i]));
        t.addCell(nominalGdp(ys[i], v, w) ? "ok" : "MISSING");
        t.addCell(realGdp(ys[i], v, w) ? "ok" : "MISSING");
        t.addCell(r->f[F_POP].has ? "ok" : "MISSING");
        t.addCell(cpiOf(ys[i], v, w) ? "ok" : "MISSING");
        t.addCell(r->f[F_UNEMP].has ? "ok" : "MISSING");
        t.addCell((r->f[F_TAX].has && r->f[F_TRANS].has) ? "ok" : "MISSING");
        t.addCell(r->f[F_GOVREV].has ? "ok" : "MISSING");
    }
    t.print();
}

// ------------------------------------------------------------------ 3. edit simple inputs
inline void editSimpleInputs() {
    while (true) {
        banner("EDIT SIMPLE INPUTS");
        for (int i = 0; i < NFIELDS; i++) cout << "  " << (i + 1) << ". " << FIELD_NAME[i] << "\n";
        cout << "  0. Back\n";
        int f = readInt("Choose the input: ", 0, NFIELDS) - 1;
        if (f < 0) return;
        int year = askYear("Year");
        if (year == 0) continue;
        YearRecord* r = store.find(year);
        if (r != nullptr && r->f[f].has) cout << "Current value: " << money(r->f[f].v) << "\n";
        else cout << "Current value: not entered\n";
        cout << "1. Add / update   2. Delete this value   0. Cancel\n";
        int a = readInt("Choose: ", 0, 2);
        if (a == 1) {
            if (f == F_CPI && r != nullptr && yearHasItemPrices(r)) {
                cout << "That year already has item prices; a manual CPI is never mixed with a calculated one.\n";
                continue;
            }
            double v = readNumber(string("New value of ") + FIELD_NAME[f] + ": ", FIELD_MIN[f], FIELD_MAX[f], FIELD_MIN_INCLUSIVE[f]);
            store.setField(store.getOrCreate(year), f, v);
            cout << "Saved.\n";
        } else if (a == 2) {
            if (r == nullptr || !r->f[f].has) cout << "Nothing to delete.\n";
            else if (askYes("Delete it?")) {
                store.clearField(r, f);
                cout << "Deleted.\n";
            }
        }
    }
}

// ------------------------------------------------------------------ 6. CSV loading (queue)
struct CsvRow {
    int lineNo;
    string text;
    CsvRow() : lineNo(0) {}
};

inline void loadCsv() {
    banner("LOAD A CSV FILE (year,value)");
    cout << "Which data is in the file?\n";
    for (int i = 0; i < NFIELDS; i++) cout << "  " << (i + 1) << ". " << FIELD_NAME[i] << "\n";
    cout << "  " << (NFIELDS + 1) << ". Nominal GDP (full amount)\n";
    cout << "  " << (NFIELDS + 2) << ". Real GDP (full amount)\n";
    cout << "  0. Cancel\n";
    int d = readInt("Choose: ", 0, NFIELDS + 2);
    if (d == 0) return;
    int realBase = 0;
    if (d == NFIELDS + 2) {
        realBase = askYear("Base year of the real GDP values");
        if (realBase == 0) return;
    }
    cout << "File name (for example inflation.csv): ";
    string name = trim(readLine());
    std::ifstream in(name.c_str());
    if (!in) {
        cout << "  Could not open '" << name << "'. Check the name and that the file is in the program folder.\n";
        return;
    }

    // Step 1: every line goes into the QUEUE.
    Queue<CsvRow> waiting;
    string lineText;
    int lineNo = 0;
    while (std::getline(in, lineText)) {
        lineNo++;
        if (trim(lineText).empty()) continue;
        CsvRow row;
        row.lineNo = lineNo;
        row.text = lineText;
        waiting.enqueue(row);
    }
    cout << "  " << waiting.size() << " line(s) read into the queue.\n";

    // Step 2: take them out one by one (first in, first out), check them, and load them.
    int loaded = 0, rejected = 0;
    CsvRow row;
    while (waiting.dequeue(row)) {
        DynamicArray<string> parts;
        splitCsv(row.text, parts);
        double y = 0, v = 0;
        if (parts.size() < 2 || !parseDouble(parts[0], y) || !parseDouble(parts[1], v)) {
            if (row.lineNo == 1) { cout << "  Line 1 skipped (header).\n"; continue; }
            cout << "  Line " << row.lineNo << " rejected: not in the form year,value.\n";
            rejected++;
            continue;
        }
        if (y != (int)y || y < 1960 || y > 2100) {
            cout << "  Line " << row.lineNo << " rejected: year " << num(y, 0) << " is not from 1960 to 2100.\n";
            rejected++;
            continue;
        }
        int year = (int)y;
        bool valid;
        if (d <= NFIELDS) {
            int f = d - 1;
            bool lowOk = FIELD_MIN_INCLUSIVE[f] ? (v >= FIELD_MIN[f]) : (v > FIELD_MIN[f]);
            valid = lowOk && v <= FIELD_MAX[f];
        } else {
            valid = v > 0;
        }
        if (!valid) {
            cout << "  Line " << row.lineNo << " rejected: value " << money(v) << " is outside the allowed range.\n";
            rejected++;
            continue;
        }
        YearRecord* r = store.getOrCreate(year);
        if (d <= NFIELDS) store.setField(r, d - 1, v);
        else if (d == NFIELDS + 1) store.setMode(r, 0, 1, v, 0);
        else store.setMode(r, 1, 1, v, realBase);
        loaded++;
    }
    cout << "\nLoaded " << loaded << " row(s). Rejected " << rejected << " row(s).\n";
    if (loaded > 0) {
        int heightBefore = store.tree.height();
        store.rebalance();
        cout << "BST rebalanced (median first): height " << heightBefore << " -> " << store.tree.height() << ".\n";
    }
    store.addHistory("CSV loaded from " + name + " | " + intText(loaded) + " loaded, " + intText(rejected) + " rejected");
}

// ------------------------------------------------------------------ 7. search / list years
inline void searchYears() {
    const char* items[] = {"Find one year (hash table)", "List all years in order (BST)"};
    while (true) {
        int c = showMenu("SEARCH OR LIST YEARS", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = readInt("Year to find (1960-2100): ", 1960, 2100);
            YearRecord* r = store.find(year);
            if (r == nullptr) cout << "  No data entered for " << year << ".\n";
            else showYearGdp(year);
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            cout << "\n" << ys.size() << " year(s): ";
            for (int i = 0; i < ys.size(); i++) cout << ys[i] << " ";
            cout << "\n";
        }
    }
}

// ------------------------------------------------------------------ 9. settings
inline void settingsMenu() {
    cout << "\nCurrent value label: " << store.scaleLabel << "\n";
    cout << "Type a new label (for example Rs.) or press Enter to keep it: ";
    string s = cleanName(readLine());
    if (!s.empty()) {
        store.scaleLabel = s;
        store.saveSettings();
        cout << "Saved.\n";
    }
}

// ------------------------------------------------------------------ module menu
inline void dataMenu() {
    const char* items[] = {"Browse Tables", "Completeness Check", "Edit Simple Inputs", "Delete a Year", "Undo Last Change",
                           "Load CSV File", "Search or List Years", "Save Data File Now", "Settings (value label)"};
    while (true) {
        int c = showMenu("DATA MANAGEMENT", items, 9);
        if (c == 0) return;
        if (c == 1) browseTables();
        else if (c == 2) completenessCheck();
        else if (c == 3) editSimpleInputs();
        else if (c == 4) {
            int year = askYear("Year to delete");
            if (year == 0) continue;
            if (store.find(year) == nullptr) cout << "  No data for " << year << ".\n";
            else if (askYes("  Delete EVERYTHING stored for " + intText(year) + "?")) {
                store.deleteYear(year);
                cout << "  Deleted (you can still use Undo).\n";
            }
        } else if (c == 5) {
            string message;
            store.undoLast(message);
            cout << "  " << message << "\n";
        } else if (c == 6) loadCsv();
        else if (c == 7) searchYears();
        else if (c == 8) {
            if (store.save()) cout << "  Data saved to " << DATA_FILE << ".\n";
            else cout << "  Could not write " << DATA_FILE << ". Nothing was saved.\n";
        } else if (c == 9) settingsMenu();
    }
}

// DsaMenu.h
// Module 8: DSA Laboratory - shows every data structure and algorithm working.


inline bool intBefore(const int& a, const int& b) { return a < b; }

inline void printInts(const string& label, DynamicArray<int>& a) {
    cout << "  " << label << " [";
    for (int i = 0; i < a.size(); i++) {
        cout << a[i];
        if (i < a.size() - 1) cout << ", ";
    }
    cout << "]\n";
}

// ------------------------------------------------------------------ 1. dynamic array
inline void demoDynamicArray() {
    banner("DEMO: DYNAMIC ARRAY");
    DynamicArray<int> a;
    cout << "A new array starts with capacity " << a.getCapacity() << ". When it is full, it doubles.\n\n";
    for (int i = 1; i <= 9; i++) {
        int before = a.getCapacity();
        a.push_back(i * 10);
        cout << "  push_back(" << i * 10 << ")  size=" << a.size() << "  capacity=" << a.getCapacity();
        if (a.getCapacity() != before) cout << "   <- RESIZED (" << before << " -> " << a.getCapacity() << ")";
        cout << "\n";
    }
    printInts("Array now:", a);
    cout << "  Index access a[3] = " << a[3] << "   (O(1): jump straight to the position)\n";
    a.insertAt(2, 999);
    printInts("After insertAt(2, 999) (items shift right, O(n)):", a);
    a.removeAt(0);
    printInts("After removeAt(0) (items shift left, O(n)):", a);
    cout << "  Total resizes: " << a.getResizes() << "\n";
    cout << "  Used in this project: time series, table rows, ranking inputs.\n";
}

// ------------------------------------------------------------------ 2. linked list
inline void demoLinkedList() {
    banner("DEMO: LINKED LIST");
    LinkedList<int> list;
    list.insertBack(10);
    list.insertBack(20);
    list.insertBack(30);
    list.insertFront(5);
    cout << "After insertBack 10, 20, 30 and insertFront 5:\n  head -> ";
    for (LinkedList<int>::Node* p = list.first(); p != nullptr; p = p->next) cout << p->data << " -> ";
    cout << "null\n";
    list.removeAt(2);
    cout << "After removeAt(2) (relink the neighbours, no shifting):\n  head -> ";
    for (LinkedList<int>::Node* p = list.first(); p != nullptr; p = p->next) cout << p->data << " -> ";
    cout << "null\n";
    cout << "  Size = " << list.size() << ". Insert at front/back is O(1); finding a position is O(n).\n";
    cout << "  Used in this project: the sector entries of each GDP component, the custom CPI basket, the history.\n";
}

// ------------------------------------------------------------------ 3. stack
inline void demoStack() {
    banner("DEMO: STACK (LIFO)");
    Stack<int> s;
    int x;
    for (int i = 1; i <= 4; i++) {
        s.push(i * 100);
        cout << "  push(" << i * 100 << ")\n";
    }
    s.peek(x);
    cout << "  peek() = " << x << "  (look at the top without removing)\n";
    while (s.pop(x)) cout << "  pop()  = " << x << "\n";
    cout << "  The last item pushed is the first one out.\n";
    cout << "  Used in this project: Undo. Changes waiting on the undo stack right now: " << store.undo.size() << "\n";
}

// ------------------------------------------------------------------ 4. queue
inline void demoQueue() {
    banner("DEMO: QUEUE (FIFO)");
    Queue<string> q;
    q.enqueue("2021,5.2");
    q.enqueue("2022,6.1");
    q.enqueue("abc,7");
    q.enqueue("2024,4.4");
    cout << "  Four CSV lines were enqueued.\n";
    string row;
    while (q.dequeue(row)) {
        DynamicArray<string> p;
        splitCsv(row, p);
        double y = 0, v = 0;
        bool ok = p.size() == 2 && parseDouble(p[0], y) && parseDouble(p[1], v);
        cout << "  dequeue() = " << row << "   -> " << (ok ? "valid, would be loaded" : "REJECTED") << "\n";
    }
    cout << "  The first line in is the first line checked.\n";
    cout << "  Used in this project: CSV rows waiting to be validated.\n";
}

// ------------------------------------------------------------------ 5. BST
inline void demoBst() {
    banner("DEMO: BINARY SEARCH TREE (key = year)");
    int sample[7] = {2015, 2010, 2020, 2005, 2012, 2018, 2025};
    Bst<int> tree;
    for (int i = 0; i < 7; i++) tree.insert(sample[i], 0);
    DynamicArray<int> keys;
    tree.inorder(keys);
    cout << "Inserted in this order: 2015 2010 2020 2005 2012 2018 2025\n";
    printInts("In-order traversal (always sorted):", keys);
    cout << "  Height: " << tree.height() << "\n";

    DynamicArray<int> path;
    tree.findWithPath(2018, path);
    printInts("Search path for 2018:", path);
    cout << "  Only " << path.size() << " of 7 nodes were visited.\n";

    DynamicArray<int> range;
    tree.rangeQuery(2011, 2019, range);
    printInts("Range query 2011..2019:", range);

    // Insertion order matters.
    Bst<int> chain, balanced;
    for (int y = 2010; y <= 2024; y++) chain.insert(y, 0);
    int order[15] = {2017, 2013, 2021, 2011, 2015, 2019, 2023, 2010, 2012, 2014, 2016, 2018, 2020, 2022, 2024};
    for (int i = 0; i < 15; i++) balanced.insert(order[i], 0);
    cout << "\nInsertion order matters (15 years):\n";
    cout << "  Years inserted in sorted order : height " << chain.height() << "  (the tree is a chain, search is O(n))\n";
    cout << "  Years inserted median-first    : height " << balanced.height() << "  (balanced, search is O(log n))\n";
    cout << "  This is why the program loads its data file median-first.\n";

    cout << "\nYour real data: " << store.yearCount() << " year(s), tree height " << store.tree.height() << ".\n";
}

// ------------------------------------------------------------------ 6. hash table
inline void showBuckets(HashTable<int>& h) {
    for (int b = 0; b < h.getTableSize(); b++) {
        DynamicArray<int> keys;
        h.keysInBucket(b, keys);
        if (keys.size() == 0) continue;   // only the buckets that hold something
        cout << "  bucket " << padL(intText(b), 2) << ": ";
        for (int i = 0; i < keys.size(); i++) cout << keys[i] << (i < keys.size() - 1 ? " -> " : "");
        if (keys.size() > 1) cout << "      <- collision: " << keys.size() << " keys share this bucket (chain)";
        cout << "\n";
    }
}

inline void demoHashTable() {
    banner("DEMO: HASH TABLE (separate chaining)");
    HashTable<int> h;
    cout << "Hash function: bucket = year % tableSize. Starting table size: " << h.getTableSize() << ".\n\n";
    cout << "Step 1: these years all give the same bucket (they differ by 11), so they COLLIDE:\n";
    int first[5] = {2000, 2011, 2022, 2033, 2005};
    for (int i = 0; i < 5; i++) {
        int bucket = h.bucketOf(first[i]);
        h.insert(first[i], first[i]);
        cout << "  insert " << first[i] << "  ->  " << first[i] << " % " << h.getTableSize() << " = bucket " << bucket
             << (h.chainLength(bucket) > 1 ? "   (collision, added to the chain)" : "") << "\n";
    }
    showBuckets(h);

    cout << "\nStep 2: insert 2013 .. 2019. When the load factor passes 0.75 the table is rebuilt (rehash):\n";
    for (int y = 2013; y <= 2019; y++) {
        int before = h.getTableSize();
        h.insert(y, y);
        cout << "  insert " << y << "   load factor " << money(h.loadFactor(), 2);
        if (before != h.getTableSize()) cout << "   -> REHASH: table size " << before << " -> " << h.getTableSize() << ", every key is placed again";
        cout << "\n";
    }
    showBuckets(h);
    cout << "\n  Keys: " << h.getCount() << "   Buckets: " << h.getTableSize() << "   Load factor: " << money(h.loadFactor(), 2)
         << "   Longest chain: " << h.longestChain() << "   Rehashes: " << h.getRehashes() << "\n";
    int* found = h.find(2022);
    cout << "  find(2022) -> " << (found ? "found without looking at every key (average O(1))" : "not found") << "\n";
    cout << "\nYour real data: " << store.index.getCount() << " year(s), " << store.index.getTableSize() << " buckets, load "
         << money(store.index.loadFactor(), 2) << ", longest chain " << store.index.longestChain() << ".\n";
}

// ------------------------------------------------------------------ 7. heap
inline void demoHeap() {
    banner("DEMO: MIN-HEAP AND TOP-K");
    int sample[8] = {42, 7, 19, 3, 25, 11, 30, 5};
    MinHeap<int> heap(intBefore);
    cout << "Inserting: 42 7 19 3 25 11 30 5\n";
    for (int i = 0; i < 8; i++) heap.insert(sample[i]);
    cout << "Heap as an array: [";
    for (int i = 0; i < heap.size(); i++) cout << heap.itemAt(i) << (i < heap.size() - 1 ? ", " : "");
    cout << "]   (parent of position i is (i-1)/2; the smallest is always first)\n";
    cout << "Extracting the minimum repeatedly gives sorted order: ";
    int x;
    while (heap.extractMin(x)) cout << x << " ";
    cout << "\nComparisons used: " << heap.comparisons << "  (insert and extract are O(log n))\n";

    DynamicArray<YearValue> all;
    int years[8] = {2016, 2017, 2018, 2019, 2020, 2021, 2022, 2023};
    double growth[8] = {4.6, 6.1, 6.1, -0.9, -0.5, 5.7, 6.2, -0.2};
    for (int i = 0; i < 8; i++) {
        YearValue yv;
        yv.year = years[i];
        yv.value = growth[i];
        all.push_back(yv);
    }
    DynamicArray<YearValue> best;
    long comps = 0;
    topK(all, 3, true, best, comps);
    cout << "\nTop-3 growth years from 8 sample years (heap of size 3, " << comps << " comparisons):\n";
    for (int i = 0; i < best.size(); i++) cout << "  " << (i + 1) << ". " << best[i].year << "  " << money(best[i].value) << "\n";
    cout << "  (Sample numbers for the demonstration only, not Pakistan data.)\n";
}

// ------------------------------------------------------------------ 8. sorting comparison
inline void demoSorting() {
    banner("DEMO: SORTING COMPARISON");
    int sample[10] = {64, 25, 12, 22, 11, 90, 3, 47, 33, 8};
    DynamicArray<int> original;
    for (int i = 0; i < 10; i++) original.push_back(sample[i]);
    printInts("Unsorted:", original);

    const char* names[4] = {"Bubble sort", "Selection sort", "Insertion sort", "Merge sort"};
    const char* big[4] = {"O(n^2)", "O(n^2)", "O(n^2)", "O(n log n)"};
    for (int m = 0; m < 4; m++) {
        DynamicArray<int> a;
        for (int i = 0; i < original.size(); i++) a.push_back(original[i]);
        SortStats st;
        if (m == 0) bubbleSort(a, intBefore, st);
        else if (m == 1) selectionSort(a, intBefore, st);
        else if (m == 2) insertionSort(a, intBefore, st);
        else mergeSort(a, intBefore, st);
        printInts(string(names[m]) + ":", a);
    }

    // The same four algorithms on a bigger array of pseudo-random numbers.
    const int N = 2000;
    DynamicArray<int> data;
    long seed = 12345;
    for (int i = 0; i < N; i++) {
        seed = (seed * 1103515245 + 12345) % 2147483648L;
        data.push_back((int)(seed % 100000));
    }
    cout << "\nThe same algorithms on " << N << " random numbers:\n";
    cout << "  " << padR("Algorithm", 18) << padL("Comparisons", 14) << padL("Swaps/moves", 14) << padL("Time (ms)", 12) << "  Complexity\n";
    for (int m = 0; m < 4; m++) {
        DynamicArray<int> a;
        for (int i = 0; i < data.size(); i++) a.push_back(data[i]);
        SortStats st;
        clock_t start = clock();
        if (m == 0) bubbleSort(a, intBefore, st);
        else if (m == 1) selectionSort(a, intBefore, st);
        else if (m == 2) insertionSort(a, intBefore, st);
        else mergeSort(a, intBefore, st);
        double ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
        cout << "  " << padR(names[m], 18) << padL(intText((int)st.comparisons), 14) << padL(intText((int)st.swaps), 14)
             << padL(money(ms, 2), 12) << "  " << big[m] << "\n";
    }
    cout << "  Merge sort needs far fewer comparisons. The project uses it for every ranking.\n";
}

// ------------------------------------------------------------------ 9. searching comparison
inline void demoSearching() {
    banner("DEMO: LINEAR SEARCH vs BINARY SEARCH");
    DynamicArray<int> a;
    for (int i = 1; i <= 1000; i++) a.push_back(i * 3);   // sorted: 3, 6, 9, ... 3000
    int keys[3] = {3, 1500, 2999};
    cout << "Searching a sorted array of 1000 numbers (3, 6, 9, ... 3000):\n";
    cout << "  " << padR("Key", 8) << padL("Linear steps", 16) << padL("Binary steps", 16) << "  Result\n";
    for (int i = 0; i < 3; i++) {
        long ls, bs;
        int p1 = linearSearch(a, keys[i], ls);
        int p2 = binarySearch(a, keys[i], bs);
        cout << "  " << padR(intText(keys[i]), 8) << padL(intText((int)ls), 16) << padL(intText((int)bs), 16)
             << "  " << (p1 >= 0 && p1 == p2 ? "found at index " + intText(p1) : "not found") << "\n";
    }
    cout << "  Linear search is O(n). Binary search is O(log n) but ONLY works on sorted data.\n";
}

// ------------------------------------------------------------------ 10. complexity
inline void showComplexity() {
    banner("TIME COMPLEXITIES USED IN THIS PROJECT");
    cout << "  " << padR("Structure / algorithm", 30) << padR("Operation", 22) << "Complexity\n";
    cout << "  " << rep('-', 66) << "\n";
    cout << "  " << padR("Dynamic array", 30) << padR("append / index", 22) << "O(1) / O(1)\n";
    cout << "  " << padR("", 30) << padR("insert / remove middle", 22) << "O(n)\n";
    cout << "  " << padR("Linked list", 30) << padR("insert front or back", 22) << "O(1)\n";
    cout << "  " << padR("", 30) << padR("search / remove at pos", 22) << "O(n)\n";
    cout << "  " << padR("Stack, Queue", 30) << padR("push, pop, enqueue", 22) << "O(1)\n";
    cout << "  " << padR("Binary search tree", 30) << padR("insert / search", 22) << "O(log n) average, O(n) worst\n";
    cout << "  " << padR("", 30) << padR("in-order / range", 22) << "O(n) / O(log n + k)\n";
    cout << "  " << padR("Hash table", 30) << padR("insert / find", 22) << "O(1) average, O(n) worst\n";
    cout << "  " << padR("Min-heap", 30) << padR("insert / extract", 22) << "O(log n)\n";
    cout << "  " << padR("Bubble/selection/insertion", 30) << padR("sort", 22) << "O(n^2)\n";
    cout << "  " << padR("Merge sort", 30) << padR("sort", 22) << "O(n log n)\n";
    cout << "  " << padR("Linear search", 30) << padR("search", 22) << "O(n)\n";
    cout << "  " << padR("Binary search", 30) << padR("search (sorted data)", 22) << "O(log n)\n";
}

// ------------------------------------------------------------------ 11. statistics
inline void showStats() {
    banner("STRUCTURE STATISTICS (YOUR REAL DATA)");
    cout << "  Years stored                : " << store.yearCount() << "\n";
    cout << "  BST height                  : " << store.tree.height() << "\n";
    cout << "  Hash table buckets          : " << store.index.getTableSize() << "\n";
    cout << "  Hash table load factor      : " << money(store.index.loadFactor(), 2) << "\n";
    cout << "  Hash table longest chain    : " << store.index.longestChain() << "\n";
    cout << "  Hash table rehashes         : " << store.index.getRehashes() << "\n";
    cout << "  Undo stack size             : " << store.undo.size() << "\n";
    cout << "  Custom CPI basket items (list): " << store.basket.size() << "\n";
    cout << "  Calculation history (list)  : " << store.history.size() << "\n";
}

inline void dsaMenu() {
    const char* items[] = {"Dynamic Array", "Linked List", "Stack", "Queue", "Binary Search Tree", "Hash Table",
                           "Min-Heap and Top-K", "Sorting Comparison", "Searching Comparison", "Time Complexities",
                           "Statistics of My Data"};
    while (true) {
        int c = showMenu("DSA LABORATORY", items, 11);
        if (c == 0) return;
        if (c == 1) demoDynamicArray();
        else if (c == 2) demoLinkedList();
        else if (c == 3) demoStack();
        else if (c == 4) demoQueue();
        else if (c == 5) demoBst();
        else if (c == 6) demoHashTable();
        else if (c == 7) demoHeap();
        else if (c == 8) demoSorting();
        else if (c == 9) demoSearching();
        else if (c == 10) showComplexity();
        else if (c == 11) showStats();
    }
}

// ReportMenu.h
// Module 9: Reports. Every report is written to any output stream, so the same code
// writes the report file (ofstream) and shows it on the screen (cout).
// A report never asks questions and never prints 0.00 or NaN for missing data.


const int RW = 82;   // report width

inline void rptTitle(ostream& out, const string& title, int year) {
    out << rep('=', RW) << "\n";
    int space = (RW - (int)title.size()) / 2;
    if (space < 0) space = 0;
    out << rep(' ', space) << title << "\n";
    out << rep('=', RW) << "\n";
    out << "Country: Pakistan      Year: " << year << "\n";
    out << "Generated: " << nowText() << "      Unit: " << store.scaleLabel << "\n";
    out << rep('-', RW) << "\n";
}

inline void rptSection(ostream& out, const string& name) {
    out << "\n" << name << "\n" << rep('-', RW) << "\n";
}

inline void rptLine(ostream& out, const string& label, const string& value, const string& note = "") {
    out << "  " << padR(label, 34) << padL(value, 16);
    if (!note.empty()) out << "   " << note;
    out << "\n";
}

// ------------------------------------------------------------------ nominal / real GDP report
inline void writeGdpReport(ostream& out, int year, int mode) {
    string name = (mode == 0) ? "NOMINAL GDP REPORT" : "REAL GDP REPORT";
    rptTitle(out, "MACROLENS - " + name, year);
    YearRecord* r = store.find(year);
    if (r == nullptr || store.modeOf(r, mode) == 0) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    int m = store.modeOf(r, mode);
    out << "Entry mode: " << (m == 1 ? "full amount" : "by sector");
    if (mode == 1) out << "      Base year: " << (r->realBase > 0 ? intText(r->realBase) : "not stated");
    out << "\n";

    string w;
    double gdp = 0, v;
    bool gdpOk = gdpOf(r, mode, gdp, w);

    rptSection(out, "SUMMARY");
    rptLine(out, mode == 0 ? "Nominal GDP" : "Real GDP", gdpOk ? money(gdp) : "N/A", gdpOk ? "" : "(" + w + ")");
    rptLine(out, "Population (millions)", r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A");
    rptLine(out, "GDP per capita", perCapita(year, mode, v, w) ? money(v) : "N/A");
    rptLine(out, "Growth over " + intText(year - 1), gdpGrowth(year, mode, v, w) ? money(v) + " %" : "N/A");
    rptLine(out, "GDP deflator", deflatorOf(year, v, w) ? money(v) : "N/A");

    if (m == 2) {
        rptSection(out, "COMPONENTS");
        out << "  " << padR("Component", 30) << padL("Amount", 16) << padL("% of GDP", 14) << "\n";
        for (int c = 0; c < NCOMP; c++) {
            double t = 0;
            bool ok = compTotal(r, mode, c, t);
            out << "  " << padR(COMP_NAME[c], 30) << padL(ok ? money(t) : "N/A", 16) << padL(pctText(ok && gdpOk, t, gdp), 14) << "\n";
        }
        double x = 0, mm = 0;
        if (compTotal(r, mode, COMP_X, x) && compTotal(r, mode, COMP_M, mm)) {
            out << "  " << padR("Net exports (X - M)", 30) << padL(money(x - mm), 16) << padL(pctText(gdpOk, x - mm, gdp), 14) << "\n";
        }
        for (int c = 0; c < NCOMP; c++) {
            rptSection(out, string(COMP_NAME[c]) + " - sectors");
            LinkedList<Entry>& list = store.items(r, mode, c);
            if (list.size() == 0) {
                bool zero = (mode == 0) ? r->nomZero[c] : r->realZero[c];
                out << (zero ? "  Marked as zero.\n" : "  No data entered.\n");
                continue;
            }
            double total = listTotal(list);
            out << "  " << padR("Sector", 31) << padL(mode == 0 ? "Price" : "Base price", 11) << padL("Qty", 17)
                << padL("Value", 17) << padL("% of comp.", 12) << "\n";
            for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) {
                out << "  " << padR(p->data.sector, 31) << padL(money(p->data.price), 11) << padL(money(p->data.qty), 17)
                    << padL(money(p->data.value()), 17) << padL(pctText(true, p->data.value(), total), 12) << "\n";
            }
            out << "  " << padR("Total", 59) << padL(money(total), 17) << padL("100.00 %", 12) << "\n";
        }
    }

    rptSection(out, "INTERPRETATION");
    bool said = false;
    if (m == 2 && gdpOk && gdp != 0) {
        int big = -1;
        double bigVal = 0;
        for (int c = 0; c < 3; c++) {
            double t = 0;
            if (compTotal(r, mode, c, t) && (big < 0 || t > bigVal)) { big = c; bigVal = t; }
        }
        if (big >= 0) {
            out << "  " << COMP_NAME[big] << " is the largest component at " << money(bigVal / gdp * 100) << " % of GDP.\n";
            said = true;
        }
    }
    if (gdpGrowth(year, mode, v, w)) {
        out << "  GDP " << (v >= 0 ? "grew" : "fell") << " by " << money(v < 0 ? -v : v) << " % compared with " << (year - 1) << ".\n";
        said = true;
    }
    if (!said) out << "  Not enough data for an interpretation.\n";

    rptSection(out, "DATA NOTES");
    bool note = false;
    if (!gdpOk) { out << "  " << (mode == 0 ? "Nominal" : "Real") << " GDP cannot be calculated: " << w << ".\n"; note = true; }
    if (!r->f[F_POP].has) { out << "  Population not entered, so GDP per capita is N/A.\n"; note = true; }
    if (!gdpGrowth(year, mode, v, w)) { out << "  Growth is N/A (" << w << ").\n"; note = true; }
    if (mode == 0 && store.modeOf(r, 1) == 0) { out << "  Real GDP not entered for this year.\n"; note = true; }
    if (mode == 1 && store.modeOf(r, 0) == 0) { out << "  Nominal GDP not entered for this year.\n"; note = true; }
    if (!note) out << "  No missing data.\n";

    rptSection(out, "FORMULAS USED");
    out << "  GDP = C + I + G + (X - M)\n";
    out << "  Value = Price x Quantity\n";
    if (mode == 1) out << "  Real GDP = sum (Quantity this year x Base-year price)\n";
    out << "  GDP per capita = GDP / (Population x 1,000,000)\n";
    out << "  Growth % = (GDP this year - GDP last year) / GDP last year x 100\n";
    out << "\n" << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ both
inline void writeBothReport(ostream& out, int year) {
    writeGdpReport(out, year, 0);
    out << "\n\n";
    writeGdpReport(out, year, 1);
    out << "\n\n";
    rptTitle(out, "MACROLENS - NOMINAL AND REAL GDP", year);
    string w;
    double n = 0, re = 0, d = 0;
    rptLine(out, "Nominal GDP", nominalGdp(year, n, w) ? money(n) : "N/A");
    rptLine(out, "Real GDP", realGdp(year, re, w) ? money(re) : "N/A");
    rptLine(out, "GDP deflator", deflatorOf(year, d, w) ? money(d) : "N/A", "(nominal / real x 100)");
    double g1 = 0, g2 = 0;
    rptLine(out, "Nominal growth", gdpGrowth(year, 0, g1, w) ? money(g1) + " %" : "N/A");
    rptLine(out, "Real growth", gdpGrowth(year, 1, g2, w) ? money(g2) + " %" : "N/A");
    out << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ inflation report
inline void writeInflationReport(ostream& out, int year) {
    rptTitle(out, "MACROLENS - INFLATION REPORT", year);
    string w;
    double v = 0, now = 0, before = 0;
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    rptSection(out, "CPI INFLATION");
    int srcNow = SRC_NONE, srcBefore = SRC_NONE;
    bool a = cpiOfSrc(year, now, w, srcNow);
    rptLine(out, "CPI " + intText(year), a ? money(now) : "N/A", a ? "(" + srcName(srcNow) + ")" : "(" + w + ")");
    bool b = cpiOfSrc(year - 1, before, w, srcBefore);
    rptLine(out, "CPI " + intText(year - 1), b ? money(before) : "N/A", b ? "(" + srcName(srcBefore) + ")" : "");
    if (a && b && srcNow == srcBefore && before != 0) {
        double rate = (now - before) / before * 100.0;
        out << "  Inflation = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(rate) << " %\n";
    } else if (a && b && srcNow != srcBefore) {
        out << "  CPI inflation: N/A (the two CPIs are of different kinds)\n";
    } else {
        out << "  CPI inflation: N/A\n";
    }

    rptSection(out, "GDP DEFLATOR INFLATION");
    a = deflatorOf(year, now, w);
    rptLine(out, "Deflator " + intText(year), a ? money(now) : "N/A");
    b = deflatorOf(year - 1, before, w);
    rptLine(out, "Deflator " + intText(year - 1), b ? money(before) : "N/A");
    if (a && b && before != 0) {
        double rate = (now - before) / before * 100.0;
        out << "  Inflation = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(rate) << " %\n";
    } else {
        out << "  Deflator inflation: N/A\n";
    }

    if (a && srcNow == SRC_CUSTOM) {
        rptSection(out, "CUSTOM LASPEYRES CALCULATION (base year " + intText(store.basketBase) + ")");
        out << "  " << padR("Item", 18) << padL("Q0", 9) << padL("P0", 9) << padL("Pt", 9) << "\n";
        for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
            double price = p->data.basePrice;
            if (year != store.basketBase) basketPriceOf(r, p->data.name, price);
            out << "  " << padR(p->data.name, 18) << padL(money(p->data.qty), 9) << padL(money(p->data.basePrice), 9) << padL(money(price), 9) << "\n";
        }
        out << "  CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100. Q0 is user-defined (not an official PBS quantity).\n";
    } else if (a && srcNow == SRC_PBS) {
        PbsResult res;
        string w3;
        if (cpiPbs(r, res, w3)) {
            rptSection(out, "PBS-WEIGHTED CALCULATION (base year " + intText(store.pbsBaseYear) + ")");
            out << "  Fixed official PBS 2015-16 national group weights. Items available: " << res.used << " of " << N_ITEMS
                << ", missing prices: " << res.missing << ", groups with prices: " << res.groupsUsed << " of " << NGROUPS << "\n";
        }
    }

    rptSection(out, "ALL YEARS (CPI inflation %)");
    DynamicArray<int> ys;
    store.years(ys);
    int count = 0, hiYear = 0, loYear = 0;
    double hi = 0, lo = 0;
    for (int i = 0; i < ys.size(); i++) {
        if (!cpiInflation(ys[i], v, w)) continue;
        count++;
        out << "  " << ys[i] << "   " << padL(money(v), 10) << " %\n";
        if (count == 1 || v > hi) { hi = v; hiYear = ys[i]; }
        if (count == 1 || v < lo) { lo = v; loYear = ys[i]; }
    }
    if (count == 0) out << "  No CPI inflation values available.\n";
    else {
        out << "  Highest: " << hiYear << " (" << money(hi) << " %)   Lowest: " << loYear << " (" << money(lo) << " %)\n";
    }
    rptSection(out, "FORMULAS USED");
    out << "  Inflation % = (Price index this year - last year) / last year x 100\n";
    out << "  Deflator = Nominal GDP / Real GDP x 100\n";
    out << "  PBS-weighted CPI = sum(Wg x group index) / sum(Wg)\n";
    out << "  Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100\n";
    out << "\n" << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ other analysis report
inline void writeOtherReport(ostream& out, int year) {
    rptTitle(out, "MACROLENS - OTHER ANALYSIS REPORT", year);
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    string w;
    double gdp = 0, x, m, c, inv, g;
    bool gOk = nominalGdp(year, gdp, w);
    rptSection(out, "TRADE BALANCE");
    if (nominalComp(year, COMP_X, x) && nominalComp(year, COMP_M, m)) {
        rptLine(out, "Exports", money(x));
        rptLine(out, "Imports", money(m));
        rptLine(out, "Trade balance (X - M)", money(x - m), x - m >= 0 ? "surplus" : "deficit");
        rptLine(out, "% of GDP", pctText(gOk, x - m, gdp));
    } else out << "  N/A (needs GDP entered by sector)\n";

    rptSection(out, "BUDGET BALANCE");
    if (r->f[F_GOVREV].has) {
        double exp = 0;
        string basis;
        bool ok = false;
        if (r->f[F_GOVEXP].has) { exp = r->f[F_GOVEXP].v; basis = "typed total expenditure"; ok = true; }
        else if (nominalComp(year, COMP_G, exp)) { basis = "government purchases (G) from GDP"; ok = true; }
        if (ok) {
            rptLine(out, "Government revenue", money(r->f[F_GOVREV].v));
            rptLine(out, "Government expenditure", money(exp), basis);
            rptLine(out, "Budget balance", money(r->f[F_GOVREV].v - exp), r->f[F_GOVREV].v - exp >= 0 ? "surplus" : "deficit");
            rptLine(out, "% of GDP", pctText(gOk, r->f[F_GOVREV].v - exp, gdp));
        } else out << "  N/A (expenditure not available)\n";
    } else out << "  N/A (government revenue not entered)\n";

    rptSection(out, "CONSUMPTION");
    if (nominalComp(year, COMP_C, c)) {
        rptLine(out, "Consumption", money(c));
        rptLine(out, "% of GDP", pctText(gOk, c, gdp));
    } else out << "  N/A\n";

    rptSection(out, "NATIONAL SAVING");
    SavingResult s;
    string missing;
    if (nationalSaving(year, s, missing)) {
        rptLine(out, "Net taxes T", money(s.T));
        rptLine(out, "Private saving (Y - T - C)", money(s.privateSaving));
        rptLine(out, "Public saving (T - G)", money(s.publicSaving));
        rptLine(out, "National saving (Y - C - G)", money(s.nationalSaving));
        rptLine(out, "Saving rate", money(s.rate) + " %");
        out << "  GDP is used as a proxy for national income.\n";
    } else out << "  N/A. Missing: " << missing << "\n";

    rptSection(out, "RATIOS");
    if (gOk && nominalComp(year, COMP_X, x) && nominalComp(year, COMP_M, m) && nominalComp(year, COMP_I, inv) && nominalComp(year, COMP_G, g)) {
        rptLine(out, "Trade openness (X + M) / GDP", pctText(true, x + m, gdp));
        rptLine(out, "Investment rate I / GDP", pctText(true, inv, gdp));
        rptLine(out, "Government size G / GDP", pctText(true, g, gdp));
    } else out << "  N/A\n";
    out << "\n" << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ year profile
inline void profileLine(ostream& out, const string& name, const string& unit, bool ok, double v, const string& status) {
    out << "  " << padR(name, 30) << padL(ok ? money(v) : "N/A", 18) << "  " << padR(unit, 16) << (ok ? status : "missing") << "\n";
}

inline void writeProfileReport(ostream& out, int year) {
    rptTitle(out, "MACROLENS - YEAR PROFILE", year);
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    string w;
    double v = 0;
    out << "  " << padR("Indicator", 30) << padL("Value", 18) << "  " << padR("Unit", 16) << "Status\n";
    out << rep('-', RW) << "\n";
    string gdpStatus = (r->nomMode == 1) ? "entered" : "calculated";
    profileLine(out, "Nominal GDP", store.scaleLabel, nominalGdp(year, v, w), v, gdpStatus);
    profileLine(out, "Real GDP", store.scaleLabel, realGdp(year, v, w), v, (r->realMode == 1) ? "entered" : "calculated");
    profileLine(out, "Nominal GDP growth", "%", gdpGrowth(year, 0, v, w), v, "calculated");
    profileLine(out, "Real GDP growth", "%", gdpGrowth(year, 1, v, w), v, "calculated");
    profileLine(out, "GDP per capita (nominal)", "Rs. per person", perCapita(year, 0, v, w), v, "calculated");
    profileLine(out, "CPI", "index", cpiOf(year, v, w), v, r->f[F_CPI].has ? "entered" : "calculated");
    profileLine(out, "CPI inflation", "%", cpiInflation(year, v, w), v, "calculated");
    profileLine(out, "GDP deflator", "index", deflatorOf(year, v, w), v, r->f[F_DEFL].has ? "entered" : "calculated");
    profileLine(out, "Deflator inflation", "%", deflatorInflation(year, v, w), v, "calculated");
    for (int c = 0; c < 3; c++) {
        profileLine(out, COMP_NAME[c], store.scaleLabel, nominalComp(year, c, v), v, "calculated");
    }
    profileLine(out, "Net exports (X - M)", store.scaleLabel, netExports(year, v), v, "calculated");
    SavingResult s;
    string missing;
    bool sOk = nationalSaving(year, s, missing);
    profileLine(out, "Private saving", store.scaleLabel, sOk, s.privateSaving, "calculated");
    profileLine(out, "Public saving", store.scaleLabel, sOk, s.publicSaving, "calculated");
    profileLine(out, "National saving", store.scaleLabel, sOk, s.nationalSaving, "calculated");
    profileLine(out, "Population", "millions", r->f[F_POP].has, r->f[F_POP].v, "entered");
    profileLine(out, "Unemployment", "%", r->f[F_UNEMP].has, r->f[F_UNEMP].v, "entered");
    out << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ choosing and saving
enum { RP_NOM = 0, RP_REAL, RP_BOTH, RP_INFL, RP_OTHER, RP_PROFILE };

inline void writeOneReport(ostream& out, int kind, int year) {
    if (kind == RP_NOM) writeGdpReport(out, year, 0);
    else if (kind == RP_REAL) writeGdpReport(out, year, 1);
    else if (kind == RP_BOTH) writeBothReport(out, year);
    else if (kind == RP_INFL) writeInflationReport(out, year);
    else if (kind == RP_OTHER) writeOtherReport(out, year);
    else writeProfileReport(out, year);
}

inline void writeReports(ostream& out, int kind, int year) {
    if (year != 0) {
        writeOneReport(out, kind, year);
        return;
    }
    DynamicArray<int> ys;
    store.years(ys);
    if (ys.size() == 0) out << "No data entered yet.\n";
    for (int i = 0; i < ys.size(); i++) {
        writeOneReport(out, kind, ys[i]);
        out << "\n\n";
    }
}

inline bool saveReport(int kind, int year, const string& baseName) {
    string file = baseName + (year == 0 ? "_AllYears" : "_" + intText(year)) + "_" + fileStamp() + ".txt";
    std::ofstream out(file.c_str());
    if (!out) {
        cout << "  Could not create the file " << file << ".\n";
        return false;
    }
    writeReports(out, kind, year);
    out.flush();
    if (!out) {
        cout << "  Writing the file failed. The report was NOT saved.\n";
        return false;
    }
    out.close();
    std::ofstream index("reports_index.txt", std::ios::app);
    if (index) index << file << "\n";
    cout << "  Report saved as " << file << "\n";
    store.addHistory("Report saved | " + file);
    return true;
}

inline void saveYearSummaryReport(int year) {
    saveReport(RP_PROFILE, year, "YearProfile");
}

inline void reportMenu() {
    const char* items[] = {"Nominal GDP Report", "Real GDP Report", "Nominal and Real GDP Report", "Inflation Report",
                           "Other Analysis Report (trade, budget, saving)", "Economic Year Profile",
                           "Calculation History", "Saved Reports List"};
    const char* names[6] = {"NominalGDP", "RealGDP", "NominalAndRealGDP", "Inflation", "OtherAnalysis", "YearProfile"};
    while (true) {
        int c = showMenu("REPORTS", items, 8);
        if (c == 0) return;
        if (c <= 6) {
            int kind = c - 1;
            cout << "1. One year   2. All years\n";
            int year = 0;
            if (readInt("Choose: ", 1, 2) == 1) {
                year = askYear("Year");
                if (year == 0) continue;
            }
            if (saveReport(kind, year, names[kind]) && askYes("Show the report on the screen?")) {
                cout << "\n";
                writeReports(cout, kind, year);
            }
        } else if (c == 7) {
            cout << "\nCALCULATION HISTORY (date and time | calculation | formula | result)\n" << rep('-', RW) << "\n";
            if (store.history.size() == 0) cout << "  No calculations logged yet.\n";
            for (LinkedList<string>::Node* p = store.history.first(); p != nullptr; p = p->next) cout << "  " << p->data << "\n";
            cout << "(The history is also stored in " << HISTORY_FILE << ".)\n";
        } else {
            std::ifstream in("reports_index.txt");
            cout << "\nSAVED REPORTS\n";
            if (!in) cout << "  No reports saved yet.\n";
            else {
                string lineText;
                int n = 0;
                while (std::getline(in, lineText)) {
                    if (trim(lineText).empty()) continue;
                    n++;
                    cout << "  " << n << ". " << lineText << "\n";
                }
            }
        }
    }
}

// FormulaMenu.h
// Module 10: Formulas - a read-only list of every formula the program uses.


inline void formulaLine(const string& formula, const string& meaning, const string& example) {
    cout << "  " << formula << "\n";
    cout << "      Meaning: " << meaning << "\n";
    cout << "      Example: " << example << "\n\n";
}

inline void formulasGdp() {
    banner("GDP FORMULAS");
    cout << "\n";
    formulaLine("Value = Price x Quantity", "value of one sector entry", "10 x 30 = 300");
    formulaLine("GDP = C + I + G + (X - M)", "expenditure approach", "700 + 250 + 200 + (400 - 300) = 1,250");
    formulaLine("Net exports = X - M", "exports minus imports", "400 - 300 = 100");
    formulaLine("Real GDP = sum of (Quantity this year x Base-year price)", "GDP at constant prices", "30 x 8 = 240 for one sector");
    formulaLine("GDP deflator = (Nominal GDP / Real GDP) x 100", "price index from GDP", "(1,250 / 1,000) x 100 = 125");
    formulaLine("Growth % = ((GDP this year - GDP last year) / GDP last year) x 100", "change from the previous year", "((1,100 - 1,000) / 1,000) x 100 = 10 %");
    formulaLine("GDP per capita = GDP / (Population x 1,000,000)", "GDP per person in Rs. (population typed in millions)", "31.8 trillion / (234 million x 1,000,000) = Rs. 135,897");
    formulaLine("Component share % = Component / GDP x 100", "contribution to GDP", "700 / 1,250 x 100 = 56 %");
}

inline void formulasInflation() {
    banner("INFLATION FORMULAS");
    cout << "\n";
    formulaLine("PBS-weighted CPI = sum(Wg x group index) / sum(Wg)", "fixed PBS group weights; group index = average relative", "W 60 and 40, indices 115 and 105: 111");
    formulaLine("Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100", "fixed user-defined base quantities", "(1,320 / 1,200) x 100 = 110");
    formulaLine("CPI inflation % = ((CPI this year - CPI last year) / CPI last year) x 100", "change in consumer prices", "((165 - 150) / 150) x 100 = 10 %");
    formulaLine("Deflator inflation % = ((Deflator this year - last year) / last year) x 100", "change in the GDP deflator", "((132 - 120) / 120) x 100 = 10 %");
    formulaLine("Value in year B = Amount x (CPI B / CPI A)", "purchasing power conversion", "1,000 x (165 / 150) = 1,100");
    formulaLine("Real = (1 + Nominal) / (1 + Inflation) - 1", "interest after inflation", "(1.12 / 1.08) - 1 = 3.70 %");
    formulaLine("Nominal = (1 + Real) x (1 + Inflation) - 1", "interest before inflation", "(1.04 x 1.08) - 1 = 12.32 %");
}

inline void formulasOther() {
    banner("SAVING, BUDGET AND RATIO FORMULAS");
    cout << "\n";
    formulaLine("Net taxes T = Tax revenue - Transfers", "taxes after transfers", "300 - 50 = 250");
    formulaLine("Private saving = Y - T - C", "household saving", "1,250 - 250 - 700 = 300");
    formulaLine("Public saving = T - G", "government saving", "250 - 200 = 50");
    formulaLine("National saving = Y - C - G", "private + public saving", "1,250 - 700 - 200 = 350");
    formulaLine("Saving rate % = National saving / GDP x 100", "saving as a share of GDP", "350 / 1,250 x 100 = 28 %");
    formulaLine("Budget balance = Government revenue - Government expenditure", "surplus or deficit", "400 - 450 = -50 (deficit)");
    formulaLine("Trade balance = Exports - Imports", "surplus or deficit", "400 - 300 = 100 (surplus)");
    formulaLine("Trade openness % = (X + M) / GDP x 100", "exposure to trade", "(400 + 300) / 1,250 x 100 = 56 %");
    formulaLine("Investment rate % = I / GDP x 100", "investment share", "250 / 1,250 x 100 = 20 %");
    formulaLine("Government size % = G / GDP x 100", "government share", "200 / 1,250 x 100 = 16 %");
    formulaLine("Misery index = Inflation + Unemployment", "economic hardship", "8 + 6 = 14");
    cout << "  Note: Y (national income) is approximated by GDP.\n";
}

inline void formulasStats() {
    banner("RELATIONSHIP FORMULAS");
    cout << "\n";
    formulaLine("Mean = sum(x) / n", "average", "(4 + 6 + 8) / 3 = 6");
    formulaLine("Slope b = (n.sum(xy) - sum(x).sum(y)) / (n.sum(x^2) - (sum(x))^2)", "regression slope", "computed from the data");
    formulaLine("Intercept a = mean(y) - b x mean(x)", "regression intercept", "computed from the data");
    formulaLine("Pearson r = (n.sum(xy) - sum(x).sum(y)) / sqrt((n.sum(x^2) - (sum(x))^2) x (n.sum(y^2) - (sum(y))^2))", "strength of the linear link, -1 to +1", "0.8 is a strong positive link");
    formulaLine("R-squared = r x r", "share of variation explained", "0.8 x 0.8 = 0.64");
    cout << "  Correlation does not prove causation.\n";
}

inline void formulaMenu() {
    const char* items[] = {"GDP formulas", "Inflation formulas", "Saving, budget and ratios", "Relationships (correlation, regression)", "Show all"};
    while (true) {
        int c = showMenu("FORMULAS", items, 5);
        if (c == 0) return;
        if (c == 1 || c == 5) formulasGdp();
        if (c == 2 || c == 5) formulasInflation();
        if (c == 3 || c == 5) formulasOther();
        if (c == 4 || c == 5) formulasStats();
    }
}

// ######################################################################
// 5. MAIN PROGRAM
// ######################################################################

// Called if the input stream closes (for example the console window is closed).
static void saveBeforeInputEnds() {
    if (store.dirty) {
        if (store.save()) cout << "Unsaved data was saved to " << DATA_FILE << ".\n";
    }
}

// ---- Read-only summary for the GUI dashboard:  macrolens --summary
// Prints one line per year: year|growth|kind|inflation|saving rate|government revenue  ("-" = not available).
// It only reads the saved data file and calls the same formulas the menus use. Nothing is changed.
static int printSummary() {
    if (!store.load()) {
        cout << "SUMMARY_EMPTY\n";
        return 0;
    }
    DynamicArray<int> ys;
    store.years(ys);
    cout << "SUMMARY_BEGIN\n";
    for (int i = 0; i < ys.size(); i++) {
        int y = ys[i];
        double v = 0;
        string w;
        cout << y << "|";
        if (gdpGrowth(y, 1, v, w)) cout << money(v) << "|real|";
        else if (gdpGrowth(y, 0, v, w)) cout << money(v) << "|nominal|";
        else cout << "-|-|";
        cout << (cpiInflation(y, v, w) ? money(v) : "-") << "|";
        SavingResult s;
        string missing;
        cout << (nationalSaving(y, s, missing) ? money(s.rate) : "-") << "|";
        YearRecord* r = store.find(y);
        cout << ((r != nullptr && r->f[F_GOVREV].has) ? money(r->f[F_GOVREV].v) : "-") << "\n";
    }
    cout << "SUMMARY_END\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && string(argv[1]) == "--summary") return printSummary();
    g_inputEndHook = saveBeforeInputEnds;

    store.loadSettings();
    store.loadHistory();
    cout << "\n" << rep('=', 56) << "\n";
    cout << "                 MACROLENS\n";
    cout << "   Pakistan Macroeconomic Analysis & Intelligence Portal\n";
    cout << rep('=', 56) << "\n";
    if (store.load()) cout << "Saved data loaded: " << store.yearCount() << " year(s).\n";
    else cout << "No saved data found. Starting with no data.\n";

    const char* items[] = {"GDP Management", "Inflation", "Other Economic Analysis", "Relationship Analysis",
                           "Data Management", "DSA Laboratory", "Reports", "Formulas"};
    while (true) {
        int c = showMenu("MACROLENS - MAIN MENU", items, 8, "Exit");
        if (c == 1) gdpMenu();
        else if (c == 2) inflationMenu();
        else if (c == 3) otherMenu();
        else if (c == 4) relationshipMenu();
        else if (c == 5) dataMenu();
        else if (c == 6) dsaMenu();
        else if (c == 7) reportMenu();
        else if (c == 8) formulaMenu();
        else break;   // 0 = Exit
    }

    // ---- Exit: save if needed, then everything is freed by the destructors.
    if (store.dirty) {
        if (askYes("You have unsaved data. Save it before exiting?")) {
            if (store.save()) cout << "Data saved to " << DATA_FILE << ".\n";
            else cout << "Could not save the data file. Your changes were NOT saved.\n";
        }
    }
    cout << "\nThank you for using MACROLENS. Goodbye.\n";
    return 0;
}
