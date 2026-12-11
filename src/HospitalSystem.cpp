#include "HospitalSystem.h"
#include <iostream>

namespace {

void trackMaxAppointmentId(const Appointment& a, void* userData) {
    int* maxId = static_cast<int*>(userData);
    if (a.appointmentId > *maxId) {
        *maxId = a.appointmentId;
    }
}

} // namespace

HospitalSystem::HospitalSystem() = default;

HospitalSystem::~HospitalSystem() = default;

void HospitalSystem::setDataDirectory(const std::string& dir) {
    if (!dir.empty()) {
        dataDir = dir;
    }
}

void HospitalSystem::loadAllData() {
    fileManager.loadPatients(dataDir + "/patients.csv", records);
    fileManager.loadDoctors(dataDir + "/doctors.csv", records);
    fileManager.loadAppointments(dataDir + "/appointments.csv", schedule);

    int maxLoadedId = 0;
    schedule.forEachAppointment(trackMaxAppointmentId, &maxLoadedId);
    nextAppointmentId = (maxLoadedId > 0) ? (maxLoadedId + 1) : 1;
}

void HospitalSystem::saveAllData() {
    fileManager.savePatients(dataDir + "/patients.csv", records);
    fileManager.saveDoctors(dataDir + "/doctors.csv", records);
    fileManager.saveAppointments(dataDir + "/appointments.csv", schedule);
}

bool HospitalSystem::registerPatient(const Patient& p) {
    return records.insertPatient(p);
}

bool HospitalSystem::registerDoctor(const Doctor& d) {
    return records.insertDoctor(d);
}

bool HospitalSystem::bookAppointment(int patientId, int doctorId, int date, int timeSlot) {
    int unusedId = 0;
    std::string unusedError;
    return bookAppointment(patientId, doctorId, date, timeSlot, unusedId, unusedError);
}

bool HospitalSystem::bookAppointment(int patientId, int doctorId, int date, int timeSlot,
                                     int& outAppointmentId, std::string& outError) {
    if (records.searchPatient(patientId) == nullptr) {
        outError = "Patient not found";
        return false;
    }
    Doctor* doctor = records.searchDoctor(doctorId);
    if (doctor == nullptr) {
        outError = "Doctor not found";
        return false;
    }
    if (!doctor->isAvailable) {
        outError = "Doctor is not available";
        return false;
    }

    Appointment appt;
    appt.appointmentId = nextAppointmentId;
    appt.patientId = patientId;
    appt.doctorId = doctorId;
    appt.date = date;
    appt.timeSlot = timeSlot;
    appt.status = SCHEDULED;

    if (!schedule.bookAppointment(appt)) {
        outError = "Slot already booked";
        return false;
    }

    history.push(Action{BOOK_APPOINTMENT, appt});
    outAppointmentId = appt.appointmentId;
    ++nextAppointmentId;
    outError.clear();
    return true;
}

bool HospitalSystem::cancelAppointment(int appointmentId) {
    Appointment* existing = schedule.searchAppointment(appointmentId);
    if (existing == nullptr) {
        return false;
    }
    Appointment snapshot = *existing;
    if (!schedule.cancelAppointment(appointmentId)) {
        return false;
    }
    history.push(Action{CANCEL_APPOINTMENT, snapshot});
    return true;
}

bool HospitalSystem::addEmergencyCase(int patientId, int severity, const std::string& complaint) {
    if (records.searchPatient(patientId) == nullptr) {
        return false;
    }
    if (severity < 1 || severity > 5) {
        return false;
    }
    EmergencyCase ec;
    ec.patientId = patientId;
    ec.severity = severity;
    ec.arrivalOrder = nextArrivalOrder++;
    ec.chiefComplaint = complaint;
    emergencyQueue.insert(ec);
    return true;
}

bool HospitalSystem::addWalkIn(int patientId) {
    if (records.searchPatient(patientId) == nullptr) {
        return false;
    }
    walkIns.enqueue(patientId);
    return true;
}

bool HospitalSystem::callNextPatient(bool& wasEmergency, EmergencyCase& outEmergency, int& outWalkInPatientId) {
    if (emergencyQueue.extractMin(outEmergency)) {
        wasEmergency = true;
        outWalkInPatientId = -1;
        return true;
    }
    if (walkIns.dequeue(outWalkInPatientId)) {
        wasEmergency = false;
        return true;
    }
    return false;
}

void HospitalSystem::callNextPatient() {
    bool wasEmergency = false;
    EmergencyCase ec;
    int walkInId = -1;
    if (!callNextPatient(wasEmergency, ec, walkInId)) {
        std::cout << "No patients waiting in Emergency or Walk-In queues.\n";
        return;
    }
    if (wasEmergency) {
        Patient* p = records.searchPatient(ec.patientId);
        std::cout << "[EMERGENCY] Calling Patient #" << ec.patientId
                  << (p != nullptr ? (" (" + p->name + ")") : "")
                  << " | Severity: " << ec.severity
                  << " | Complaint: " << ec.chiefComplaint << '\n';
    } else {
        Patient* p = records.searchPatient(walkInId);
        std::cout << "[WALK-IN] Calling Patient #" << walkInId
                  << (p != nullptr ? (" (" + p->name + ")") : "") << '\n';
    }
}

bool HospitalSystem::undoLastAction() {
    Action last;
    if (!history.pop(last)) {
        return false;
    }
    if (last.type == BOOK_APPOINTMENT) {
        return schedule.cancelAppointment(last.appointmentData.appointmentId);
    }
    if (last.type == CANCEL_APPOINTMENT) {
        return schedule.bookAppointment(last.appointmentData);
    }
    return false;
}

Patient* HospitalSystem::findPatient(int id) {
    return records.searchPatient(id);
}

Doctor* HospitalSystem::findDoctor(int id) {
    return records.searchDoctor(id);
}

Appointment* HospitalSystem::findAppointment(int appointmentId) {
    return schedule.searchAppointment(appointmentId);
}

int HospitalSystem::suggestNextSlot(int doctorId, int date, int desiredTime) {
    return schedule.suggestNextSlot(doctorId, date, desiredTime);
}

void HospitalSystem::printDoctorSchedule(int doctorId) {
    schedule.printDoctorSchedule(doctorId);
}

void HospitalSystem::listPatients(void (*callback)(const Patient&, void*), void* userData) const {
    records.forEachPatient(callback, userData);
}

void HospitalSystem::listDoctors(void (*callback)(const Doctor&, void*), void* userData) const {
    records.forEachDoctor(callback, userData);
}

void HospitalSystem::listAppointments(void (*callback)(const Appointment&, void*), void* userData) const {
    schedule.forEachAppointment(callback, userData);
}

bool HospitalSystem::peekNextEmergency(EmergencyCase& outCase) const {
    return emergencyQueue.peekMin(outCase);
}

bool HospitalSystem::peekNextWalkIn(int& outPatientId) const {
    return walkIns.peek(outPatientId);
}

bool HospitalSystem::hasUndoAction() const {
    return !history.isEmpty();
}
