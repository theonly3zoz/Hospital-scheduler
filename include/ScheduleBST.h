#ifndef SCHEDULEBST_H
#define SCHEDULEBST_H

#include "models.h"

class ScheduleBST {
private:
    struct BSTNode {
        Appointment data;
        BSTNode* left;
        BSTNode* right;
    };

    BSTNode* root;

    static int compareKey(const Appointment& a, const Appointment& b);
    static int compareKey(int date, int timeSlot, int doctorId, const Appointment& b);
    void destroyTree(BSTNode* node);
    BSTNode* insertNode(BSTNode* node, const Appointment& a, bool& inserted);
    BSTNode* findMin(BSTNode* node) const;
    BSTNode* removeByKey(BSTNode* node, int date, int timeSlot, int doctorId, bool& removed);
    Appointment* searchById(BSTNode* node, int appointmentId) const;
    bool isSlotBooked(BSTNode* node, int doctorId, int date, int timeSlot) const;
    void printDoctorInOrder(BSTNode* node, int doctorId, bool& found) const;
    void forEachInOrder(BSTNode* node, void (*callback)(const Appointment&, void*), void* userData) const;

public:
    ScheduleBST();
    ~ScheduleBST();

    ScheduleBST(const ScheduleBST&) = delete;
    ScheduleBST& operator=(const ScheduleBST&) = delete;

    bool bookAppointment(const Appointment& a); // returns false on double-booking
    bool cancelAppointment(int appointmentId);
    Appointment* searchAppointment(int appointmentId);
    int suggestNextSlot(int doctorId, int date, int desiredTime);
    void printDoctorSchedule(int doctorId);     // in-order traversal
    void forEachAppointment(void (*callback)(const Appointment&, void*), void* userData) const;
};

#endif