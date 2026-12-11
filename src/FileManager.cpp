#include "FileManager.h"
#include <cctype>
#include <climits>
#include <fstream>

namespace {

void stripCR(std::string& s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
}

bool isBlankLine(const std::string& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (!std::isspace(static_cast<unsigned char>(s[i]))) {
            return false;
        }
    }
    return true;
}

std::string sanitizeCsvField(const std::string& s) {
    std::string out = s;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (out[i] == ',' || out[i] == '\r' || out[i] == '\n') {
            out[i] = ' ';
        }
    }
    return out;
}

std::string trimSpaces(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

bool splitCsvLine(const std::string& line, std::string* fields, int expectedCount) {
    std::size_t start = 0;
    int count = 0;
    while (count < expectedCount) {
        std::size_t comma = line.find(',', start);
        if (comma == std::string::npos) {
            fields[count++] = line.substr(start);
            return count == expectedCount;
        }
        if (count == expectedCount - 1) {
            // Extra comma(s) beyond expectedCount columns -> malformed row
            return false;
        }
        fields[count++] = line.substr(start, comma - start);
        start = comma + 1;
    }
    return false;
}

bool parseIntStrict(const std::string& s, int& out) {
    std::string t = trimSpaces(s);
    if (t.empty()) {
        return false;
    }
    std::size_t i = 0;
    bool negative = false;
    if (t[i] == '-' || t[i] == '+') {
        negative = (t[i] == '-');
        ++i;
    }
    if (i >= t.size()) {
        return false;
    }

    long long acc = 0;
    long long limit = negative ? -(static_cast<long long>(INT_MIN)) : static_cast<long long>(INT_MAX);
    for (; i < t.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(t[i]))) {
            return false;
        }
        int digit = t[i] - '0';
        if (acc > (limit - digit) / 10) {
            return false;
        }
        acc = acc * 10 + digit;
    }
    out = negative ? static_cast<int>(-acc) : static_cast<int>(acc);
    return true;
}

bool parseBoolStrict(const std::string& s, bool& out) {
    std::string t = trimSpaces(s);
    if (t == "1" || t == "true" || t == "TRUE" || t == "True") {
        out = true;
        return true;
    }
    if (t == "0" || t == "false" || t == "FALSE" || t == "False") {
        out = false;
        return true;
    }
    return false;
}

void writePatientRow(const Patient& p, void* userData) {
    std::ofstream* out = static_cast<std::ofstream*>(userData);
    *out << p.id << ','
         << sanitizeCsvField(p.name) << ','
         << p.age << ','
         << sanitizeCsvField(p.phone) << ','
         << sanitizeCsvField(p.nationalID) << ','
         << sanitizeCsvField(p.bloodType) << ','
         << sanitizeCsvField(p.allergies) << '\n';
}

void writeDoctorRow(const Doctor& d, void* userData) {
    std::ofstream* out = static_cast<std::ofstream*>(userData);
    *out << d.id << ','
         << sanitizeCsvField(d.name) << ','
         << sanitizeCsvField(d.specialty) << ','
         << (d.isAvailable ? 1 : 0) << ','
         << d.shiftStart << ','
         << d.shiftEnd << ','
         << sanitizeCsvField(d.roomNumber) << '\n';
}

void writeAppointmentRow(const Appointment& a, void* userData) {
    std::ofstream* out = static_cast<std::ofstream*>(userData);
    *out << a.appointmentId << ','
         << a.patientId << ','
         << a.doctorId << ','
         << a.date << ','
         << a.timeSlot << ','
         << static_cast<int>(a.status) << '\n';
}

} // namespace

