"""
dsa_lab.py - the DSA Laboratory: every hand-written data structure and algorithm, running live.
Each demo uses the REAL classes from structures.py / algorithms.py and returns a Result.
"""
import time

from .structures import DynamicArray, LinkedList, Stack, Queue, Bst, HashTable, MinHeap
from .algorithms import (SortStats, bubble_sort, selection_sort, insertion_sort, merge_sort,
                         linear_search, binary_search)
from .calc import YearValue, top_k
from .result import Result
from .util import split_csv, parse_number, num, pad_l


def _less(a, b):
    return a < b


def _list_text(label, items):
    return "  %s [%s]" % (label, ", ".join(str(x) for x in items))


# ------------------------------------------------------------------ 1. dynamic array
def demo_array(store, calc):
    r = Result("Dynamic Array", "Resizable array written by hand", file_base="DSA_DynamicArray")
    a = DynamicArray()
    lines = ["A new array starts with capacity %d. When it is full, it doubles." % a.capacity(), ""]
    for i in range(1, 10):
        before = a.capacity()
        a.push_back(i * 10)
        line = "  push_back(%d)  size=%d  capacity=%d" % (i * 10, a.size(), a.capacity())
        if a.capacity() != before:
            line += "   <- RESIZED (%d -> %d)" % (before, a.capacity())
        lines.append(line)
    lines.append(_list_text("Array now:", a.to_list()))
    lines.append("  Index access a[3] = %s   (O(1): jump straight to the position)" % a[3])
    a.insert_at(2, 999)
    lines.append(_list_text("After insert_at(2, 999) (items shift right, O(n)):", a.to_list()))
    a.remove_at(0)
    lines.append(_list_text("After remove_at(0) (items shift left, O(n)):", a.to_list()))
    lines.append("  Total resizes: %d" % a.resizes())
    r.stats([("Final size", a.size()), ("Capacity", a.capacity()), ("Resizes", a.resizes())])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    r.note("Used in this project: time series, table rows and ranking inputs.")
    return r


# ------------------------------------------------------------------ 2. linked list
def demo_list(store, calc):
    r = Result("Linked List", "Singly linked list with a tail pointer", file_base="DSA_LinkedList")
    ll = LinkedList()
    for v in (10, 20, 30):
        ll.insert_back(v)
    ll.insert_front(5)
    lines = ["After insert_back 10, 20, 30 and insert_front 5:",
             "  head -> " + "".join("%s -> " % x for x in ll) + "null"]
    ll.remove_at(2)
    lines += ["After remove_at(2) (relink the neighbours, no shifting):",
              "  head -> " + "".join("%s -> " % x for x in ll) + "null",
              "  Size = %d. Insert at front/back is O(1); finding a position is O(n)." % ll.size()]
    r.stats([("Nodes", ll.size()), ("Insert front/back", "O(1)"), ("Find position", "O(n)")])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    r.note("Used in this project: the sector entries of each GDP component, the custom CPI basket, "
           "the price lists and the calculation history.")
    return r


# ------------------------------------------------------------------ 3. stack
def demo_stack(store, calc):
    r = Result("Stack (LIFO)", "Last in, first out", file_base="DSA_Stack")
    s = Stack()
    lines = []
    for i in range(1, 5):
        s.push(i * 100)
        lines.append("  push(%d)" % (i * 100))
    lines.append("  peek() = %s  (look at the top without removing)" % s.peek())
    while not s.is_empty():
        lines.append("  pop()  = %s" % s.pop())
    lines.append("  The last item pushed is the first one out.")
    r.stats([("Undo steps waiting now", store.undo.size(), "your real data")])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    r.note("Used in this project: Undo. Changes waiting on the undo stack right now: %d" % store.undo.size())
    return r


