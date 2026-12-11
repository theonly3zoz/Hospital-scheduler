#ifndef HOSPITALSYSTEM_H
#define HOSPITALSYSTEM_H

#include "models.h"
#include "HashTable.h"
#include "ScheduleBST.h"
#include "EmergencyHeap.h"
#include "WalkInQueue.h"
#include "UndoStack.h"
#include "FileManager.h"

class HospitalSystem {
private:
    HashTable records;
    ScheduleBST schedule;
    EmergencyHeap emergencyQueue;
    WalkInQueue walkIns;
    UndoStack history;
    FileManager fileManager;

    int nextAppointmentId = 1;
    int nextArrivalOrder = 1;
    std::string dataDir = "data";

public:
    HospitalSystem();
    ~HospitalSystem();

    HospitalSystem(const HospitalSystem&) = delete;
    HospitalSystem& operator=(const HospitalSystem&) = delete;

    void setDataDirectory(const std::string& dir);

    void loadAllData();
    void saveAllData();

    bool registerPatient(const Patient& p);
    bool registerDoctor(const Doctor& d);
    bool bookAppointment(int patientId, int doctorId, int date, int timeSlot);
    bool bookAppointment(int patientId, int doctorId, int date, int timeSlot,
                         int& outAppointmentId, std::string& outError);
    bool cancelAppointment(int appointmentId);
    bool addEmergencyCase(int patientId, int severity, const std::string& complaint);
    bool addWalkIn(int patientId);
    bool callNextPatient(bool& wasEmergency, EmergencyCase& outEmergency, int& outWalkInPatientId);
    void callNextPatient(); // EmergencyHeap first; if empty, WalkInQueue
    bool undoLastAction();

    Patient* findPatient(int id);
    Doctor* findDoctor(int id);
    Appointment* findAppointment(int appointmentId);
    int suggestNextSlot(int doctorId, int date, int desiredTime);
    void printDoctorSchedule(int doctorId);

    void listPatients(void (*callback)(const Patient&, void*), void* userData) const;
    void listDoctors(void (*callback)(const Doctor&, void*), void* userData) const;
    void listAppointments(void (*callback)(const Appointment&, void*), void* userData) const;

    bool peekNextEmergency(EmergencyCase& outCase) const;
    bool peekNextWalkIn(int& outPatientId) const;
    bool hasUndoAction() const;
};

#endif

//member 4 task