#include <iostream>
#include <fstream>
#include <queue>
#include <vector>
#include <string>
#include <sstream>
#include <limits>

using namespace std;

const int MAX_NORMAL_PATIENTS = 50;
const string DATA_FILE = "patients.txt";

enum class PatientType {
    Normal,
    Emergency
};

enum class Severity {
    None,
    Critical,
    Moderate,
    Mild
};

enum class PatientStatus {
    Waiting,
    Served,
    Cancelled
};

class Patient {
private:
    int id;
    int token;
    string name;
    string phone;
    PatientType type;
    Severity severity;
    PatientStatus status;

public:
    Patient(int patientId, int patientToken, const string& patientName,
            const string& patientPhone, PatientType patientType,
            Severity patientSeverity, PatientStatus patientStatus)
        : id(patientId), token(patientToken), name(patientName),
          phone(patientPhone), type(patientType),
          severity(patientSeverity), status(patientStatus) {}

    int getId() const { return id; }
    int getToken() const { return token; }
    string getName() const { return name; }
    PatientType getType() const { return type; }
    Severity getSeverity() const { return severity; }
    PatientStatus getStatus() const { return status; }

    void setStatus(PatientStatus newStatus) {
        status = newStatus;
    }

    void display() const {
        cout << "Patient ID: " << id
             << " | Token: " << token
             << " | Name: " << name
             << " | Phone: " << phone
             << " | Type: " << typeToString(type)
             << " | Priority: " << severityToString(severity)
             << " | Status: " << statusToString(status) << '\n';
    }

    static string typeToString(PatientType value) {
        return value == PatientType::Emergency ? "Emergency" : "Normal";
    }

    static string severityToString(Severity value) {
        switch (value) {
            case Severity::Critical: return "Critical";
            case Severity::Moderate: return "Moderate";
            case Severity::Mild: return "Mild";
            default: return "Normal";
        }
    }

    static string statusToString(PatientStatus value) {
        switch (value) {
            case PatientStatus::Served: return "Served";
            case PatientStatus::Cancelled: return "Cancelled";
            default: return "Waiting";
        }
    }

    // Format: id|token|name|phone|type|severity|status
    void save(ofstream& file) const {
        file << id << '|'
             << token << '|'
             << name << '|'
             << phone << '|'
             << typeToString(type) << '|'
             << severityToString(severity) << '|'
             << statusToString(status) << '\n';
    }
};

class Clinic {
private:
    vector<Patient> patients;

    // Separate FIFO queues for each priority category.
    queue<int> criticalQueue;
    queue<int> moderateQueue;
    queue<int> mildQueue;
    queue<int> normalQueue;

    int nextId = 1;
    int nextToken = 1;

    Patient* findById(int id) {
        for (Patient& patient : patients) {
            if (patient.getId() == id) {
                return &patient;
            }
        }
        return nullptr;
    }

    int countWaitingNormalPatients() const {
        int count = 0;
        for (const Patient& patient : patients) {
            if (patient.getStatus() == PatientStatus::Waiting &&
                patient.getType() == PatientType::Normal) {
                ++count;
            }
        }
        return count;
    }

    int countAllWaitingPatients() const {
        int count = 0;
        for (const Patient& patient : patients) {
            if (patient.getStatus() == PatientStatus::Waiting) {
                ++count;
            }
        }
        return count;
    }

    void clearQueues() {
        criticalQueue = queue<int>();
        moderateQueue = queue<int>();
        mildQueue = queue<int>();
        normalQueue = queue<int>();
    }

    void rebuildQueues() {
        clearQueues();

        // The vector preserves registration order. Rebuilding in this order
        // preserves FIFO order within every category.
        for (const Patient& patient : patients) {
            if (patient.getStatus() != PatientStatus::Waiting) {
                continue;
            }

            if (patient.getType() == PatientType::Normal) {
                normalQueue.push(patient.getId());
            } else {
                switch (patient.getSeverity()) {
                    case Severity::Critical:
                        criticalQueue.push(patient.getId());
                        break;
                    case Severity::Moderate:
                        moderateQueue.push(patient.getId());
                        break;
                    case Severity::Mild:
                        mildQueue.push(patient.getId());
                        break;
                    default:
                        break;
                }
            }
        }
    }