# ------------------------------------------------------------------ 4. queue
def demo_queue(store, calc):
    r = Result("Queue (FIFO)", "First in, first out", file_base="DSA_Queue")
    q = Queue()
    for row in ("2021,5.2", "2022,6.1", "abc,7", "2024,4.4"):
        q.enqueue(row)
    lines = ["  Four CSV lines were enqueued."]
    valid = 0
    while not q.is_empty():
        row = q.dequeue()
        p = split_csv(row)
        ok = len(p) == 2 and parse_number(p[0]) is not None and parse_number(p[1]) is not None
        valid += 1 if ok else 0
        lines.append("  dequeue() = %-10s -> %s" % (row, "valid, would be loaded" if ok else "REJECTED"))
    lines.append("  The first line in is the first line checked.")
    r.stats([("Lines", 4), ("Valid", valid), ("Rejected", 4 - valid)])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    r.note("Used in this project: CSV rows waiting to be validated (Data Management > Load CSV File).")
    return r


# ------------------------------------------------------------------ 5. BST
def demo_bst(store, calc):
    r = Result("Binary Search Tree (key = year)", "Left = smaller year, right = bigger year", file_base="DSA_BST")
    t = Bst()
    for y in (2015, 2010, 2020, 2005, 2012, 2018, 2025):
        t.insert(y, 0)
    lines = ["Inserted in this order: 2015 2010 2020 2005 2012 2018 2025",
             _list_text("In-order traversal (always sorted):", t.inorder().to_list()),
             "  Height: %d" % t.height()]
    _v, path = t.find_with_path(2018)
    lines.append(_list_text("Search path for 2018:", path))
    lines.append("  Only %d of 7 nodes were visited." % len(path))
    lines.append(_list_text("Range query 2011..2019:", t.range_query(2011, 2019).to_list()))
    chain, balanced = Bst(), Bst()
    for y in range(2010, 2025):
        chain.insert(y, 0)
    for y in (2017, 2013, 2021, 2011, 2015, 2019, 2023, 2010, 2012, 2014, 2016, 2018, 2020, 2022, 2024):
        balanced.insert(y, 0)
    lines += ["", "Insertion order matters (15 years):",
              "  Years inserted in sorted order : height %d  (a chain, search is O(n))" % chain.height(),
              "  Years inserted median-first    : height %d  (balanced, search is O(log n))" % balanced.height(),
              "  This is why the program loads its data file median-first."]
    r.stats([("Sorted insertion height", chain.height(), "chain"), ("Median-first height", balanced.height(), "balanced"),
             ("Your data: years", store.year_count()), ("Your tree height", store.tree.height())])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    r.note("Used in this project: ordered year records, year-range queries (forecasting, relationships) and in-order tables.")
    return r


# ------------------------------------------------------------------ 6. hash table
def _buckets_text(h):
    out = []
    for b in range(h.table_size()):
        keys = h.keys_in_bucket(b)
        if not keys:
            continue
        line = "  bucket %s: %s" % (pad_l(b, 2), " -> ".join(str(k) for k in keys))
        if len(keys) > 1:
            line += "      <- collision: %d keys share this bucket (chain)" % len(keys)
        out.append(line)
    return out


def demo_hash(store, calc):
    r = Result("Hash Table (separate chaining)", "hash = year % table size", file_base="DSA_HashTable")
    h = HashTable()
    lines = ["Hash function: bucket = year %% tableSize. Starting table size: %d." % h.table_size(), "",
             "Step 1: these years all give the same bucket (they differ by 11), so they COLLIDE:"]
    for y in (2000, 2011, 2022, 2033, 2005):
        b = h.bucket_of(y)
        h.insert(y, y)
        lines.append("  insert %d  ->  %d %% %d = bucket %d%s" % (
            y, y, h.table_size(), b, "   (collision, added to the chain)" if h.chain_length(b) > 1 else ""))
    lines += _buckets_text(h)
    lines += ["", "Step 2: insert 2013 .. 2019. When the load factor passes 0.75 the table is rebuilt (rehash):"]
    for y in range(2013, 2020):
        before = h.table_size()
        h.insert(y, y)
        line = "  insert %d   load factor %s" % (y, num(h.load_factor(), 2))
        if before != h.table_size():
            line += "   -> REHASH: table size %d -> %d, every key is placed again" % (before, h.table_size())
        lines.append(line)
    lines += _buckets_text(h)
    lines.append("  find(2022) -> %s" % ("found without looking at every key (average O(1))" if h.find(2022) is not None
                                         else "not found"))
    r.stats([("Keys", h.count()), ("Buckets", h.table_size()), ("Load factor", num(h.load_factor(), 2)),
             ("Longest chain", h.longest_chain()), ("Rehashes", h.rehashes())])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    idx = store.index
    r.kv([("Years stored", idx.count()), ("Buckets", idx.table_size()), ("Load factor", num(idx.load_factor(), 2)),
          ("Longest chain", idx.longest_chain())], title="Your real data (year lookup table)")
    r.note("Used in this project: instant lookup of one year's record.")
    return r


