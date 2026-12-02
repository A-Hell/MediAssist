#include "FileManager.h"
#include <fstream>
#include <iomanip>
#include <utility>


// ---------------- DEPARTMENT FILE OPERATIONS ----------------

// Save all department details in the file
bool FileManager::saveDepartments(const DepartmentManager& departmentManager, const string& filename)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    file << "MEDIASSIST_DEPARTMENTS_V1" << endl;
    file << "DepartmentCount " << departmentManager.departments.size() << endl;

    for (size_t i = 0; i < departmentManager.departments.size(); i++)
    {
        const Department& department = departmentManager.departments[i];

        file << endl;
        file << "DepartmentID " << department.departmentId << endl;
        file << "Name " << quoted(department.name) << endl;
        file << "Description " << quoted(department.description) << endl;
        file << "Location " << quoted(department.location) << endl;
        file << "DoctorCount " << department.doctorIds.size() << endl;

        for (size_t j = 0; j < department.doctorIds.size(); j++)
        {
            file << "DoctorID " << department.doctorIds[j] << endl;
        }
    }

    file.close();
    return !file.fail();
}


// Load all department details from the file
bool FileManager::loadDepartments(DepartmentManager& departmentManager, const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    string header, label;
    int count;

    if (!(file >> header))
    {
        if (file.eof() && !file.bad())
        {
            vector<Department> emptyDepartments;
            departmentManager.departments.swap(emptyDepartments);
            departmentManager.rebuildDepartmentGraph();
            return true;
        }

        return false;
    }

    if (header != "MEDIASSIST_DEPARTMENTS_V1")
    {
        return false;
    }

    if (!(file >> label >> count) || label != "DepartmentCount" || count < 0)
    {
        return false;
    }

    struct DepartmentData
    {
        int id;
        string name;
        string description;
        string location;
        vector<int> doctorIds;
    };

    vector<DepartmentData> loadedData;
    int highestID = 0;

    for (int i = 0; i < count; i++)
    {
        DepartmentData data;
        int doctorCount;

        if (!(file >> label >> data.id) || label != "DepartmentID" || data.id <= 0)
        {
            return false;
        }

        if (!(file >> label >> quoted(data.name)) || label != "Name")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.description)) || label != "Description")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.location)) || label != "Location")
        {
            return false;
        }

        if (!(file >> label >> doctorCount) || label != "DoctorCount" || doctorCount < 0)
        {
            return false;
        }

        for (int j = 0; j < doctorCount; j++)
        {
            int doctorID;

            if (!(file >> label >> doctorID) || label != "DoctorID" || doctorID <= 0)
            {
                return false;
            }

            // Check for duplicate doctor IDs in the department
            for (size_t k = 0; k < data.doctorIds.size(); k++)
            {
                if (data.doctorIds[k] == doctorID)
                {
                    return false;
                }
            }

            data.doctorIds.push_back(doctorID);
        }

        // Check for duplicate department IDs
        for (size_t j = 0; j < loadedData.size(); j++)
        {
            if (loadedData[j].id == data.id)
            {
                return false;
            }
        }

        if (data.id > highestID)
        {
            highestID = data.id;
        }

        loadedData.push_back(data);
    }

    vector<Department> loadedDepartments;
    int oldCounter = Department::counter;

    for (size_t i = 0; i < loadedData.size(); i++)
    {
        Department department(loadedData[i].name, loadedData[i].description, loadedData[i].location);

        department.departmentId = loadedData[i].id;
        department.doctorIds = loadedData[i].doctorIds;

        loadedDepartments.push_back(department);
    }

    departmentManager.departments.swap(loadedDepartments);
    departmentManager.rebuildDepartmentGraph();

    Department::counter = oldCounter;

    if (highestID > Department::counter)
    {
        Department::counter = highestID;
    }

    return true;
}


// ---------------- DOCTOR FILE OPERATIONS ----------------

// Save all doctor details in the file
bool FileManager::saveDoctors(const DoctorManager& doctorManager, const string& filename)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    file << "MEDIASSIST_DOCTORS_V1" << endl;
    file << "DoctorCount " << doctorManager.doctors.size() << endl;

    for (size_t i = 0; i < doctorManager.doctors.size(); i++)
    {
        const Doctor& doctor = doctorManager.doctors[i];

        file << endl;
        file << "DoctorID " << doctor.doctorId << endl;
        file << "DepartmentID " << doctor.departmentId << endl;
        file << "Name " << quoted(doctor.name) << endl;
        file << "Phone " << quoted(doctor.phone) << endl;
        file << "Specialization " << quoted(doctor.specialization) << endl;
        file << "Availability " << doctor.availability << endl;
    }

    file.close();
    return !file.fail();
}


