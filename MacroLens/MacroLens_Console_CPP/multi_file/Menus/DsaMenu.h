#pragma once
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