# ------------------------------------------------------------------ 7. heap
def demo_heap(store, calc):
    r = Result("Min-Heap and Top-K", "Array-based binary heap", file_base="DSA_MinHeap")
    heap = MinHeap(_less)
    sample = [42, 7, 19, 3, 25, 11, 30, 5]
    for v in sample:
        heap.insert(v)
    lines = ["Inserting: " + " ".join(str(v) for v in sample),
             "Heap as an array: [%s]   (parent of position i is (i-1)//2; the smallest is always first)"
             % ", ".join(str(heap.item_at(i)) for i in range(heap.size()))]
    out = []
    while not heap.is_empty():
        out.append(heap.extract_min())
    lines.append("Extracting the minimum repeatedly gives sorted order: " + " ".join(str(v) for v in out))
    lines.append("Comparisons used: %d  (insert and extract are O(log n))" % heap.comparisons)
    years = list(range(2016, 2024))
    growth = [4.6, 6.1, 6.1, -0.9, -0.5, 5.7, 6.2, -0.2]
    best, comps = top_k([YearValue(y, g) for y, g in zip(years, growth)], 3, True)
    lines += ["", "Top-3 growth years from 8 sample years (heap of size 3, %d comparisons):" % comps]
    rows = []
    for i, b in enumerate(best):
        lines.append("  %d. %d  %s" % (i + 1, b.year, num(b.value)))
        rows.append([i + 1, b.year, num(b.value)])
    lines.append("  (Sample numbers for the demonstration only, not Pakistan data.)")
    r.stats([("Heap comparisons", heap.comparisons), ("Top-K comparisons", comps)])
    r.heading("Step by step")
    r.pre("\n".join(lines))
    r.table(["Rank", "Year", "Growth % (sample)"], rows, title="Top-3 of the sample", align=["r", "r", "r"], name="TopK")
    r.note("Used in this project: Top-K years in every Max / Min and Ranking screen.")
    return r


# ------------------------------------------------------------------ 8. sorting
_SORTS = [("Bubble sort", bubble_sort, "O(n^2)"), ("Selection sort", selection_sort, "O(n^2)"),
          ("Insertion sort", insertion_sort, "O(n^2)"), ("Merge sort", merge_sort, "O(n log n)")]


def demo_sort(store, calc):
    r = Result("Sorting Comparison", "Four hand-written sorts", file_base="DSA_Sorting")
    sample = [64, 25, 12, 22, 11, 90, 3, 47, 33, 8]
    lines = [_list_text("Unsorted:", sample)]
    for name, fn, _big in _SORTS:
        a = DynamicArray.from_list(sample)
        fn(a, _less, SortStats())
        lines.append(_list_text(name + ":", a.to_list()))
    data, seed = [], 12345
    for _ in range(2000):
        seed = (seed * 1103515245 + 12345) % 2147483648
        data.append(seed % 100000)
    rows = []
    for name, fn, big in _SORTS:
        a = DynamicArray.from_list(data)
        st = SortStats()
        t0 = time.perf_counter()
        fn(a, _less, st)
        ms = (time.perf_counter() - t0) * 1000.0
        rows.append([name, "{:,}".format(st.comparisons), "{:,}".format(st.swaps), num(ms, 2), big])
    r.heading("The four sorts on 10 numbers")
    r.pre("\n".join(lines))
    r.table(["Algorithm", "Comparisons", "Swaps / moves", "Time (ms)", "Complexity"], rows,
            title="The same algorithms on 2000 pseudo-random numbers", align=["l", "r", "r", "r", "l"], name="Sorting")
    r.note("Merge sort needs far fewer comparisons. The project uses it for every ranking.")
    return r


