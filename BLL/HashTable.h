#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include "Vector.h"

template <typename K, typename V>
class HashNode {
public:
    K key;
    V value;
    HashNode<K, V>* next;

    HashNode(const K& k, const V& v)
        : key(k), value(v), next(nullptr) {}
};

template <typename K, typename V>
class HashTable {
private:
    HashNode<K, V>** buckets;
    int tableSize;
    int count;

    int computeHash(int key) const {
        int h = key % tableSize;
        return (h < 0) ? (h + tableSize) : h;
    }

    int computeHash(const std::string& key) const {
        unsigned long long h = 0;
        for (size_t i = 0; i < key.length(); i++) {
            h = h * 31 + static_cast<unsigned char>(key[i]);
        }
        return static_cast<int>(h % static_cast<unsigned long long>(tableSize));
    }

public:
    HashTable(int size = 101) : tableSize(size > 0 ? size : 101), count(0) {
        buckets = new HashNode<K, V>*[tableSize];
        for (int i = 0; i < tableSize; i++) {
            buckets[i] = nullptr;
        }
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void clear() {
        for (int i = 0; i < tableSize; i++) {
            HashNode<K, V>* curr = buckets[i];
            while (curr != nullptr) {
                HashNode<K, V>* nextNode = curr->next;
                delete curr;
                curr = nextNode;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    void insertOrUpdate(const K& key, const V& value) {
        int idx = computeHash(key);
        HashNode<K, V>* curr = buckets[idx];
        while (curr != nullptr) {
            if (curr->key == key) {
                curr->value = value;
                return;
            }
            curr = curr->next;
        }
        HashNode<K, V>* newNode = new HashNode<K, V>(key, value);
        newNode->next = buckets[idx];
        buckets[idx] = newNode;
        count++;
    }

    V* search(const K& key) {
        int idx = computeHash(key);
        HashNode<K, V>* curr = buckets[idx];
        while (curr != nullptr) {
            if (curr->key == key) {
                return &(curr->value);
            }
            curr = curr->next;
        }
        return nullptr;
    }

    bool contains(const K& key) const {
        int idx = computeHash(key);
        HashNode<K, V>* curr = buckets[idx];
        while (curr != nullptr) {
            if (curr->key == key) return true;
            curr = curr->next;
        }
        return false;
    }

    void getAllValues(Vector<V>& out) const {
        for (int i = 0; i < tableSize; i++) {
            HashNode<K, V>* curr = buckets[i];
            while (curr != nullptr) {
                out.push_back(curr->value);
                curr = curr->next;
            }
        }
    }

    int size() const { return count; }
};

#endif