    static Severity parseSeverity(const string& value) {
        if (value == "Critical") return Severity::Critical;
        if (value == "Moderate") return Severity::Moderate;
        if (value == "Mild") return Severity::Mild;
        return Severity::None;
    }

    static PatientStatus parseStatus(const string& value) {
        if (value == "Served") return PatientStatus::Served;
        if (value == "Cancelled") return PatientStatus::Cancelled;
        return PatientStatus::Waiting;
    }

    static PatientType parseType(const string& value) {
        return value == "Emergency" ? PatientType::Emergency : PatientType::Normal;
    }

    void loadNewFormat(const vector<string>& lines) {
        for (const string& line : lines) {
            if (line.empty()) continue;

            string fields[7];
            stringstream ss(line);
            bool valid = true;

            for (int i = 0; i < 7; ++i) {
                if (!getline(ss, fields[i], '|')) {
                    valid = false;
                    break;
                }
            }

            if (!valid) {
                cerr << "Skipping an invalid patient record in " << DATA_FILE << ".\n";
                continue;
            }

            try {
                int id = stoi(fields[0]);
                int token = stoi(fields[1]);

                patients.emplace_back(
                    id, token, fields[2], fields[3],
                    parseType(fields[4]), parseSeverity(fields[5]),
                    parseStatus(fields[6])
                );

                if (id >= nextId) nextId = id + 1;
                if (token >= nextToken) nextToken = token + 1;
            } catch (...) {
                cerr << "Skipping an invalid patient record in " << DATA_FILE << ".\n";
            }
        }
    }

    // Reads records created by the old program (three lines per patient:
    // ID, name, phone). Old records are treated as normal patients waiting.
    void loadOldFormat(const vector<string>& lines) {
        for (size_t i = 0; i + 2 < lines.size(); i += 3) {
            try {
                int id = stoi(lines[i]);
                int token = nextToken++;

                patients.emplace_back(
                    id, token, lines[i + 1], lines[i + 2],
                    PatientType::Normal, Severity::None,
                    PatientStatus::Waiting
                );

                if (id >= nextId) nextId = id + 1;
            } catch (...) {
                cerr << "Skipping an old-format patient record.\n";
            }
        }
    }

