"""
structures.py - the hand-written data structures of MacroLens.

Every structure is written by hand (the same ones as the original C++ engine):
    DynamicArray, LinkedList, Stack, Queue, Bst (binary search tree), HashTable, MinHeap.
No built-in container is used as the structure itself:  a DynamicArray owns a fixed-size block that
it grows by hand, a LinkedList is made of nodes, and so on.  Python's own list/dict are only used
elsewhere in the program as ordinary helpers (for example to build a table for the screen).
"""


# ------------------------------------------------------------------------------------ dynamic array
class DynamicArray:
    """A resizable array. When it is full a bigger block (double size) is created and the items copied."""

    def __init__(self):
        self._capacity = 4
        self._count = 0
        self._resizes = 0
        self._data = [None] * self._capacity

    def _grow(self):
        bigger = [None] * (self._capacity * 2)
        for i in range(self._count):
            bigger[i] = self._data[i]
        self._data = bigger
        self._capacity *= 2
        self._resizes += 1

    def push_back(self, value):
        """Add at the end. O(1) amortized."""
        if self._count == self._capacity:
            self._grow()
        self._data[self._count] = value
        self._count += 1

    def insert_at(self, index, value):
        """Insert at a position. O(n): the items to the right move one place."""
        if index < 0 or index > self._count:
            return
        if self._count == self._capacity:
            self._grow()
        i = self._count
        while i > index:
            self._data[i] = self._data[i - 1]
            i -= 1
        self._data[index] = value
        self._count += 1

    def remove_at(self, index):
        """Remove at a position. O(n): the items to the right move one place left."""
        if index < 0 or index >= self._count:
            return
        for i in range(index, self._count - 1):
            self._data[i] = self._data[i + 1]
        self._data[self._count - 1] = None
        self._count -= 1

    def __getitem__(self, index):
        if index < 0:
            index += self._count
        if index < 0 or index >= self._count:
            raise IndexError("DynamicArray index out of range")
        return self._data[index]

    def __setitem__(self, index, value):
        if index < 0:
            index += self._count
        if index < 0 or index >= self._count:
            raise IndexError("DynamicArray index out of range")
        self._data[index] = value

    def __len__(self):
        return self._count

    def __iter__(self):
        for i in range(self._count):
            yield self._data[i]

    def size(self):
        return self._count

    def is_empty(self):
        return self._count == 0

    def capacity(self):
        return self._capacity

    def resizes(self):
        return self._resizes

    def clear(self):
        self._count = 0

    def to_list(self):
        """A plain Python list copy (for printing / building tables)."""
        return [self._data[i] for i in range(self._count)]

    @staticmethod
    def from_list(items):
        a = DynamicArray()
        for x in items:
            a.push_back(x)
        return a


# ------------------------------------------------------------------------------------ linked list
class ListNode:
    __slots__ = ("data", "next")

    def __init__(self, data):
        self.data = data
        self.next = None


class LinkedList:
    """A singly linked list with a tail pointer (insert at either end is O(1))."""

    def __init__(self):
        self._head = None
        self._tail = None
        self._count = 0

    def insert_front(self, value):
        n = ListNode(value)
        n.next = self._head
        self._head = n
        if self._tail is None:
            self._tail = n
        self._count += 1

    def insert_back(self, value):
        n = ListNode(value)
        if self._tail is None:
            self._head = n
            self._tail = n
        else:
            self._tail.next = n
            self._tail = n
        self._count += 1

    def remove_at(self, index):
        """Remove the node at a position (0 = first). O(n)."""
        if index < 0 or index >= self._count:
            return False
        if index == 0:
            self._head = self._head.next
            if self._head is None:
                self._tail = None
        else:
            before = self._head
            for _ in range(index - 1):
                before = before.next
            gone = before.next
            before.next = gone.next
            if gone is self._tail:
                self._tail = before
        self._count -= 1
        return True

    def get(self, index):
        """The data at a position. O(n)."""
        if index < 0 or index >= self._count:
            raise IndexError("LinkedList index out of range")
        cur = self._head
        for _ in range(index):
            cur = cur.next
        return cur.data

    def first(self):
        return self._head

    def __iter__(self):
        cur = self._head
        while cur is not None:
            yield cur.data
            cur = cur.next

    def __len__(self):
        return self._count

    def size(self):
        return self._count

    def is_empty(self):
        return self._count == 0

    def clear(self):
        self._head = None
        self._tail = None
        self._count = 0

    def to_list(self):
        return [x for x in self]


# ------------------------------------------------------------------------------------ stack
class Stack:
    """LIFO stack made of linked nodes. Used for Undo."""

    def __init__(self):
        self._top = None
        self._count = 0

    def push(self, value):
        n = ListNode(value)
        n.next = self._top
        self._top = n
        self._count += 1

    def pop(self):
        """Remove and return the top item, or None when the stack is empty."""
        if self._top is None:
            return None
        n = self._top
        self._top = n.next
        self._count -= 1
        return n.data

    def peek(self):
        return None if self._top is None else self._top.data

    def is_empty(self):
        return self._top is None

    def size(self):
        return self._count

    def __len__(self):
        return self._count

    def clear(self):
        self._top = None
        self._count = 0