bool FileManager::loadPatients(const std::string& filename, HashTable& db) {
    std::ifstream in(filename.c_str());
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    bool checkedHeader = false;
    while (std::getline(in, line)) {
        stripCR(line);
        if (isBlankLine(line)) {
            continue;
        }
        if (!checkedHeader) {
            checkedHeader = true;
            if (line == "id,name,age,phone,nationalID,bloodType,allergies") {
                continue;
            }
        }

        std::string fields[7];
        if (!splitCsvLine(line, fields, 7)) {
            continue;
        }

        Patient p;
        if (!parseIntStrict(fields[0], p.id) || !parseIntStrict(fields[2], p.age)) {
            continue;
        }
        p.name = fields[1];
        p.phone = fields[3];
        p.nationalID = fields[4];
        p.bloodType = fields[5];
        p.allergies = fields[6];
        db.insertPatient(p);
    }
    return true;
}

bool FileManager::savePatients(const std::string& filename, const HashTable& db) {
    std::ofstream out(filename.c_str(), std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << "id,name,age,phone,nationalID,bloodType,allergies\n";
    db.forEachPatient(writePatientRow, &out);
    out.flush();
    return out.good();
}

bool FileManager::loadDoctors(const std::string& filename, HashTable& db) {
    std::ifstream in(filename.c_str());
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    bool checkedHeader = false;
    while (std::getline(in, line)) {
        stripCR(line);
        if (isBlankLine(line)) {
            continue;
        }
        if (!checkedHeader) {
            checkedHeader = true;
            if (line == "id,name,specialty,isAvailable,shiftStart,shiftEnd,roomNumber") {
                continue;
            }
        }

        std::string fields[7];
        if (!splitCsvLine(line, fields, 7)) {
            continue;
        }

        Doctor d;
        if (!parseIntStrict(fields[0], d.id) ||
            !parseBoolStrict(fields[3], d.isAvailable) ||
            !parseIntStrict(fields[4], d.shiftStart) ||
            !parseIntStrict(fields[5], d.shiftEnd)) {
            continue;
        }
        d.name = fields[1];
        d.specialty = fields[2];
        d.roomNumber = fields[6];
        db.insertDoctor(d);
    }
    return true;
}

bool FileManager::saveDoctors(const std::string& filename, const HashTable& db) {
    std::ofstream out(filename.c_str(), std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << "id,name,specialty,isAvailable,shiftStart,shiftEnd,roomNumber\n";
    db.forEachDoctor(writeDoctorRow, &out);
    out.flush();
    return out.good();
}

bool FileManager::loadAppointments(const std::string& filename, ScheduleBST& schedule) {
    std::ifstream in(filename.c_str());
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    bool checkedHeader = false;
    while (std::getline(in, line)) {
        stripCR(line);
        if (isBlankLine(line)) {
            continue;
        }
        if (!checkedHeader) {
            checkedHeader = true;
            if (line == "appointmentId,patientId,doctorId,date,timeSlot,status") {
                continue;
            }
        }

        std::string fields[6];
        if (!splitCsvLine(line, fields, 6)) {
            continue;
        }

        Appointment a;
        int statusInt = 0;
        if (!parseIntStrict(fields[0], a.appointmentId) ||
            !parseIntStrict(fields[1], a.patientId) ||
            !parseIntStrict(fields[2], a.doctorId) ||
            !parseIntStrict(fields[3], a.date) ||
            !parseIntStrict(fields[4], a.timeSlot) ||
            !parseIntStrict(fields[5], statusInt)) {
            continue;
        }
        if (statusInt < static_cast<int>(SCHEDULED) || statusInt > static_cast<int>(CANCELLED)) {
            continue;
        }
        a.status = static_cast<AppointmentStatus>(statusInt);
        schedule.bookAppointment(a);
    }
    return true;
}

bool FileManager::saveAppointments(const std::string& filename, const ScheduleBST& schedule) {
    std::ofstream out(filename.c_str(), std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << "appointmentId,patientId,doctorId,date,timeSlot,status\n";
    schedule.forEachAppointment(writeAppointmentRow, &out);
    out.flush();
    return out.good();
}
