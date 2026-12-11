#include "HashTable.h"

HashTable::HashTable(int size) : patientBuckets(nullptr), doctorBuckets(nullptr), tableSize(size > 0 ? size : 101) {
    patientBuckets = new PatientNode*[tableSize];
    doctorBuckets = new DoctorNode*[tableSize];
    for (int i = 0; i < tableSize; ++i) {
        patientBuckets[i] = nullptr;
        doctorBuckets[i] = nullptr;
    }
}

HashTable::~HashTable() {
    if (patientBuckets != nullptr) {
        for (int i = 0; i < tableSize; ++i) {
            PatientNode* curr = patientBuckets[i];
            while (curr != nullptr) {
                PatientNode* next = curr->next;
                delete curr;
                curr = next;
            }
        }
        delete[] patientBuckets;
        patientBuckets = nullptr;
    }

    if (doctorBuckets != nullptr) {
        for (int i = 0; i < tableSize; ++i) {
            DoctorNode* curr = doctorBuckets[i];
            while (curr != nullptr) {
                DoctorNode* next = curr->next;
                delete curr;
                curr = next;
            }
        }
        delete[] doctorBuckets;
        doctorBuckets = nullptr;
    }
}

int HashTable::hash(int id) const {
    if (tableSize <= 0) {
        return 0;
    }
    return ((id % tableSize) + tableSize) % tableSize;
}

bool HashTable::insertPatient(const Patient& p) {
    int idx = hash(p.id);
    PatientNode* curr = patientBuckets[idx];
    while (curr != nullptr) {
        if (curr->data.id == p.id) {
            return false; // Duplicate ID rejected
        }
        curr = curr->next;
    }

    PatientNode* newNode = new PatientNode{p, patientBuckets[idx]};
    patientBuckets[idx] = newNode;
    return true;
}

Patient* HashTable::searchPatient(int id) {
    int idx = hash(id);
    PatientNode* curr = patientBuckets[idx];
    while (curr != nullptr) {
        if (curr->data.id == id) {
            return &curr->data;
        }
        curr = curr->next;
    }
    return nullptr;
}

bool HashTable::removePatient(int id) {
    int idx = hash(id);
    PatientNode* curr = patientBuckets[idx];
    PatientNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->data.id == id) {
            if (prev == nullptr) {
                patientBuckets[idx] = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool HashTable::insertDoctor(const Doctor& d) {
    int idx = hash(d.id);
    DoctorNode* curr = doctorBuckets[idx];
    while (curr != nullptr) {
        if (curr->data.id == d.id) {
            return false; // Duplicate ID rejected
        }
        curr = curr->next;
    }

    DoctorNode* newNode = new DoctorNode{d, doctorBuckets[idx]};
    doctorBuckets[idx] = newNode;
    return true;
}

Doctor* HashTable::searchDoctor(int id) {
    int idx = hash(id);
    DoctorNode* curr = doctorBuckets[idx];
    while (curr != nullptr) {
        if (curr->data.id == id) {
            return &curr->data;
        }
        curr = curr->next;
    }
    return nullptr;
}

bool HashTable::removeDoctor(int id) {
    int idx = hash(id);
    DoctorNode* curr = doctorBuckets[idx];
    DoctorNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->data.id == id) {
            if (prev == nullptr) {
                doctorBuckets[idx] = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void HashTable::forEachPatient(void (*callback)(const Patient&, void*), void* userData) const {
    if (callback == nullptr || patientBuckets == nullptr) {
        return;
    }
    for (int i = 0; i < tableSize; ++i) {
        PatientNode* curr = patientBuckets[i];
        while (curr != nullptr) {
            callback(curr->data, userData);
            curr = curr->next;
        }
    }
}

void HashTable::forEachDoctor(void (*callback)(const Doctor&, void*), void* userData) const {
    if (callback == nullptr || doctorBuckets == nullptr) {
        return;
    }
    for (int i = 0; i < tableSize; ++i) {
        DoctorNode* curr = doctorBuckets[i];
        while (curr != nullptr) {
            callback(curr->data, userData);
            curr = curr->next;
        }
    }
}