// Load all doctor details from the file
bool FileManager::loadDoctors(DoctorManager& doctorManager, const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    string header, label;
    int count;

    if (!(file >> header))
    {
        if (file.eof() && !file.bad())
        {
            vector<Doctor> emptyDoctors;
            doctorManager.doctors.swap(emptyDoctors);
            return true;
        }

        return false;
    }

    if (header != "MEDIASSIST_DOCTORS_V1")
    {
        return false;
    }

    if (!(file >> label >> count) || label != "DoctorCount" || count < 0)
    {
        return false;
    }

    struct DoctorData
    {
        int id;
        int departmentID;
        string name;
        string phone;
        string specialization;
        bool availability;
    };

    vector<DoctorData> loadedData;
    vector<Doctor> loadedDoctors;
    int highestID = 0;

    for (int i = 0; i < count; i++)
    {
        DoctorData data;
        int availability;

        if (!(file >> label >> data.id) || label != "DoctorID" || data.id <= 0)
        {
            return false;
        }

        if (!(file >> label >> data.departmentID) || label != "DepartmentID" || data.departmentID <= 0)
        {
            return false;
        }

        if (!(file >> label >> quoted(data.name)) || label != "Name")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.phone)) || label != "Phone")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.specialization)) || label != "Specialization")
        {
            return false;
        }

        if (!(file >> label >> availability) || label != "Availability" || (availability != 0 && availability != 1))
        {
            return false;
        }

        data.availability = (availability == 1);

        // Check for duplicate doctor IDs
        for (size_t j = 0; j < loadedData.size(); j++)
        {
            if (loadedData[j].id == data.id)
            {
                return false;
            }
        }

        if (data.id > highestID)
        {
            highestID = data.id;
        }

        loadedData.push_back(data);
    }

    int oldCounter = Doctor::counter;

    for (size_t i = 0; i < loadedData.size(); i++)
    {
        Doctor doctor(loadedData[i].departmentID, loadedData[i].name,
            loadedData[i].phone, loadedData[i].specialization, loadedData[i].availability);

        doctor.doctorId = loadedData[i].id;

        loadedDoctors.push_back(doctor);
    }

    doctorManager.doctors.swap(loadedDoctors);

    Doctor::counter = oldCounter;

    if (highestID > Doctor::counter)
    {
        Doctor::counter = highestID;
    }

    return true;
}


// ---------------- PATIENT FILE OPERATIONS ----------------

// Save all patient details in the file
bool FileManager::savePatients(const PatientManager& patientManager, const string& filename)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    const HashTable& table = patientManager.patientTable;

    file << "MEDIASSIST_PATIENTS_V1" << endl;
    file << "PatientCount " << table.size << endl;

    // Visit every bucket in the Hash Table
    for (int i = 0; i < table.capacity; i++)
    {
        HashTable::Node* current = table.table[i];

        // Visit every patient in this bucket
        while (current != NULL)
        {
            const Patient& patient = current->patient;

            file << endl;
            file << "PatientID " << patient.patientID << endl;
            file << "Name " << quoted(patient.name) << endl;
            file << "Age " << patient.age << endl;
            file << "Gender " << quoted(patient.gender) << endl;
            file << "Phone " << quoted(patient.phone) << endl;
            file << "Address " << quoted(patient.address) << endl;
            file << "Height " << setprecision(17) << patient.height << endl;
            file << "Weight " << setprecision(17) << patient.weight << endl;

            current = current->next;
        }
    }

    file.close();
    return !file.fail();
}


