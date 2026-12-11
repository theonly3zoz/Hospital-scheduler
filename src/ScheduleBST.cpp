#include "ScheduleBST.h"
#include <iostream>

ScheduleBST::ScheduleBST() : root(nullptr) {}

ScheduleBST::~ScheduleBST() {
    destroyTree(root);
    root = nullptr;
}

int ScheduleBST::compareKey(const Appointment& a, const Appointment& b) {
    return compareKey(a.date, a.timeSlot, a.doctorId, b);
}

int ScheduleBST::compareKey(int date, int timeSlot, int doctorId, const Appointment& b) {
    if (date != b.date) {
        return (date < b.date) ? -1 : 1;
    }
    if (timeSlot != b.timeSlot) {
        return (timeSlot < b.timeSlot) ? -1 : 1;
    }
    if (doctorId != b.doctorId) {
        return (doctorId < b.doctorId) ? -1 : 1;
    }
    return 0;
}

void ScheduleBST::destroyTree(BSTNode* node) {
    if (node == nullptr) {
        return;
    }
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

ScheduleBST::BSTNode* ScheduleBST::insertNode(BSTNode* node, const Appointment& a, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        return new BSTNode{a, nullptr, nullptr};
    }

    int cmp = compareKey(a, node->data);
    if (cmp < 0) {
        node->left = insertNode(node->left, a, inserted);
    } else if (cmp > 0) {
        node->right = insertNode(node->right, a, inserted);
    } else {
        inserted = false; // Duplicate (doctorId, date, timeSlot) slot
    }
    return node;
}

ScheduleBST::BSTNode* ScheduleBST::findMin(BSTNode* node) const {
    if (node == nullptr) {
        return nullptr;
    }
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

ScheduleBST::BSTNode* ScheduleBST::removeByKey(BSTNode* node, int date, int timeSlot, int doctorId, bool& removed) {
    if (node == nullptr) {
        removed = false;
        return nullptr;
    }

    int cmp = compareKey(date, timeSlot, doctorId, node->data);
    if (cmp < 0) {
        node->left = removeByKey(node->left, date, timeSlot, doctorId, removed);
    } else if (cmp > 0) {
        node->right = removeByKey(node->right, date, timeSlot, doctorId, removed);
    } else {
        removed = true;
        if (node->left == nullptr && node->right == nullptr) {
            delete node;
            return nullptr;
        }
        if (node->left == nullptr) {
            BSTNode* temp = node->right;
            delete node;
            return temp;
        }
        if (node->right == nullptr) {
            BSTNode* temp = node->left;
            delete node;
            return temp;
        }

        BSTNode* successor = findMin(node->right);
        node->data = successor->data;
        bool succRemoved = false;
        // Delete successor by its composite key (not appointmentId) to preserve uniqueness
        node->right = removeByKey(node->right, successor->data.date, successor->data.timeSlot, successor->data.doctorId, succRemoved);
    }
    return node;
}

Appointment* ScheduleBST::searchById(BSTNode* node, int appointmentId) const {
    if (node == nullptr) {
        return nullptr;
    }
    if (node->data.appointmentId == appointmentId) {
        return &node->data;
    }
    Appointment* foundLeft = searchById(node->left, appointmentId);
    if (foundLeft != nullptr) {
        return foundLeft;
    }
    return searchById(node->right, appointmentId);
}

bool ScheduleBST::isSlotBooked(BSTNode* node, int doctorId, int date, int timeSlot) const {
    while (node != nullptr) {
        int cmp = compareKey(date, timeSlot, doctorId, node->data);
        if (cmp == 0) {
            return true;
        }
        node = (cmp < 0) ? node->left : node->right;
    }
    return false;
}

void ScheduleBST::printDoctorInOrder(BSTNode* node, int doctorId, bool& found) const {
    if (node == nullptr) {
        return;
    }
    printDoctorInOrder(node->left, doctorId, found);
    if (node->data.doctorId == doctorId) {
        found = true;
        std::cout << "Appointment #" << node->data.appointmentId
                  << " | Date: " << node->data.date
                  << " | Time: " << node->data.timeSlot
                  << " | Patient: " << node->data.patientId
                  << " | Status: " << statusToString(node->data.status) << '\n';
    }
    printDoctorInOrder(node->right, doctorId, found);
}

bool ScheduleBST::bookAppointment(const Appointment& a) {
    if (searchById(root, a.appointmentId) != nullptr) {
        return false; // Reject duplicate appointmentId
    }
    bool inserted = false;
    root = insertNode(root, a, inserted);
    return inserted;
}

bool ScheduleBST::cancelAppointment(int appointmentId) {
    Appointment* target = searchById(root, appointmentId);
    if (target == nullptr) {
        return false;
    }
    int date = target->date;
    int timeSlot = target->timeSlot;
    int doctorId = target->doctorId;
    bool removed = false;
    root = removeByKey(root, date, timeSlot, doctorId, removed);
    return removed;
}

Appointment* ScheduleBST::searchAppointment(int appointmentId) {
    return searchById(root, appointmentId);
}

int ScheduleBST::suggestNextSlot(int doctorId, int date, int desiredTime) {
    if (desiredTime < 0 || desiredTime > 2330) {
        return -1;
    }
    int hours = desiredTime / 100;
    int mins = desiredTime % 100;
    if (hours > 23 || mins >= 60) {
        return -1;
    }

    if (mins != 0 && mins != 30) {
        if (mins < 30) {
            mins = 30;
        } else {
            mins = 0;
            hours += 1;
        }
    }

    int slot = hours * 100 + mins;
    if (slot > 2330) {
        return -1;
    }

    while (slot <= 2330) {
        if (!isSlotBooked(root, doctorId, date, slot)) {
            return slot;
        }
        if (slot % 100 == 0) {
            slot += 30;
        } else {
            slot = (slot / 100 + 1) * 100;
        }
    }
    return -1;
}

void ScheduleBST::printDoctorSchedule(int doctorId) {
    bool found = false;
    printDoctorInOrder(root, doctorId, found);
    if (!found) {
        std::cout << "No appointments scheduled for Doctor #" << doctorId << ".\n";
    }
}

void ScheduleBST::forEachInOrder(BSTNode* node, void (*callback)(const Appointment&, void*), void* userData) const {
    if (node == nullptr) {
        return;
    }
    forEachInOrder(node->left, callback, userData);
    callback(node->data, userData);
    forEachInOrder(node->right, callback, userData);
}

void ScheduleBST::forEachAppointment(void (*callback)(const Appointment&, void*), void* userData) const {
    if (callback == nullptr) {
        return;
    }
    forEachInOrder(root, callback, userData);
}
