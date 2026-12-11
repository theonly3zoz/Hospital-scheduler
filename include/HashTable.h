#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "models.h"

class HashTable {
private:
    struct PatientNode {
        Patient data;
        PatientNode* next;
    };

    struct DoctorNode {
        Doctor data;
        DoctorNode* next;
    };

    PatientNode** patientBuckets;
    DoctorNode** doctorBuckets;
    int tableSize;

    int hash(int id) const;

public:
    HashTable(int size = 101);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insertPatient(const Patient& p);
    Patient* searchPatient(int id);
    bool removePatient(int id);

    bool insertDoctor(const Doctor& d);
    Doctor* searchDoctor(int id);
    bool removeDoctor(int id);

    void forEachPatient(void (*callback)(const Patient&, void*), void* userData) const;
    void forEachDoctor(void (*callback)(const Doctor&, void*), void* userData) const;
};

#endif