# ------------------------------------------------------------------------------------ queue
class Queue:
    """FIFO queue made of linked nodes. Used for CSV rows waiting to be validated."""

    def __init__(self):
        self._front = None
        self._back = None
        self._count = 0

    def enqueue(self, value):
        n = ListNode(value)
        if self._back is None:
            self._front = n
            self._back = n
        else:
            self._back.next = n
            self._back = n
        self._count += 1

    def dequeue(self):
        """Remove and return the front item, or None when the queue is empty."""
        if self._front is None:
            return None
        n = self._front
        self._front = n.next
        if self._front is None:
            self._back = None
        self._count -= 1
        return n.data

    def peek_front(self):
        return None if self._front is None else self._front.data

    def is_empty(self):
        return self._front is None

    def size(self):
        return self._count

    def __len__(self):
        return self._count

    def clear(self):
        self._front = None
        self._back = None
        self._count = 0


# ------------------------------------------------------------------------------------ binary search tree
class _BstNode:
    __slots__ = ("key", "value", "left", "right")

    def __init__(self, key, value):
        self.key = key
        self.value = value
        self.left = None
        self.right = None


class Bst:
    """Binary search tree. The key is an int (the year): left = smaller year, right = bigger year."""

    def __init__(self):
        self._root = None
        self._count = 0

    # ---- insert (iterative, so a long chain can never overflow the recursion limit)
    def insert(self, key, value):
        """Add a key. Returns False (and changes nothing) if the year already exists. Average O(log n)."""
        if self._root is None:
            self._root = _BstNode(key, value)
            self._count += 1
            return True
        cur = self._root
        while True:
            if key < cur.key:
                if cur.left is None:
                    cur.left = _BstNode(key, value)
                    break
                cur = cur.left
            elif key > cur.key:
                if cur.right is None:
                    cur.right = _BstNode(key, value)
                    break
                cur = cur.right
            else:
                return False
        self._count += 1
        return True

    def find(self, key):
        """The stored value, or None."""
        cur = self._root
        while cur is not None:
            if key == cur.key:
                return cur.value
            cur = cur.left if key < cur.key else cur.right
        return None

    def find_with_path(self, key):
        """(value or None, [keys visited]) - shows the search path in the DSA Lab."""
        path = []
        cur = self._root
        while cur is not None:
            path.append(cur.key)
            if key == cur.key:
                return cur.value, path
            cur = cur.left if key < cur.key else cur.right
        return None, path

    def remove(self, key):
        """Remove a key (3 cases: leaf, one child, two children). Returns the removed value or None."""
        parent = None
        cur = self._root
        while cur is not None and cur.key != key:
            parent = cur
            cur = cur.left if key < cur.key else cur.right
        if cur is None:
            return None
        removed = cur.value
        if cur.left is not None and cur.right is not None:
            # two children: copy the smallest node of the right subtree here, then remove that node
            p = cur
            s = cur.right
            while s.left is not None:
                p = s
                s = s.left
            cur.key = s.key
            cur.value = s.value
            parent = p
            cur = s
        child = cur.left if cur.left is not None else cur.right
        if parent is None:
            self._root = child
        elif parent.left is cur:
            parent.left = child
        else:
            parent.right = child
        self._count -= 1
        return removed

    def inorder(self):
        """All keys in ascending order, as a DynamicArray (iterative in-order walk)."""
        out = DynamicArray()
        stack = Stack()
        cur = self._root
        while cur is not None or not stack.is_empty():
            while cur is not None:
                stack.push(cur)
                cur = cur.left
            cur = stack.pop()
            out.push_back(cur.key)
            cur = cur.right
        return out

    def range_query(self, lo, hi):
        """All keys from lo to hi (inclusive), ascending. Skips subtrees outside the range."""
        out = DynamicArray()
        stack = Stack()
        cur = self._root
        while cur is not None or not stack.is_empty():
            while cur is not None:
                stack.push(cur)
                # the left subtree only holds smaller years: skip it when this year is already <= lo
                cur = cur.left if lo < cur.key else None
            cur = stack.pop()
            if lo <= cur.key <= hi:
                out.push_back(cur.key)
            # the right subtree only holds bigger years: skip it when this year is already >= hi
            cur = cur.right if cur.key < hi else None
        return out

    def height(self):
        """Number of levels (0 for an empty tree). Level-by-level walk with a queue."""
        if self._root is None:
            return 0
        q = Queue()
        q.enqueue(self._root)
        levels = 0
        while not q.is_empty():
            for _ in range(q.size()):
                n = q.dequeue()
                if n.left is not None:
                    q.enqueue(n.left)
                if n.right is not None:
                    q.enqueue(n.right)
            levels += 1
        return levels

    def size(self):
        return self._count

    def __len__(self):
        return self._count


