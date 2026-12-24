#ifndef AVLTREE_H
#define AVLTREE_H

#include "Vector.h"

template <typename K, typename V>
class AVLNode {
public:
    K key;
    V value;
    int height;
    AVLNode<K, V>* left;
    AVLNode<K, V>* right;

    AVLNode(const K& k, const V& v)
        : key(k), value(v), height(1), left(nullptr), right(nullptr) {}
};

template <typename K, typename V>
class AVLTree {
private:
    AVLNode<K, V>* root;

    int maxInt(int a, int b) const {
        return (a > b) ? a : b;
    }

    int getHeight(AVLNode<K, V>* node) const {
        return (node != nullptr) ? node->height : 0;
    }

    int getBalance(AVLNode<K, V>* node) const {
        if (node == nullptr) return 0;
        return getHeight(node->left) - getHeight(node->right);
    }

    AVLNode<K, V>* rotateRight(AVLNode<K, V>* y) {
        AVLNode<K, V>* x = y->left;
        AVLNode<K, V>* t2 = x->right;

        x->right = y;
        y->left = t2;

        y->height = 1 + maxInt(getHeight(y->left), getHeight(y->right));
        x->height = 1 + maxInt(getHeight(x->left), getHeight(x->right));

        return x;
    }

    AVLNode<K, V>* rotateLeft(AVLNode<K, V>* x) {
        AVLNode<K, V>* y = x->right;
        AVLNode<K, V>* t2 = y->left;

        y->left = x;
        x->right = t2;

        x->height = 1 + maxInt(getHeight(x->left), getHeight(x->right));
        y->height = 1 + maxInt(getHeight(y->left), getHeight(y->right));

        return y;
    }

    AVLNode<K, V>* insertNode(AVLNode<K, V>* node, const K& key, const V& value) {
        if (node == nullptr) {
            return new AVLNode<K, V>(key, value);
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, value);
        } else if (key > node->key) {
            node->right = insertNode(node->right, key, value);
        } else {
            node->value = value;
            return node;
        }

        node->height = 1 + maxInt(getHeight(node->left), getHeight(node->right));
        int balance = getBalance(node);

        if (balance > 1 && key < node->left->key) {
            return rotateRight(node);
        }
        if (balance < -1 && key > node->right->key) {
            return rotateLeft(node);
        }
        if (balance > 1 && key > node->left->key) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balance < -1 && key < node->right->key) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    AVLNode<K, V>* searchNode(AVLNode<K, V>* node, const K& key) const {
        if (node == nullptr || node->key == key) {
            return node;
        }
        if (key < node->key) {
            return searchNode(node->left, key);
        }
        return searchNode(node->right, key);
    }

    void inorderTraverse(AVLNode<K, V>* node, Vector<V>& out) const {
        if (node == nullptr) return;
        inorderTraverse(node->left, out);
        out.push_back(node->value);
        inorderTraverse(node->right, out);
    }

    void reverseInorderTraverse(AVLNode<K, V>* node, Vector<V>& out) const {
        if (node == nullptr) return;
        reverseInorderTraverse(node->right, out);
        out.push_back(node->value);
        reverseInorderTraverse(node->left, out);
    }

    void destroyTree(AVLNode<K, V>* node) {
        if (node == nullptr) return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }

public:
    AVLTree() : root(nullptr) {}

    ~AVLTree() {
        destroyTree(root);
    }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    void clear() {
        destroyTree(root);
        root = nullptr;
    }

    void insertOrUpdate(const K& key, const V& value) {
        root = insertNode(root, key, value);
    }

    V* search(const K& key) {
        AVLNode<K, V>* found = searchNode(root, key);
        return (found != nullptr) ? &(found->value) : nullptr;
    }

    void inorder(Vector<V>& out) const {
        inorderTraverse(root, out);
    }

    void reverseInorder(Vector<V>& out) const {
        reverseInorderTraverse(root, out);
    }
};

#endif