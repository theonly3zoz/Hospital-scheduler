#include <cctype>
#include <climits>
#include <iostream>
#include <sstream>
#include <string>
#include "HospitalSystem.h"

namespace {

void stripCR(std::string& s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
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

bool splitPipeLine(const std::string& line, std::string* parts, int maxParts, int& outCount) {
    outCount = 0;
    std::size_t start = 0;
    while (true) {
        if (outCount >= maxParts) {
            return false;
        }
        std::size_t bar = line.find('|', start);
        if (bar == std::string::npos) {
            parts[outCount++] = line.substr(start);
            return true;
        }
        parts[outCount++] = line.substr(start, bar - start);
        start = bar + 1;
    }
}

std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (std::size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    const char hex[] = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[(c >> 4) & 0x0F];
                    out += hex[c & 0x0F];
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
}

void writeOkJson(const std::string& dataJson) {
    std::cout << "{\"ok\":true,\"data\":" << dataJson << "}" << std::endl;
}

void writeErrorJson(const std::string& message) {
    std::cout << "{\"ok\":false,\"error\":\"" << escapeJson(message) << "\"}" << std::endl;
}

struct JsonListState {
    std::ostringstream oss;
    bool first;
};

void appendPatientJson(const Patient& p, void* userData) {
    JsonListState* state = static_cast<JsonListState*>(userData);
    if (!state->first) {
        state->oss << ',';
    }
    state->first = false;
    state->oss << "{\"id\":" << p.id
               << ",\"name\":\"" << escapeJson(p.name) << "\""
               << ",\"age\":" << p.age
               << ",\"phone\":\"" << escapeJson(p.phone) << "\""
               << ",\"nationalID\":\"" << escapeJson(p.nationalID) << "\""
               << ",\"bloodType\":\"" << escapeJson(p.bloodType) << "\""
               << ",\"allergies\":\"" << escapeJson(p.allergies) << "\"}";
}

void appendDoctorJson(const Doctor& d, void* userData) {
    JsonListState* state = static_cast<JsonListState*>(userData);
    if (!state->first) {
        state->oss << ',';
    }
    state->first = false;
    state->oss << "{\"id\":" << d.id
               << ",\"name\":\"" << escapeJson(d.name) << "\""
               << ",\"specialty\":\"" << escapeJson(d.specialty) << "\""
               << ",\"isAvailable\":" << (d.isAvailable ? "true" : "false")
               << ",\"shiftStart\":" << d.shiftStart
               << ",\"shiftEnd\":" << d.shiftEnd
               << ",\"roomNumber\":\"" << escapeJson(d.roomNumber) << "\"}";
}

void appendAppointmentJson(const Appointment& a, void* userData) {
    JsonListState* state = static_cast<JsonListState*>(userData);
    if (!state->first) {
        state->oss << ',';
    }
    state->first = false;
    state->oss << "{\"appointmentId\":" << a.appointmentId
               << ",\"patientId\":" << a.patientId
               << ",\"doctorId\":" << a.doctorId
               << ",\"date\":" << a.date
               << ",\"timeSlot\":" << a.timeSlot
               << ",\"status\":\"" << escapeJson(statusToString(a.status)) << "\"}";
}

int runCliApi(HospitalSystem& system) {
    system.loadAllData();
    std::string line;
    std::string parts[16];

    while (std::getline(std::cin, line)) {
        stripCR(line);
        if (trimSpaces(line).empty()) {
            continue;
        }

        int count = 0;
        if (!splitPipeLine(line, parts, 16, count) || count == 0) {
            writeErrorJson("Malformed command");
            continue;
        }

        const std::string cmd = trimSpaces(parts[0]);

        if (cmd == "PING") {
            writeOkJson("\"pong\"");
        } else if (cmd == "LOAD") {
            system.loadAllData();
            writeOkJson("\"loaded\"");
        } else if (cmd == "SAVE") {
            system.saveAllData();
            writeOkJson("\"saved\"");
        } else if (cmd == "ADD_PATIENT") {
            if (count != 8) {
                writeErrorJson("Expected ADD_PATIENT|id|name|age|phone|nationalID|bloodType|allergies");
                continue;
            }
            Patient p;
            if (!parseIntStrict(parts[1], p.id) || !parseIntStrict(parts[3], p.age)) {
                writeErrorJson("Invalid patient id or age");
                continue;
            }
            p.name = parts[2];
            p.phone = parts[4];
            p.nationalID = parts[5];
            p.bloodType = parts[6];
            p.allergies = parts[7];
            if (!system.registerPatient(p)) {
                writeErrorJson("Patient ID already exists");
                continue;
            }
            std::ostringstream oss;
            oss << "{\"id\":" << p.id << ",\"name\":\"" << escapeJson(p.name) << "\"}";
            writeOkJson(oss.str());
        } else if (cmd == "ADD_DOCTOR") {
            if (count != 8) {
                writeErrorJson("Expected ADD_DOCTOR|id|name|specialty|isAvailable|shiftStart|shiftEnd|roomNumber");
                continue;
            }
            Doctor d;
            if (!parseIntStrict(parts[1], d.id) ||
                !parseBoolStrict(parts[4], d.isAvailable) ||
                !parseIntStrict(parts[5], d.shiftStart) ||
                !parseIntStrict(parts[6], d.shiftEnd)) {
                writeErrorJson("Invalid doctor numeric/boolean field");
                continue;
            }
            d.name = parts[2];
            d.specialty = parts[3];
            d.roomNumber = parts[7];
            if (!system.registerDoctor(d)) {
                writeErrorJson("Doctor ID already exists");
                continue;
            }
            std::ostringstream oss;
            oss << "{\"id\":" << d.id << ",\"name\":\"" << escapeJson(d.name) << "\"}";
            writeOkJson(oss.str());
        } else if (cmd == "LIST_PATIENTS") {
            JsonListState state;
            state.first = true;
            state.oss << '[';
            system.listPatients(appendPatientJson, &state);
            state.oss << ']';
            writeOkJson(state.oss.str());
        } else if (cmd == "LIST_DOCTORS") {
            JsonListState state;
            state.first = true;
            state.oss << '[';
            system.listDoctors(appendDoctorJson, &state);
            state.oss << ']';
            writeOkJson(state.oss.str());
        } else if (cmd == "LIST_APPOINTMENTS") {
            JsonListState state;
            state.first = true;
            state.oss << '[';
            system.listAppointments(appendAppointmentJson, &state);
            state.oss << ']';
            writeOkJson(state.oss.str());
        } else if (cmd == "BOOK_APPOINTMENT") {
            if (count != 5) {
                writeErrorJson("Expected BOOK_APPOINTMENT|patientId|doctorId|date|timeSlot");
                continue;
            }
            int patientId = 0, doctorId = 0, date = 0, timeSlot = 0;
            if (!parseIntStrict(parts[1], patientId) ||
                !parseIntStrict(parts[2], doctorId) ||
                !parseIntStrict(parts[3], date) ||
                !parseIntStrict(parts[4], timeSlot)) {
                writeErrorJson("Invalid appointment numeric field");
                continue;
            }
            int apptId = 0;
            std::string err;
            if (!system.bookAppointment(patientId, doctorId, date, timeSlot, apptId, err)) {
                writeErrorJson(err);
                continue;
            }
            std::ostringstream oss;
            oss << "{\"appointmentId\":" << apptId
                << ",\"patientId\":" << patientId
                << ",\"doctorId\":" << doctorId
                << ",\"date\":" << date
                << ",\"timeSlot\":" << timeSlot << '}';
            writeOkJson(oss.str());
        } else if (cmd == "CANCEL_APPOINTMENT") {
            if (count != 2) {
                writeErrorJson("Expected CANCEL_APPOINTMENT|appointmentId");
                continue;
            }
            int apptId = 0;
            if (!parseIntStrict(parts[1], apptId)) {
                writeErrorJson("Invalid appointmentId");
                continue;
            }
            if (!system.cancelAppointment(apptId)) {
                writeErrorJson("Appointment not found");
                continue;
            }
            std::ostringstream oss;
            oss << "{\"appointmentId\":" << apptId << '}';
            writeOkJson(oss.str());
        } else if (cmd == "SUGGEST_SLOT") {
            if (count != 4) {
                writeErrorJson("Expected SUGGEST_SLOT|doctorId|date|desiredTime");
                continue;
            }
            int doctorId = 0, date = 0, desiredTime = 0;
            if (!parseIntStrict(parts[1], doctorId) ||
                !parseIntStrict(parts[2], date) ||
                !parseIntStrict(parts[3], desiredTime)) {
                writeErrorJson("Invalid slot query field");
                continue;
            }
            int slot = system.suggestNextSlot(doctorId, date, desiredTime);
            if (slot == -1) {
                writeErrorJson("No available slot");
                continue;
            }
            std::ostringstream oss;
            oss << "{\"suggestedSlot\":" << slot << '}';
            writeOkJson(oss.str());
        } else if (cmd == "UNDO") {
            if (!system.undoLastAction()) {
                writeErrorJson("Nothing to undo or slot conflict");
                continue;
            }
            writeOkJson("\"undone\"");
        } else if (cmd == "ADD_WALKIN") {
            if (count != 2) {
                writeErrorJson("Expected ADD_WALKIN|patientId");
                continue;
            }
            int patientId = 0;
            if (!parseIntStrict(parts[1], patientId)) {
                writeErrorJson("Invalid patientId");
                continue;
            }
            if (!system.addWalkIn(patientId)) {
                writeErrorJson("Patient not found");
                continue;
            }
            std::ostringstream oss;
            oss << "{\"patientId\":" << patientId << '}';
            writeOkJson(oss.str());
        } else if (cmd == "ADD_EMERGENCY") {
            if (count != 4) {
                writeErrorJson("Expected ADD_EMERGENCY|patientId|severity|chiefComplaint");
                continue;
            }
            int patientId = 0, severity = 0;
            if (!parseIntStrict(parts[1], patientId) || !parseIntStrict(parts[2], severity)) {
                writeErrorJson("Invalid patientId or severity");
                continue;
            }
            if (system.findPatient(patientId) == nullptr) {
                writeErrorJson("Patient not found");
                continue;
            }
            if (severity < 1 || severity > 5) {
                writeErrorJson("Severity must be between 1 and 5");
                continue;
            }
            system.addEmergencyCase(patientId, severity, parts[3]);
            std::ostringstream oss;
            oss << "{\"patientId\":" << patientId
                << ",\"severity\":" << severity
                << ",\"chiefComplaint\":\"" << escapeJson(parts[3]) << "\"}";
            writeOkJson(oss.str());
        } else if (cmd == "CALL_NEXT") {
            bool wasEmergency = false;
            EmergencyCase ec;
            int walkInId = -1;
            if (!system.callNextPatient(wasEmergency, ec, walkInId)) {
                writeErrorJson("No patients waiting");
                continue;
            }
            std::ostringstream oss;
            if (wasEmergency) {
                oss << "{\"source\":\"EMERGENCY\",\"patientId\":" << ec.patientId
                    << ",\"severity\":" << ec.severity
                    << ",\"chiefComplaint\":\"" << escapeJson(ec.chiefComplaint) << "\"}";
            } else {
                oss << "{\"source\":\"WALKIN\",\"patientId\":" << walkInId << '}';
            }
            writeOkJson(oss.str());
        } else if (cmd == "STATUS") {
            std::ostringstream oss;
            oss << "{\"hasUndo\":" << (system.hasUndoAction() ? "true" : "false");

            EmergencyCase ec;
            if (system.peekNextEmergency(ec)) {
                oss << ",\"nextEmergency\":{\"patientId\":" << ec.patientId
                    << ",\"severity\":" << ec.severity
                    << ",\"chiefComplaint\":\"" << escapeJson(ec.chiefComplaint) << "\"}";
            } else {
                oss << ",\"nextEmergency\":null";
            }

            int walkInId = -1;
            if (system.peekNextWalkIn(walkInId)) {
                oss << ",\"nextWalkIn\":" << walkInId << '}';
            } else {
                oss << ",\"nextWalkIn\":null}";
            }
            writeOkJson(oss.str());
        } else if (cmd == "QUIT") {
            writeOkJson("\"bye\"");
            break;
        } else {
            writeErrorJson("Unknown command: " + cmd);
        }
    }
    return 0;
}

bool promptInt(const std::string& label, int& out) {
    std::string input;
    std::cout << label;
    if (!std::getline(std::cin, input)) {
        return false;
    }
    stripCR(input);
    while (!parseIntStrict(input, out)) {
        std::cout << "Invalid integer. " << label;
        if (!std::getline(std::cin, input)) {
            return false;
        }
        stripCR(input);
    }
    return true;
}

bool promptLine(const std::string& label, std::string& out) {
    std::cout << label;
    if (!std::getline(std::cin, out)) {
        return false;
    }
    stripCR(out);
    return true;
}

void printPatientConsole(const Patient& p, void*) {
    std::cout << "Patient #" << p.id << " | " << p.name
              << " | Age: " << p.age
              << " | Phone: " << p.phone
              << " | Blood: " << p.bloodType << '\n';
}

void printDoctorConsole(const Doctor& d, void*) {
    std::cout << "Doctor #" << d.id << " | " << d.name
              << " | " << d.specialty
              << " | Available: " << (d.isAvailable ? "Yes" : "No")
              << " | Shift: " << d.shiftStart << "-" << d.shiftEnd
              << " | Room: " << d.roomNumber << '\n';
}

int runInteractiveCli(HospitalSystem& system) {
    system.loadAllData();

    while (true) {
        std::cout << "\n=== Hospital Appointment Scheduler ===\n"
                  << "1. Register Patient\n"
                  << "2. Register Doctor\n"
                  << "3. Book Appointment\n"
                  << "4. Cancel Appointment\n"
                  << "5. Suggest Next Slot\n"
                  << "6. Print Doctor Schedule\n"
                  << "7. Add Walk-In Patient\n"
                  << "8. Add Emergency Case\n"
                  << "9. Call Next Patient\n"
                  << "10. Undo Last Action\n"
                  << "11. List Patients & Doctors\n"
                  << "12. Save & Exit\n";

        int choice = 0;
        if (!promptInt("Choose an option (1-12): ", choice)) {
            break;
        }

        if (choice == 1) {
            Patient p;
            if (!promptInt("Patient ID: ", p.id) ||
                !promptLine("Name: ", p.name) ||
                !promptInt("Age: ", p.age) ||
                !promptLine("Phone: ", p.phone) ||
                !promptLine("National ID: ", p.nationalID) ||
                !promptLine("Blood Type: ", p.bloodType) ||
                !promptLine("Allergies: ", p.allergies)) {
                break;
            }
            if (system.registerPatient(p)) {
                std::cout << "Patient registered.\n";
            } else {
                std::cout << "Failed: Patient ID already exists.\n";
            }
        } else if (choice == 2) {
            Doctor d;
            std::string availStr;
            if (!promptInt("Doctor ID: ", d.id) ||
                !promptLine("Name: ", d.name) ||
                !promptLine("Specialty: ", d.specialty) ||
                !promptLine("Available (1/0): ", availStr) ||
                !promptInt("Shift Start (HHMM): ", d.shiftStart) ||
                !promptInt("Shift End (HHMM): ", d.shiftEnd) ||
                !promptLine("Room Number: ", d.roomNumber)) {
                break;
            }
            if (!parseBoolStrict(availStr, d.isAvailable)) {
                std::cout << "Invalid availability value.\n";
                continue;
            }
            if (system.registerDoctor(d)) {
                std::cout << "Doctor registered.\n";
            } else {
                std::cout << "Failed: Doctor ID already exists.\n";
            }
        } else if (choice == 3) {
            int patientId = 0, doctorId = 0, date = 0, timeSlot = 0;
            if (!promptInt("Patient ID: ", patientId) ||
                !promptInt("Doctor ID: ", doctorId) ||
                !promptInt("Date (YYYYMMDD): ", date) ||
                !promptInt("Time Slot (HHMM): ", timeSlot)) {
                break;
            }
            int apptId = 0;
            std::string err;
            if (system.bookAppointment(patientId, doctorId, date, timeSlot, apptId, err)) {
                std::cout << "Booked Appointment #" << apptId << ".\n";
            } else {
                std::cout << "Booking failed: " << err << ".\n";
            }
        } else if (choice == 4) {
            int apptId = 0;
            if (!promptInt("Appointment ID: ", apptId)) {
                break;
            }
            if (system.cancelAppointment(apptId)) {
                std::cout << "Appointment cancelled.\n";
            } else {
                std::cout << "Appointment not found.\n";
            }
        } else if (choice == 5) {
            int doctorId = 0, date = 0, desired = 0;
            if (!promptInt("Doctor ID: ", doctorId) ||
                !promptInt("Date (YYYYMMDD): ", date) ||
                !promptInt("Desired Time (HHMM): ", desired)) {
                break;
            }
            int slot = system.suggestNextSlot(doctorId, date, desired);
            if (slot == -1) {
                std::cout << "No available slots found.\n";
            } else {
                std::cout << "Suggested slot: " << slot << '\n';
            }
        } else if (choice == 6) {
            int doctorId = 0;
            if (!promptInt("Doctor ID: ", doctorId)) {
                break;
            }
            system.printDoctorSchedule(doctorId);
        } else if (choice == 7) {
            int patientId = 0;
            if (!promptInt("Patient ID: ", patientId)) {
                break;
            }
            if (system.addWalkIn(patientId)) {
                std::cout << "Patient added to walk-in queue.\n";
            } else {
                std::cout << "Failed: Patient not found.\n";
            }
        } else if (choice == 8) {
            int patientId = 0, severity = 0;
            std::string complaint;
            if (!promptInt("Patient ID: ", patientId) ||
                !promptInt("Severity (1=Critical .. 5=Minor): ", severity) ||
                !promptLine("Chief Complaint: ", complaint)) {
                break;
            }
            if (system.addEmergencyCase(patientId, severity, complaint)) {
                std::cout << "Emergency case added.\n";
            } else {
                std::cout << "Failed: Verify patient exists and severity is 1..5.\n";
            }
        } else if (choice == 9) {
            system.callNextPatient();
        } else if (choice == 10) {
            if (system.undoLastAction()) {
                std::cout << "Undid last appointment action.\n";
            } else {
                std::cout << "Nothing to undo or slot conflict prevented undo.\n";
            }
        } else if (choice == 11) {
            std::cout << "--- Patients ---\n";
            system.listPatients(printPatientConsole, nullptr);
            std::cout << "--- Doctors ---\n";
            system.listDoctors(printDoctorConsole, nullptr);
        } else if (choice == 12) {
            system.saveAllData();
            std::cout << "Data saved. Goodbye!\n";
            break;
        } else {
            std::cout << "Invalid option. Enter 1-12.\n";
        }
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    bool cliApi = false;
    std::string dataDir;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--cli-api") {
            cliApi = true;
        } else if (arg == "--data-dir" && i + 1 < argc) {
            dataDir = argv[++i];
        }
    }

    HospitalSystem system;
    if (!dataDir.empty()) {
        system.setDataDirectory(dataDir);
    }

    if (cliApi) {
        return runCliApi(system);
    }
    return runInteractiveCli(system);
}
