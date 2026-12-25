#ifndef MAXHEAP_H
#define MAXHEAP_H

#include "Vector.h"

template <typename T>
class MaxHeap {
private:
    Vector<T> data;
    int heapSize;
    bool (*comp)(const T&, const T&);

    void swapItems(T& a, T& b) {
        T temp = a;
        a = b;
        b = temp;
    }

    void heapifyDown(int idx) {
        while (true) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int largest = idx;

            if (left < heapSize && comp(data[left], data[largest])) {
                largest = left;
            }
            if (right < heapSize && comp(data[right], data[largest])) {
                largest = right;
            }
            if (largest != idx) {
                swapItems(data[idx], data[largest]);
                idx = largest;
            } else {
                break;
            }
        }
    }

    void heapifyUp(int idx) {
        while (idx > 0) {
            int parent = (idx - 1) / 2;
            if (comp(data[idx], data[parent])) {
                swapItems(data[idx], data[parent]);
                idx = parent;
            } else {
                break;
            }
        }
    }

public:
    MaxHeap(bool (*comparator)(const T&, const T&))
        : heapSize(0), comp(comparator) {}

    void buildHeap(const Vector<T>& arr) {
        data = arr;
        heapSize = data.size();
        for (int i = heapSize / 2 - 1; i >= 0; i--) {
            heapifyDown(i);
        }
    }

    void push(const T& val) {
        if (heapSize < data.size()) {
            data[heapSize] = val;
        } else {
            data.push_back(val);
        }
        heapifyUp(heapSize);
        heapSize++;
    }

    T extractMax() {
        T maxVal = data[0];
        heapSize--;
        if (heapSize > 0) {
            data[0] = data[heapSize];
            heapifyDown(0);
        }
        return maxVal;
    }

    const T& peek() const {
        return data[0];
    }

    bool isEmpty() const {
        return heapSize == 0;
    }

    int size() const {
        return heapSize;
    }

    void clear() {
        data.clear();
        heapSize = 0;
    }
};

#endif