# ------------------------------------------------------------------------------------ hash table
class _HashNode:
    __slots__ = ("key", "value", "next")

    def __init__(self, key, value):
        self.key = key
        self.value = value
        self.next = None


class HashTable:
    """Hash table with separate chaining. hash = key % tableSize. Rehashes when the load passes 0.75."""

    def __init__(self):
        self._size = 11
        self._count = 0
        self._rehashes = 0
        self._buckets = [None] * self._size

    @staticmethod
    def _hash(key, size):
        return key % size            # Python's % is never negative for a positive size

    @staticmethod
    def _is_prime(n):
        if n < 2:
            return False
        i = 2
        while i * i <= n:
            if n % i == 0:
                return False
            i += 1
        return True

    def _next_prime(self, n):
        while not self._is_prime(n):
            n += 1
        return n

    def _rehash(self):
        new_size = self._next_prime(self._size * 2)
        new_buckets = [None] * new_size
        for i in range(self._size):
            cur = self._buckets[i]
            while cur is not None:
                nxt = cur.next
                h = self._hash(cur.key, new_size)
                cur.next = new_buckets[h]
                new_buckets[h] = cur
                cur = nxt
        self._buckets = new_buckets
        self._size = new_size
        self._rehashes += 1

    def insert(self, key, value):
        """Insert, or replace the value if the key exists. Average O(1)."""
        h = self._hash(key, self._size)
        p = self._buckets[h]
        while p is not None:
            if p.key == key:
                p.value = value
                return
            p = p.next
        n = _HashNode(key, value)
        n.next = self._buckets[h]
        self._buckets[h] = n
        self._count += 1
        if self._count / self._size > 0.75:
            self._rehash()

    def find(self, key):
        """The value, or None. Average O(1)."""
        p = self._buckets[self._hash(key, self._size)]
        while p is not None:
            if p.key == key:
                return p.value
            p = p.next
        return None

    def contains(self, key):
        p = self._buckets[self._hash(key, self._size)]
        while p is not None:
            if p.key == key:
                return True
            p = p.next
        return False

    def remove(self, key):
        h = self._hash(key, self._size)
        before = None
        p = self._buckets[h]
        while p is not None:
            if p.key == key:
                if before is None:
                    self._buckets[h] = p.next
                else:
                    before.next = p.next
                self._count -= 1
                return True
            before = p
            p = p.next
        return False

    # ---- statistics for the DSA Lab
    def table_size(self):
        return self._size

    def count(self):
        return self._count

    def rehashes(self):
        return self._rehashes

    def load_factor(self):
        return self._count / self._size

    def chain_length(self, bucket):
        n = 0
        p = self._buckets[bucket]
        while p is not None:
            n += 1
            p = p.next
        return n

    def longest_chain(self):
        longest = 0
        for i in range(self._size):
            n = self.chain_length(i)
            if n > longest:
                longest = n
        return longest

    def keys_in_bucket(self, bucket):
        out = []
        p = self._buckets[bucket]
        while p is not None:
            out.append(p.key)
            p = p.next
        return out

    def bucket_of(self, key):
        return self._hash(key, self._size)


# ------------------------------------------------------------------------------------ min-heap
class MinHeap:
    """Binary min-heap stored in an array. 'before(a, b)' is True when a must come before b."""

    def __init__(self, before):
        self._items = DynamicArray()
        self._before = before
        self.comparisons = 0

    def _swap(self, a, b):
        t = self._items[a]
        self._items[a] = self._items[b]
        self._items[b] = t

    def _sift_up(self, i):
        while i > 0:
            parent = (i - 1) // 2
            self.comparisons += 1
            if self._before(self._items[i], self._items[parent]):
                self._swap(i, parent)
                i = parent
            else:
                break

    def _sift_down(self, i):
        n = self._items.size()
        while True:
            left = 2 * i + 1
            right = 2 * i + 2
            smallest = i
            if left < n:
                self.comparisons += 1
                if self._before(self._items[left], self._items[smallest]):
                    smallest = left
            if right < n:
                self.comparisons += 1
                if self._before(self._items[right], self._items[smallest]):
                    smallest = right
            if smallest == i:
                break
            self._swap(i, smallest)
            i = smallest

    def insert(self, value):
        """O(log n)."""
        self._items.push_back(value)
        self._sift_up(self._items.size() - 1)

    def extract_min(self):
        """Remove and return the first item, or None when empty. O(log n)."""
        if self._items.is_empty():
            return None
        top = self._items[0]
        last = self._items[self._items.size() - 1]
        self._items.remove_at(self._items.size() - 1)
        if not self._items.is_empty():
            self._items[0] = last
            self._sift_down(0)
        return top

    def peek(self):
        return None if self._items.is_empty() else self._items[0]

    def size(self):
        return self._items.size()

    def is_empty(self):
        return self._items.is_empty()

    def item_at(self, i):
        return self._items[i]