// Load all patient details from the file
bool FileManager::loadPatients(PatientManager& patientManager, const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    string header, label;
    int count;

    if (!(file >> header))
    {
        if (file.eof() && !file.bad())
        {
            HashTable emptyTable(patientManager.patientTable.capacity);

            swap(patientManager.patientTable.table, emptyTable.table);
            swap(patientManager.patientTable.size, emptyTable.size);

            return true;
        }

        return false;
    }

    if (header != "MEDIASSIST_PATIENTS_V1")
    {
        return false;
    }

    if (!(file >> label >> count) || label != "PatientCount" || count < 0)
    {
        return false;
    }

    struct PatientData
    {
        int id;
        string name;
        int age;
        string gender;
        string phone;
        string address;
        double height;
        double weight;
    };

    vector<PatientData> loadedData;
    int highestID = 0;

    for (int i = 0; i < count; i++)
    {
        PatientData data;

        if (!(file >> label >> data.id) || label != "PatientID" || data.id <= 0)
        {
            return false;
        }

        if (!(file >> label >> quoted(data.name)) || label != "Name")
        {
            return false;
        }

        if (!(file >> label >> data.age) || label != "Age")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.gender)) || label != "Gender")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.phone)) || label != "Phone")
        {
            return false;
        }

        if (!(file >> label >> quoted(data.address)) || label != "Address")
        {
            return false;
        }

        if (!(file >> label >> data.height) || label != "Height")
        {
            return false;
        }

        if (!(file >> label >> data.weight) || label != "Weight")
        {
            return false;
        }

        // Check for duplicate patient IDs
        for (size_t j = 0; j < loadedData.size(); j++)
        {
            if (loadedData[j].id == data.id)
            {
                return false;
            }
        }

        if (data.id > highestID)
        {
            highestID = data.id;
        }

        loadedData.push_back(data);
    }

    HashTable loadedTable(patientManager.patientTable.capacity);
    int oldCounter = Patient::counter;

    for (size_t i = 0; i < loadedData.size(); i++)
    {
        Patient patient(loadedData[i].name, loadedData[i].age, loadedData[i].gender,
            loadedData[i].phone, loadedData[i].address, loadedData[i].height, loadedData[i].weight);

        patient.patientID = loadedData[i].id;

        if (!loadedTable.insert(patient))
        {
            Patient::counter = oldCounter;
            return false;
        }
    }

    swap(patientManager.patientTable.table, loadedTable.table);
    swap(patientManager.patientTable.size, loadedTable.size);

    Patient::counter = oldCounter;

    if (highestID >= Patient::counter)
    {
        Patient::counter = highestID + 1;
    }

    return true;
}


// ---------------- APPOINTMENT FILE OPERATIONS ----------------

// Save all appointment details in the file
bool FileManager::saveAppointments(const AppointmentManager& appointmentManager, const string& filename)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    vector<BST::Node*> appointments;
    vector<BST::Node*> stack;

    BST::Node* current = appointmentManager.appointmentTree.root;

    // Traverse the BST in chronological order
    while (current != NULL || !stack.empty())
    {
        while (current != NULL)
        {
            stack.push_back(current);
            current = current->left;
        }

        current = stack.back();
        stack.pop_back();

        appointments.push_back(current);
        current = current->right;
    }

    file << "MEDIASSIST_APPOINTMENTS_V2" << endl;
    file << "AppointmentCount " << appointments.size() << endl;

    for (size_t i = 0; i < appointments.size(); i++)
    {
        const Appointment& appointment = appointments[i]->appointment;

        file << endl;
        file << "AppointmentID " << appointment.appointmentID << endl;
        file << "PatientID " << appointment.patientID << endl;
        file << "DepartmentID " << appointment.departmentID << endl;
        file << "DoctorID " << appointment.doctorID << endl;
        file << "Date " << quoted(appointment.appointmentDate) << endl;
        file << "Time " << quoted(appointment.appointmentTime) << endl;
        file << "Status " << quoted(appointment.status) << endl;
        file << "Verdict " << quoted(appointment.verdict) << endl;
        file << "SymptomCount " << appointment.symptoms.size() << endl;

        for (size_t j = 0; j < appointment.symptoms.size(); j++)
        {
            file << "Symptom " << static_cast<int>(appointment.symptoms[j]) << endl;
        }
    }

    file.close();
    return !file.fail();
}