    void loadRecords() {
        ifstream file(DATA_FILE);
        if (!file) {
            return; // First run: there may not be a data file yet.
        }

        vector<string> lines;
        string line;

        while (getline(file, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines.push_back(line);
        }

        if (lines.empty()) return;

        if (lines[0].find('|') != string::npos) {
            loadNewFormat(lines);
        } else {
            loadOldFormat(lines);
        }

        rebuildQueues();
    }

    static string readText(const string& prompt) {
        string value;
        while (true) {
            cout << prompt;
            getline(cin >> ws, value);

            if (value.empty()) {
                cout << "Input cannot be empty. Please try again.\n";
                continue;
            }

            // Pipe is the field separator in the data file.
            if (value.find('|') != string::npos) {
                cout << "Please do not enter the '|' character.\n";
                continue;
            }

            return value;
        }
    }

    static int readInt(const string& prompt, int minimum, int maximum) {
        int value;

        while (true) {
            cout << prompt;

            if (cin >> value && value >= minimum && value <= maximum) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return value;
            }

            cout << "Invalid input. Enter a number from "
                 << minimum << " to " << maximum << ".\n";

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    void addToQueue(const Patient& patient) {
        if (patient.getType() == PatientType::Normal) {
            normalQueue.push(patient.getId());
            return;
        }

        switch (patient.getSeverity()) {
            case Severity::Critical:
                criticalQueue.push(patient.getId());
                break;
            case Severity::Moderate:
                moderateQueue.push(patient.getId());
                break;
            case Severity::Mild:
                mildQueue.push(patient.getId());
                break;
            default:
                break;
        }
    }

    bool popNextFromQueue(queue<int>& selectedQueue, int& patientId) {
        while (!selectedQueue.empty()) {
            int id = selectedQueue.front();
            selectedQueue.pop();

            Patient* patient = findById(id);
            if (patient && patient->getStatus() == PatientStatus::Waiting) {
                patientId = id;
                return true;
            }
        }
        return false;
    }

    void printQueue(const queue<int>& sourceQueue, const string& label) const {
        queue<int> temp = sourceQueue;
        bool printedHeader = false;

        while (!temp.empty()) {
            int id = temp.front();
            temp.pop();

            for (const Patient& patient : patients) {
                if (patient.getId() == id &&
                    patient.getStatus() == PatientStatus::Waiting) {
                    if (!printedHeader) {
                        cout << label;
                        printedHeader = true;
                    }
                    cout << " [ID " << patient.getId()
                         << ", " << patient.getName()
                         << ", Token " << patient.getToken() << "]";
                    break;
                }
            }
        }

        if (printedHeader) cout << '\n';
    }

public:
    Clinic() {
        loadRecords();
    }

    void registerPatient() {
        cout << "\n--- PATIENT REGISTRATION ---\n";
        cout << "1. Normal appointment\n";
        cout << "2. Emergency patient\n";

        int typeChoice = readInt("Select patient type: ", 1, 2);

        // The limit applies to routine/normal bookings. Emergency cases are
        // recorded separately and prioritised; staff must assess severity.
        if (typeChoice == 1 && countWaitingNormalPatients() >= MAX_NORMAL_PATIENTS) {
            cout << "\nRoutine patient capacity reached (50 active normal patients).\n";
            cout << "Please contact the clinic reception for further assistance.\n";
            cout << "Emergency cases must be escalated to clinical staff immediately.\n";
            return;
        }

        string name = readText("Patient name: ");
        string phone = readText("Phone number: ");

        PatientType type = PatientType::Normal;
        Severity severity = Severity::None;

        if (typeChoice == 2) {
            type = PatientType::Emergency;

            cout << "\nEmergency severity must be selected by authorised clinic staff.\n";
            cout << "1. Critical (highest priority)\n";
            cout << "2. Moderate\n";
            cout << "3. Mild\n";

            int severityChoice = readInt("Select assessed severity: ", 1, 3);

            if (severityChoice == 1) severity = Severity::Critical;
            if (severityChoice == 2) severity = Severity::Moderate;
            if (severityChoice == 3) severity = Severity::Mild;
        }

        Patient patient(nextId++, nextToken++, name, phone,
                        type, severity, PatientStatus::Waiting);

        patients.push_back(patient);
        addToQueue(patients.back());

        cout << "\nPatient registered successfully!\n";
        patients.back().display();

        if (type == PatientType::Normal) {
            cout << "Normal active capacity: "
                 << countWaitingNormalPatients() << "/" << MAX_NORMAL_PATIENTS << '\n';
        }

        saveRecords();
    }

    void showPatients() const {
        if (patients.empty()) {
            cout << "No patient records found.\n";
            return;
        }

        cout << "\n--- ALL PATIENT RECORDS ---\n";
        for (const Patient& patient : patients) {
            patient.display();
        }
    }

    void searchPatient() {
        int id = readInt("Enter patient ID: ", 1, numeric_limits<int>::max());
        Patient* patient = findById(id);

        if (patient) {
            patient->display();
        } else {
            cout << "Patient not found.\n";
        }
    }

    void showQueue() const {
        cout << "\n--- CURRENT WAITING QUEUES ---\n";

        if (countAllWaitingPatients() == 0) {
            cout << "No patients are waiting.\n";
            return;
        }

        printQueue(criticalQueue, "Critical queue:");
        printQueue(moderateQueue, "Moderate queue:");
        printQueue(mildQueue, "Mild queue:");
        printQueue(normalQueue, "Normal FIFO queue:");

        cout << "\nCalling order: Critical -> Moderate -> Mild -> Normal FIFO\n";
        cout << "Waiting patients (all categories): " << countAllWaitingPatients() << '\n';
        cout << "Waiting normal patients: "
             << countWaitingNormalPatients() << "/" << MAX_NORMAL_PATIENTS << '\n';
    }

    void callNextPatient() {
        int id = -1;
        bool found = false;

        // Emergency priority order. Each individual queue is FIFO.
        found = popNextFromQueue(criticalQueue, id);

        if (!found) found = popNextFromQueue(moderateQueue, id);
        if (!found) found = popNextFromQueue(mildQueue, id);
        if (!found) found = popNextFromQueue(normalQueue, id);

        if (!found) {
            cout << "No patients are waiting.\n";
            return;
        }

        Patient* patient = findById(id);

        if (patient) {
            cout << "\nNow calling the next patient:\n";
            patient->display();
            patient->setStatus(PatientStatus::Served);
            cout << "Patient marked as served. Routine capacity, if applicable, is now available.\n";
            saveRecords();
        }
    }

    void cancelPatient() {
        int id = readInt("Enter patient ID to cancel: ", 1, numeric_limits<int>::max());
        Patient* patient = findById(id);

        if (!patient) {
            cout << "Patient not found.\n";
            return;
        }

        if (patient->getStatus() != PatientStatus::Waiting) {
            cout << "Only waiting patients can be cancelled.\n";
            return;
        }

        patient->setStatus(PatientStatus::Cancelled);
        rebuildQueues();

        cout << "Patient registration cancelled. The waiting slot is now available.\n";
        saveRecords();
    }

    void showCapacity() const {
        int normalWaiting = countWaitingNormalPatients();
        cout << "\n--- CLINIC CAPACITY ---\n";
        cout << "Maximum active normal patients: " << MAX_NORMAL_PATIENTS << '\n';
        cout << "Current active normal patients: " << normalWaiting << '\n';
        cout << "Available routine slots: " << MAX_NORMAL_PATIENTS - normalWaiting << '\n';
        cout << "Emergency patients waiting separately: "
             << countAllWaitingPatients() - normalWaiting << '\n';
    }

    void saveRecords() const {
        ofstream file(DATA_FILE);

        if (!file) {
            cerr << "Error: Could not save patient records.\n";
            return;
        }

        for (const Patient& patient : patients) {
            patient.save(file);
        }

        cout << "Patient records saved.\n";
    }
};

int main() {
    Clinic clinic;
    int choice;

    do {
        cout << "\n========== CLINIC APPOINTMENT & QUEUE MANAGEMENT ==========\n"
             << "1. Register patient / Book appointment\n"
             << "2. View all patients\n"
             << "3. Search patient\n"
             << "4. Display waiting queues\n"
             << "5. Call next patient (priority based)\n"
             << "6. Save records\n"
             << "7. View patient capacity\n"
             << "8. Cancel waiting registration\n"
             << "0. Save and Exit\n";

        cout << "Enter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input. Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            choice = -1;
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                clinic.registerPatient();
                break;
            case 2:
                clinic.showPatients();
                break;
            case 3:
                clinic.searchPatient();
                break;
            case 4:
                clinic.showQueue();
                break;
            case 5:
                clinic.callNextPatient();
                break;
            case 6:
                clinic.saveRecords();
                break;
            case 7:
                clinic.showCapacity();
                break;
            case 8:
                clinic.cancelPatient();
                break;
            case 0:
                clinic.saveRecords();
                cout << "Thank you for using the system.\n";
                break;
            default:
                cout << "Invalid choice. Try again.\n";
        }

    } while (choice != 0);

    return 0;
}
