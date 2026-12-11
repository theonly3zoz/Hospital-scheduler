#ifndef EMERGENCYHEAP_H
#define EMERGENCYHEAP_H

#include "models.h"

class EmergencyHeap {
private:
  EmergencyCase* heap;
    int capacity;
    int size;

    void resize();
    bool hasHigherPriority(const EmergencyCase& a, const EmergencyCase& b) const;
    void heapifyUp(int index);
    void heapifyDown(int index);

public:
    EmergencyHeap(int initialCapacity = 16);
    ~EmergencyHeap();

    EmergencyHeap(const EmergencyHeap&) = delete;
    EmergencyHeap& operator=(const EmergencyHeap&) = delete;

    void insert(const EmergencyCase& c);
    bool extractMin(EmergencyCase& outCase);
    bool peekMin(EmergencyCase& outCase) const;
    bool isEmpty() const;
};

#endif