// Load all appointment details from the file
bool FileManager::loadAppointments(AppointmentManager& appointmentManager, const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    string header, label;
    int count;

    if (!(file >> header))
    {
        if (file.eof() && !file.bad())
        {
            BST emptyTree;
            swap(appointmentManager.appointmentTree.root, emptyTree.root);

            return true;
        }

        return false;
    }

    if (header != "MEDIASSIST_APPOINTMENTS_V1" && header != "MEDIASSIST_APPOINTMENTS_V2")
    {
        return false;
    }

    bool isV2 = (header == "MEDIASSIST_APPOINTMENTS_V2");

    if (!(file >> label >> count) || label != "AppointmentCount" || count < 0)
    {
        return false;
    }

    struct AppointmentData
    {
        int id;
        int patientID;
        int departmentID;
        int doctorID = -1;
        string date;
        string time;
        string status;
        string verdict = "No Verdict";
        vector<Symptom> symptoms;
    };

    vector<AppointmentData> loadedData;
    int highestID = 0;

    for (int i = 0; i < count; i++)
    {
        AppointmentData data;
        int symptomCount;

        if (!(file >> label >> data.id) || label != "AppointmentID" || data.id <= 0)
        {
            return false;
        }

        if (!(file >> label >> data.patientID) || label != "PatientID" || data.patientID <= 0)
        {
            return false;
        }

        if (!(file >> label >> data.departmentID) || label != "DepartmentID" || data.departmentID <= 0)
        {
            return false;
        }

        if (!(file >> label))
        {
            return false;
        }

        // Accept optional DoctorID so older appointment files without it still load
        if (label == "DoctorID")
        {
            if (!(file >> data.doctorID) || data.doctorID == 0 || data.doctorID < -1)
            {
                return false;
            }

            if (!(file >> label))
            {
                return false;
            }
        }

        if (label != "Date" || !(file >> quoted(data.date)) || !isValidDate(data.date))
        {
            return false;
        }

        if (!(file >> label >> quoted(data.time)) || label != "Time" || !isValidTime(data.time))
        {
            return false;
        }

        if (!(file >> label >> quoted(data.status)) || label != "Status")
        {
            return false;
        }

        if (data.status != "Scheduled" && data.status != "Waiting" &&
            data.status != "Assigned" && data.status != "Completed" &&
            data.status != "Cancelled")
        {
            return false;
        }

        if (data.status == "Assigned" && data.doctorID <= 0)
        {
            return false;
        }

        // V2 files store Verdict; normalize any legacy "/0" default to "No Verdict"
        if (isV2)
        {
            if (!(file >> label >> quoted(data.verdict)) || label != "Verdict" || data.verdict.empty())
            {
                return false;
            }

            if (data.verdict == "/0")
            {
                data.verdict = "No Verdict";
            }

            if (data.status == "Completed" && !Appointment::isValidVerdict(data.verdict))
            {
                return false;
            }

            if (data.status != "Completed" && data.verdict != "No Verdict")
            {
                return false;
            }
        }

        if (!(file >> label >> symptomCount) || label != "SymptomCount" || symptomCount < 0)
        {
            return false;
        }

        for (int j = 0; j < symptomCount; j++)
        {
            int symptomValue;

            if (!(file >> label >> symptomValue) || label != "Symptom" ||
                symptomValue < 0 || symptomValue > static_cast<int>(Symptom::SuspectedFracture))
            {
                return false;
            }

            Symptom symptom = static_cast<Symptom>(symptomValue);

            // Check for duplicate symptoms
            for (size_t k = 0; k < data.symptoms.size(); k++)
            {
                if (data.symptoms[k] == symptom)
                {
                    return false;
                }
            }

            data.symptoms.push_back(symptom);
        }

        // Check for duplicate appointment IDs
        for (size_t j = 0; j < loadedData.size(); j++)
        {
            if (loadedData[j].id == data.id)
            {
                return false;
            }
        }

        if (data.id > highestID)
        {
            highestID = data.id;
        }

        loadedData.push_back(data);
    }

    BST loadedTree;
    int oldCounter = Appointment::counter;

    for (size_t i = 0; i < loadedData.size(); i++)
    {
        Appointment appointment(loadedData[i].patientID, loadedData[i].departmentID,
            loadedData[i].symptoms, loadedData[i].date, loadedData[i].time, loadedData[i].status, loadedData[i].doctorID, loadedData[i].verdict);

        appointment.appointmentID = loadedData[i].id;

        loadedTree.insert(appointment);
    }

    swap(appointmentManager.appointmentTree.root, loadedTree.root);

    Appointment::counter = oldCounter;

    if (highestID >= Appointment::counter)
    {
        Appointment::counter = highestID + 1;
    }

    return true;
}

// ---------------- TRIAGE FILE OPERATIONS ----------------

// Save all department waiting lists in the file
bool FileManager::saveTriage(const TriageManager& triageManager, const string& filename)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    int departmentCount = 0;
    TriageManager::Node* currentDepartment = triageManager.head;

    // Count all departments
    while (currentDepartment != NULL)
    {
        departmentCount++;
        currentDepartment = currentDepartment->next;
    }

    file << "MEDIASSIST_TRIAGE_V1" << endl;
    file << "DepartmentCount " << departmentCount << endl;
    file << "ArrivalCounter " << MaxHeap::arrivalCounter << endl;

    currentDepartment = triageManager.head;

    while (currentDepartment != NULL)
    {
        file << endl;
        file << "DepartmentID " << currentDepartment->departmentID << endl;

        // Save the routine Queue in FIFO order
        file << "RoutineCount " << currentDepartment->routineQueue.size << endl;

        Queue::Node* currentQueue = currentDepartment->routineQueue.frontNode;

        while (currentQueue != NULL)
        {
            file << "RoutineAppointment " << currentQueue->appointmentID << " " << currentQueue->triageScore << endl;
            currentQueue = currentQueue->next;
        }

        // Save the urgent MaxHeap
        file << "UrgentCount " << currentDepartment->urgentHeap.size << endl;

        for (int i = 0; i < currentDepartment->urgentHeap.size; i++)
        {
            file << "UrgentAppointment " << currentDepartment->urgentHeap.heap[i].appointmentID << " " << currentDepartment->urgentHeap.heap[i].triageScore << " " << currentDepartment->urgentHeap.heap[i].arrivalNumber << endl;
        }

        currentDepartment = currentDepartment->next;
    }

    file.close();
    return !file.fail();
}