# ------------------------------------------------------------------ 9. searching
def demo_search(store, calc):
    r = Result("Linear vs Binary Search", "Searching a sorted array of 1000 numbers", file_base="DSA_Searching")
    a = DynamicArray.from_list([i * 3 for i in range(1, 1001)])
    rows = []
    for key in (3, 1500, 2999):
        i1, s1 = linear_search(a, key)
        i2, s2 = binary_search(a, key)
        rows.append([key, s1, s2, ("found at index %d" % i1) if i1 >= 0 and i1 == i2 else "not found"])
    r.table(["Key", "Linear steps", "Binary steps", "Result"], rows, title="Numbers 3, 6, 9, ... 3000",
            align=["r", "r", "r", "l"], name="Searching")
    r.note("Linear search is O(n). Binary search is O(log n) but ONLY works on sorted data.")
    return r


# ------------------------------------------------------------------ 10. complexity
def demo_complexity(store, calc):
    r = Result("Time Complexities", "Used in this project", file_base="DSA_Complexities")
    rows = [
        ["Dynamic array", "append / index", "O(1) / O(1)"], ["", "insert / remove middle", "O(n)"],
        ["Linked list", "insert front or back", "O(1)"], ["", "search / remove at position", "O(n)"],
        ["Stack, Queue", "push, pop, enqueue", "O(1)"],
        ["Binary search tree", "insert / search", "O(log n) average, O(n) worst"],
        ["", "in-order / range", "O(n) / O(log n + k)"],
        ["Hash table", "insert / find", "O(1) average, O(n) worst"],
        ["Min-heap", "insert / extract", "O(log n)"],
        ["Bubble / selection / insertion sort", "sort", "O(n^2)"], ["Merge sort", "sort", "O(n log n)"],
        ["Linear search", "search", "O(n)"], ["Binary search", "search (sorted data)", "O(log n)"]]
    r.table(["Structure / algorithm", "Operation", "Complexity"], rows, align=["l", "l", "l"], name="Complexity")
    return r


# ------------------------------------------------------------------ 11. statistics of real data
def demo_stats(store, calc):
    r = Result("Statistics of My Data", "The structures that hold your real data", file_base="DSA_MyData")
    r.stats([("Years stored", store.year_count()), ("BST height", store.tree.height()),
             ("Hash buckets", store.index.table_size()), ("Load factor", num(store.index.load_factor(), 2))])
    r.kv([("Years stored (BST + hash table)", store.year_count()), ("BST height", store.tree.height()),
          ("Hash table buckets", store.index.table_size()),
          ("Hash table load factor", num(store.index.load_factor(), 2)),
          ("Hash table longest chain", store.index.longest_chain()),
          ("Hash table rehashes", store.index.rehashes()),
          ("Undo stack size", store.undo.size()),
          ("Custom CPI basket items (list)", store.basket.size()),
          ("Calculation history (list)", store.history.size())], title="Live structure statistics")
    return r


DEMOS = [
    ("dsa.array", "Dynamic Array", "Watch an array double its capacity when it is full.", demo_array),
    ("dsa.list", "Linked List", "Nodes, pointers and O(1) insertion at both ends.", demo_list),
    ("dsa.stack", "Stack", "Last in, first out - the Undo engine.", demo_stack),
    ("dsa.queue", "Queue", "First in, first out - CSV rows waiting to be checked.", demo_queue),
    ("dsa.bst", "Binary Search Tree", "Ordered years, search path, range query, chain vs balanced.", demo_bst),
    ("dsa.hash", "Hash Table", "Collisions, chains and rehashing.", demo_hash),
    ("dsa.heap", "Min-Heap and Top-K", "Heap array, sorted extraction and Top-K.", demo_heap),
    ("dsa.sort", "Sorting Comparison", "Bubble, selection, insertion and merge sort compared.", demo_sort),
    ("dsa.search", "Searching Comparison", "Linear search against binary search.", demo_search),
    ("dsa.complexity", "Time Complexities", "Big-O of every structure and algorithm used.", demo_complexity),
    ("dsa.stats", "Statistics of My Data", "Height, load factor and sizes of your own data.", demo_stats),
]


def run_demo(action_id, store, calc):
    for aid, _t, _d, fn in DEMOS:
        if aid == action_id:
            return fn(store, calc)
    raise KeyError(action_id)
