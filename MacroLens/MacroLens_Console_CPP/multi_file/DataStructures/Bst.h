#pragma once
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