// Load all department waiting lists from the file
bool FileManager::loadTriage(TriageManager& triageManager, const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    string header, label;
    int departmentCount, savedArrivalCounter;

    if (!(file >> header))
    {
        if (file.eof() && !file.bad())
        {
            TriageManager emptyTriage(triageManager.heapCapacity);
            swap(triageManager.head, emptyTriage.head);
            MaxHeap::arrivalCounter = 0;
            return true;
        }

        return false;
    }

    if (header != "MEDIASSIST_TRIAGE_V1")
    {
        return false;
    }

    if (!(file >> label >> departmentCount) || label != "DepartmentCount" || departmentCount < 0)
    {
        return false;
    }

    if (!(file >> label >> savedArrivalCounter) || label != "ArrivalCounter" || savedArrivalCounter < 0)
    {
        return false;
    }

    TriageManager loadedTriage(triageManager.heapCapacity);
    vector<int> usedArrivalNumbers;
    int highestArrivalNumber = -1;

    for (int i = 0; i < departmentCount; i++)
    {
        int departmentID;
        int routineCount, urgentCount;

        if (!(file >> label >> departmentID) || label != "DepartmentID" || departmentID <= 0)
        {
            return false;
        }

        if (loadedTriage.findDepartment(departmentID) != NULL)
        {
            return false;
        }

        // Create the department's waiting lists
        TriageManager::Node* department = new TriageManager::Node(departmentID, loadedTriage.heapCapacity);

        if (loadedTriage.head == NULL)
        {
            loadedTriage.head = department;
        }
        else
        {
            TriageManager::Node* last = loadedTriage.head;

            while (last->next != NULL)
            {
                last = last->next;
            }

            last->next = department;
        }

        if (!(file >> label >> routineCount) || label != "RoutineCount" || routineCount < 0)
        {
            return false;
        }

        // Restore the routine Queue in FIFO order
        for (int j = 0; j < routineCount; j++)
        {
            int appointmentID, triageScore;

            if (!(file >> label >> appointmentID >> triageScore) || label != "RoutineAppointment" || appointmentID <= 0 || triageScore <= 0)
            {
                return false;
            }

            if (determinePriority(triageScore) != Priority::Routine || loadedTriage.appointmentExists(appointmentID))
            {
                return false;
            }

            Queue::Node* newNode = new Queue::Node(appointmentID, triageScore);

            if (department->routineQueue.frontNode == NULL)
            {
                department->routineQueue.frontNode = newNode;
                department->routineQueue.rearNode = newNode;
            }
            else
            {
                department->routineQueue.rearNode->next = newNode;
                department->routineQueue.rearNode = newNode;
            }

            department->routineQueue.size++;
        }

        if (!(file >> label >> urgentCount) || label != "UrgentCount" || urgentCount < 0 || urgentCount > department->urgentHeap.capacity)
        {
            return false;
        }

        // Restore urgent appointments and their arrival numbers
        for (int j = 0; j < urgentCount; j++)
        {
            int appointmentID, triageScore, arrivalNumber;

            if (!(file >> label >> appointmentID >> triageScore >> arrivalNumber) || label != "UrgentAppointment" || appointmentID <= 0 || triageScore <= 0 || arrivalNumber < 0)
            {
                return false;
            }

            if (determinePriority(triageScore) != Priority::Urgent || loadedTriage.appointmentExists(appointmentID))
            {
                return false;
            }

            // Arrival numbers must be unique
            for (size_t k = 0; k < usedArrivalNumbers.size(); k++)
            {
                if (usedArrivalNumbers[k] == arrivalNumber)
                {
                    return false;
                }
            }

            usedArrivalNumbers.push_back(arrivalNumber);

            if (arrivalNumber > highestArrivalNumber)
            {
                highestArrivalNumber = arrivalNumber;
            }

            MaxHeap::Node& newNode = department->urgentHeap.heap[j];

            newNode.appointmentID = appointmentID;
            newNode.triageScore = triageScore;
            newNode.arrivalNumber = arrivalNumber;

            department->urgentHeap.size++;
        }

        // Restore the MaxHeap property
        for (int j = department->urgentHeap.size / 2 - 1; j >= 0; j--)
        {
            department->urgentHeap.heapifyDown(j);
        }
    }

    int nextArrivalNumber = savedArrivalCounter;

    if (highestArrivalNumber >= nextArrivalNumber)
    {
        nextArrivalNumber = highestArrivalNumber + 1;
    }

    // Replace the old waiting lists after successful loading
    swap(triageManager.head, loadedTriage.head);
    MaxHeap::arrivalCounter = nextArrivalNumber;

    return true;
}


