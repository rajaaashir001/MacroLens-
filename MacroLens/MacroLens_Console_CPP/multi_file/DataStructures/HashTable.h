#pragma once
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
