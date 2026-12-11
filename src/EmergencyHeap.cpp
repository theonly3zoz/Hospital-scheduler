#include "EmergencyHeap.h"
#include <utility>

EmergencyHeap::EmergencyHeap(int initialCapacity)
    : capacity(initialCapacity > 0 ? initialCapacity : 16), size(0) {
    heap = new EmergencyCase[capacity];
}
EmergencyHeap::~EmergencyHeap() {
    delete[] heap;
}

bool EmergencyHeap::hasHigherPriority(const EmergencyCase& a, const EmergencyCase& b) const {
    if (a.severity != b.severity) {
        return a.severity < b.severity; // Lower severity value means higher priority
    }
    return a.arrivalOrder < b.arrivalOrder; // If severity is the same, use arrival order
}

void EmergencyHeap::resize() {
    capacity *= 2;
    EmergencyCase* newHeap = new EmergencyCase[capacity];
    for (int i = 0; i < size; ++i) {
        newHeap[i] = heap[i];
    }
    delete[] heap;
    heap = newHeap;
}

void EmergencyHeap::heapifyUp(int index) {
    while (index > 0) {
        int parentIndex = (index - 1) / 2;
        if (hasHigherPriority(heap[index], heap[parentIndex])) {
            std::swap(heap[index], heap[parentIndex]);
            index = parentIndex;
        } else {
            break;
        }
    }
}

void EmergencyHeap::heapifyDown(int index) {
    while (true) {
        int leftChild = 2 * index + 1;
        int rightChild = 2 * index + 2;
        int smallest = index;

        if (leftChild < size && hasHigherPriority(heap[leftChild], heap[smallest])) {
            smallest = leftChild;
        }
        if (rightChild < size && hasHigherPriority(heap[rightChild], heap[smallest])) {
            smallest = rightChild;
        }
        if (smallest != index) {
            std::swap(heap[index], heap[smallest]);
            index = smallest;
        } else {
            break;
        }
    }
}

void EmergencyHeap::insert(const EmergencyCase& c) {
    if (size == capacity) {
        resize();
    }
    heap[size] = c;
    heapifyUp(size);
    ++size;
}

bool EmergencyHeap::extractMin(EmergencyCase& outCase) {
    if (isEmpty()) {
        return false;
    }
    outCase = heap[0];
    heap[0] = heap[size - 1];
    --size;
    heapifyDown(0);
    return true;
}

bool EmergencyHeap::peekMin(EmergencyCase& outCase) const {
    if (isEmpty()) {
        return false;
    }
    outCase = heap[0];
    return true;
}

bool EmergencyHeap::isEmpty() const {
    return size == 0;
}