// ---------------- SAVE AND LOAD ALL HOSPITAL DATA ----------------

// Save all directed department connections to file
bool FileManager::saveDepartmentConnections(const DepartmentManager& departmentManager, const string& filename)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    int connectionCount = 0;
    const auto& adjacencyList = departmentManager.departmentGraph.adjacencyList;

    for (size_t i = 0; i < adjacencyList.size(); i++)
    {
        connectionCount += static_cast<int>(adjacencyList[i].neighbors.size());
    }

    file << "MEDIASSIST_DEPARTMENT_CONNECTIONS_V1" << endl;
    file << "ConnectionCount " << connectionCount << endl;

    for (size_t i = 0; i < adjacencyList.size(); i++)
    {
        int sourceID = adjacencyList[i].id;
        const vector<int>& neighbors = adjacencyList[i].neighbors;

        for (size_t j = 0; j < neighbors.size(); j++)
        {
            file << endl;
            file << "Connection " << sourceID << " " << neighbors[j] << endl;
        }
    }

    file.close();
    return !file.fail();
}


// Load all directed department connections from file
bool FileManager::loadDepartmentConnections(DepartmentManager& departmentManager, const string& filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    string header, label;
    int count;

    if (!(file >> header))
    {
        if (file.eof() && !file.bad())
        {
            departmentManager.departmentGraph = Graph();
            departmentManager.rebuildDepartmentGraph();
            return true;
        }

        return false;
    }

    if (header != "MEDIASSIST_DEPARTMENT_CONNECTIONS_V1")
    {
        return false;
    }

    if (!(file >> label >> count) || label != "ConnectionCount" || count < 0)
    {
        return false;
    }

    vector<pair<int, int>> loadedConnections;

    for (int i = 0; i < count; i++)
    {
        int sourceID, destinationID;

        if (!(file >> label >> sourceID >> destinationID) || label != "Connection" || sourceID <= 0 || destinationID <= 0)
        {
            return false;
        }

        loadedConnections.push_back({ sourceID, destinationID });
    }

    departmentManager.departmentGraph = Graph();
    departmentManager.rebuildDepartmentGraph();

    for (size_t i = 0; i < loadedConnections.size(); i++)
    {
        int sourceID = loadedConnections[i].first;
        int destinationID = loadedConnections[i].second;

        // Ignore connections referencing nonexistent departments
        if (departmentManager.departmentExists(sourceID) && departmentManager.departmentExists(destinationID))
        {
            departmentManager.departmentGraph.addEdge(sourceID, destinationID);
        }
    }

    return true;
}


// Save all patients, departments, doctors, appointments and waiting lists
bool FileManager::saveAll(const PatientManager& patientManager, const DepartmentManager& departmentManager, const DoctorManager& doctorManager, const AppointmentManager& appointmentManager, const TriageManager& triageManager)
{
    if (!savePatients(patientManager))
    {
        return false;
    }

    if (!saveDepartments(departmentManager))
    {
        return false;
    }

    if (!saveDepartmentConnections(departmentManager))
    {
        return false;
    }

    if (!saveDoctors(doctorManager))
    {
        return false;
    }

    if (!saveAppointments(appointmentManager))
    {
        return false;
    }

    if (!saveTriage(triageManager))
    {
        return false;
    }

    return true;
}


// Load all hospital data
bool FileManager::loadAll(PatientManager& patientManager, DepartmentManager& departmentManager, DoctorManager& doctorManager, AppointmentManager& appointmentManager, TriageManager& triageManager)
{
    int oldPatientCounter = Patient::counter;
    int oldDepartmentCounter = Department::counter;
    int oldDoctorCounter = Doctor::counter;
    int oldAppointmentCounter = Appointment::counter;
    int oldArrivalCounter = MaxHeap::arrivalCounter;

    PatientManager tempPatients(patientManager.patientTable.capacity);
    DepartmentManager tempDepartments;
    DoctorManager tempDoctors;
    AppointmentManager tempAppointments;
    TriageManager tempTriage(triageManager.heapCapacity);

    bool patientsLoaded = loadPatients(tempPatients);
    bool departmentsLoaded = loadDepartments(tempDepartments);
    bool doctorsLoaded = loadDoctors(tempDoctors);
    bool appointmentsLoaded = loadAppointments(tempAppointments);
    bool triageLoaded = loadTriage(tempTriage);

    if (!patientsLoaded || !departmentsLoaded || !doctorsLoaded || !appointmentsLoaded || !triageLoaded)
    {
        Patient::counter = oldPatientCounter;
        Department::counter = oldDepartmentCounter;
        Doctor::counter = oldDoctorCounter;
        Appointment::counter = oldAppointmentCounter;
        MaxHeap::arrivalCounter = oldArrivalCounter;

        return false;
    }

    ifstream connectionsFile("Data/department_connections.txt");
    bool connectionsFileExists = connectionsFile.is_open();
    connectionsFile.close();

    if (connectionsFileExists && !loadDepartmentConnections(tempDepartments))
    {
        Patient::counter = oldPatientCounter;
        Department::counter = oldDepartmentCounter;
        Doctor::counter = oldDoctorCounter;
        Appointment::counter = oldAppointmentCounter;
        MaxHeap::arrivalCounter = oldArrivalCounter;

        return false;
    }

    // Check doctor and department relationships
    for (size_t i = 0; i < tempDoctors.doctors.size(); i++)
    {
        const Doctor& doctor = tempDoctors.doctors[i];
        bool departmentFound = false;
        bool doctorListed = false;

        for (size_t j = 0; j < tempDepartments.departments.size(); j++)
        {
            const Department& department = tempDepartments.departments[j];

            if (department.departmentId == doctor.departmentId)
            {
                departmentFound = true;

                for (size_t k = 0; k < department.doctorIds.size(); k++)
                {
                    if (department.doctorIds[k] == doctor.doctorId)
                    {
                        doctorListed = true;
                        break;
                    }
                }

                break;
            }
        }

        if (!departmentFound || !doctorListed)
        {
            cout << "ERROR: Doctor-Department relationship!" << endl;

            Patient::counter = oldPatientCounter;
            Department::counter = oldDepartmentCounter;
            Doctor::counter = oldDoctorCounter;
            Appointment::counter = oldAppointmentCounter;
            MaxHeap::arrivalCounter = oldArrivalCounter;

            return false;
        }
    }

    // Check whether all department doctor IDs belong to doctors
    for (size_t i = 0; i < tempDepartments.departments.size(); i++)
    {
        const Department& department = tempDepartments.departments[i];

        for (size_t j = 0; j < department.doctorIds.size(); j++)
        {
            bool doctorFound = false;

            for (size_t k = 0; k < tempDoctors.doctors.size(); k++)
            {
                if (tempDoctors.doctors[k].doctorId == department.doctorIds[j] && tempDoctors.doctors[k].departmentId == department.departmentId)
                {
                    doctorFound = true;
                    break;
                }
            }

            if (!doctorFound)
            {
                cout << "ERROR: Department-Doctor relationship!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }
        }
    }

    // Add waiting lists for departments that do not have saved triage entries yet
    for (size_t i = 0; i < tempDepartments.departments.size(); i++)
    {
        int departmentID = tempDepartments.departments[i].departmentId;

        if (tempTriage.findDepartment(departmentID) == NULL)
        {
            tempTriage.addDepartment(departmentID);
        }
    }

    // Check that every saved triage department exists
    TriageManager::Node* currentDepartment = tempTriage.head;

    while (currentDepartment != NULL)
    {
        bool departmentFound = false;

        for (size_t i = 0; i < tempDepartments.departments.size(); i++)
        {
            if (tempDepartments.departments[i].departmentId == currentDepartment->departmentID)
            {
                departmentFound = true;
                break;
            }
        }

        if (!departmentFound)
        {
            cout << "ERROR: Triage department not found!" << endl;

            Patient::counter = oldPatientCounter;
            Department::counter = oldDepartmentCounter;
            Doctor::counter = oldDoctorCounter;
            Appointment::counter = oldAppointmentCounter;
            MaxHeap::arrivalCounter = oldArrivalCounter;

            return false;
        }

        currentDepartment = currentDepartment->next;
    }

    // Check appointment references and waiting-list entries
    vector<BST::Node*> appointmentStack;
    BST::Node* currentAppointment = tempAppointments.appointmentTree.root;

    while (currentAppointment != NULL || !appointmentStack.empty())
    {
        while (currentAppointment != NULL)
        {
            appointmentStack.push_back(currentAppointment);
            currentAppointment = currentAppointment->left;
        }

        currentAppointment = appointmentStack.back();
        appointmentStack.pop_back();

        const Appointment& appointment = currentAppointment->appointment;

        if (tempPatients.patientTable.search(appointment.patientID) == NULL)
        {
            cout << "ERROR: Appointment patient not found!" << endl;

            Patient::counter = oldPatientCounter;
            Department::counter = oldDepartmentCounter;
            Doctor::counter = oldDoctorCounter;
            Appointment::counter = oldAppointmentCounter;
            MaxHeap::arrivalCounter = oldArrivalCounter;

            return false;
        }

        bool departmentFound = false;

        for (size_t i = 0; i < tempDepartments.departments.size(); i++)
        {
            if (tempDepartments.departments[i].departmentId == appointment.departmentID)
            {
                departmentFound = true;
                break;
            }
        }

        if (!departmentFound)
        {
            cout << "ERROR: Appointment department not found!" << endl;

            Patient::counter = oldPatientCounter;
            Department::counter = oldDepartmentCounter;
            Doctor::counter = oldDoctorCounter;
            Appointment::counter = oldAppointmentCounter;
            MaxHeap::arrivalCounter = oldArrivalCounter;

            return false;
        }

        // Validate appointment doctor reference and status-specific doctorID rules
        if (appointment.status == "Assigned")
        {
            Doctor* doctor = tempDoctors.searchDoctor(appointment.doctorID);
            if (appointment.doctorID <= 0 || doctor == NULL)
            {
                cout << "ERROR: Assigned appointment doctor not found!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }

            if (doctor->isAvailable())
            {
                cout << "ERROR: Assigned doctor is marked available!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }
        }
        else if (appointment.status == "Completed")
        {
            if (appointment.doctorID <= 0)
            {
                cout << "ERROR: Completed appointment missing doctor!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }
        }
        else
        {
            if (appointment.doctorID != -1)
            {
                cout << "ERROR: Non-assigned appointment has a doctor!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }
        }

        // Every Waiting appointment must appear in a department waiting list
        if (appointment.status == "Waiting" && !tempTriage.appointmentExists(appointment.appointmentID))
        {
            cout << "ERROR: Waiting appointment missing from waiting lists!" << endl;

            Patient::counter = oldPatientCounter;
            Department::counter = oldDepartmentCounter;
            Doctor::counter = oldDoctorCounter;
            Appointment::counter = oldAppointmentCounter;
            MaxHeap::arrivalCounter = oldArrivalCounter;

            return false;
        }

        currentAppointment = currentAppointment->right;
    }

    // Check doctor availability consistency against active Assigned appointments
    for (size_t i = 0; i < tempDoctors.doctors.size(); i++)
    {
        const Doctor& doctor = tempDoctors.doctors[i];
        bool hasAssigned = tempAppointments.hasAssignedAppointments(doctor.doctorId);

        if (!hasAssigned && !doctor.availability)
        {
            cout << "ERROR: Unavailable doctor has no assigned appointment!" << endl;

            Patient::counter = oldPatientCounter;
            Department::counter = oldDepartmentCounter;
            Doctor::counter = oldDoctorCounter;
            Appointment::counter = oldAppointmentCounter;
            MaxHeap::arrivalCounter = oldArrivalCounter;

            return false;
        }
    }

    currentDepartment = tempTriage.head;

    while (currentDepartment != NULL)
    {
        Queue::Node* currentRoutine = currentDepartment->routineQueue.frontNode;

        while (currentRoutine != NULL)
        {
            Appointment* appointment = tempAppointments.appointmentTree.search(currentRoutine->appointmentID);

            if (appointment == NULL || appointment->departmentID != currentDepartment->departmentID || appointment->status != "Waiting")
            {
                cout << "ERROR: Invalid routine appointment!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }

            currentRoutine = currentRoutine->next;
        }

        for (int i = 0; i < currentDepartment->urgentHeap.size; i++)
        {
            Appointment* appointment = tempAppointments.appointmentTree.search(currentDepartment->urgentHeap.heap[i].appointmentID);

            if (appointment == NULL || appointment->departmentID != currentDepartment->departmentID || appointment->status != "Waiting")
            {
                cout << "ERROR: Invalid urgent appointment!" << endl;

                Patient::counter = oldPatientCounter;
                Department::counter = oldDepartmentCounter;
                Doctor::counter = oldDoctorCounter;
                Appointment::counter = oldAppointmentCounter;
                MaxHeap::arrivalCounter = oldArrivalCounter;

                return false;
            }
        }

        currentDepartment = currentDepartment->next;
    }

    // Replace the existing data after all files and relationships are valid
    swap(patientManager.patientTable.table, tempPatients.patientTable.table);
    swap(patientManager.patientTable.size, tempPatients.patientTable.size);

    departmentManager.departments.swap(tempDepartments.departments);
    swap(departmentManager.departmentGraph, tempDepartments.departmentGraph);
    departmentManager.rebuildDepartmentGraph();
    doctorManager.doctors.swap(tempDoctors.doctors);

    swap(appointmentManager.appointmentTree.root, tempAppointments.appointmentTree.root);
    swap(triageManager.head, tempTriage.head);

    return true;
}

