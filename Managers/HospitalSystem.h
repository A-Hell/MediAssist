#pragma once

#include "Common.h"

#include "PatientManager.h"
#include "DoctorManager.h"
#include "DepartmentManager.h"
#include "AppointmentManager.h"
#include "TriageManager.h"
#include "Models/Symptoms.h"

struct WaitingAppointmentInfo
{
    int appointmentID = -1;
    int patientID = -1;
    string patientName = "Unknown";
    int departmentID = -1;
    string departmentName = "Unknown";
    int triageScore = 0;
    int arrivalOrder = 0;
    Priority priority = Priority::Routine;
    string appointmentDate = "N/A";
    string appointmentTime = "N/A";
    string status = "Unknown";
    bool appointmentFound = false;
    bool patientFound = false;
};

enum class AssignmentStatus
{
    Success,
    InvalidDepartment,
    EmptyWaitingList,
    AppointmentNotFound,
    PatientNotFound,
    AlreadyAssigned,
    InvalidAppointmentStatus,
    NoAvailableDoctor,
    Failed
};

struct DoctorAssignmentResult
{
    bool success = false;
    AssignmentStatus status = AssignmentStatus::Failed;
    string message = "";

    int appointmentID = -1;
    int patientID = -1;
    string patientName = "Unknown";
    int departmentID = -1;
    string departmentName = "Unknown";
    int triageScore = 0;
    int arrivalOrder = 0;
    Priority priority = Priority::Routine;

    int doctorID = -1;
    string doctorName = "Unassigned";
};

struct AssignedAppointmentInfo
{
    Appointment appointment;
    string patientName = "Unknown";
    string departmentName = "Unknown";
    bool patientFound = false;
};

enum class ConsultationStatus
{
    Success,
    DoctorNotFound,
    AppointmentNotFound,
    DoctorMismatch,
    InvalidAppointmentStatus,
    NoAssignedDoctor,
    DoctorAlreadyAvailable,
    InvalidVerdict,
    Failed
};

struct ConsultationResult
{
    bool success = false;
    ConsultationStatus status = ConsultationStatus::Failed;
    string message = "";

    int appointmentID = -1;
    int patientID = -1;
    string patientName = "Unknown";
    int departmentID = -1;
    string departmentName = "Unknown";
    int doctorID = -1;
    string doctorName = "Unknown";
    string verdict = "No Verdict";
};

enum class CheckInStatus
{
    Success,
    AppointmentNotFound,
    AlreadyCheckedIn,
    AlreadyAssigned,
    InvalidAppointmentStatus,
    DepartmentNotFound,
    InsertionFailed
};

struct CheckInResult
{
    bool success = false;
    CheckInStatus status = CheckInStatus::InsertionFailed;
    string message = "";

    int appointmentID = -1;
    int patientID = -1;
    string patientName = "Unknown";
    int departmentID = -1;
    string departmentName = "Unknown";
    int triageScore = 0;
    Priority priority = Priority::Routine;
};

class HospitalSystem
{
private:
    // Core managers
    PatientManager patientManager;
    DoctorManager doctorManager;
    DepartmentManager departmentManager;
    AppointmentManager appointmentManager;
    TriageManager triageManager;

public:
    // Constructor
    HospitalSystem(int patientCapacity = 25) : patientManager(patientCapacity), triageManager(patientCapacity) {}

    // ---------------- PATIENT OPERATIONS ----------------

    int registerPatient(
        string name,
        int age,
        string gender,
        string phone,
        string address,
        double height,
        double weight
    );

    const Patient* findPatient(int patientID);

    bool updatePatientName(int patientID, string name);
    bool updatePatientAge(int patientID, int age);
    bool updatePatientGender(int patientID, string gender);
    bool updatePatientPhone(int patientID, string phone);
    bool updatePatientAddress(int patientID, string address);
    bool updatePatientHeight(int patientID, double height);
    bool updatePatientWeight(int patientID, double weight);

    bool patientExists(int patientID);
    bool removePatient(int patientID);
    vector<Patient> getAllPatients() const;

    void displayAllPatients();

    // ---------------- DEPARTMENT OPERATIONS ----------------

    int createDepartment(
        const string& name,
        const string& description,
        const string& location
    );

    Department* findDepartment(int departmentID);
    bool removeDepartment(int departmentID);
    bool departmentExists(int departmentID);

    // Department update operations
    bool updateDepartmentName(int departmentID, const string& newName);
    bool updateDepartmentDescription(int departmentID, const string& newDescription);
    bool updateDepartmentLocation(int departmentID, const string& newLocation);

    // Department doctor management
    bool addDoctorToDepartment(int departmentID, int doctorID);
    bool removeDoctorFromDepartment(int departmentID, int doctorID);
    bool isDoctorFromDepartment(int departmentID, int doctorID);
    int findDoctorsDepartment(int doctorID);

    // Data retrieval for Interfaces
    vector<pair<int, string>> getAllDepartmentsIdName();
    vector<Department*> getAllDepartments();

    // Department Display operations
    void displayAllDepartments();
    void displayDepartmentDoctors(int departmentID);

    // Department Graph operations
    bool addDepartmentConnection(int sourceDepartmentID, int destinationDepartmentID);
    bool removeDepartmentConnection(int sourceDepartmentID, int destinationDepartmentID);
    vector<int> getConnectedDepartments(int departmentID) const;
    void displayDepartmentGraph() const;
    vector<int> getDepartmentBFS(int startDepartmentID) const;
    vector<int> getDepartmentDFS(int startDepartmentID) const;

    // ---------------- DOCTOR OPERATIONS ----------------

    int registerDoctor(
        int departmentID,
        const string& name,
        const string& phone,
        const string& specialization,
        bool availability = true
    );

    bool removeDoctor(int doctorID);
    bool doctorExists(int doctorID);
    Doctor* findDoctor(int doctorID);

    // Doctor update operations
    bool updateDoctorDepartment(int doctorID, int newDepartmentID);
    bool updateDoctorName(int doctorID, const string& newName);
    bool updateDoctorPhone(int doctorID, const string& newPhone);
    bool updateDoctorSpecialization(int doctorID, const string& newSpecialization);
    bool updateDoctorAvailability(int doctorID, bool newAvailability);

    // Doctor Display operations
    void displayAllDoctors();
    void displayAvailableDoctors();
    void displayDoctorsByDepartment(int departmentID);
    vector<Doctor> getAllDoctors() const;

    // ---------------- APPOINTMENT OPERATIONS ----------------

    int createAppointment(
        int patientID,
        int departmentID,
        const vector<Symptom>& symptoms,
        const string& date,
        const string& time
    );

    const Appointment* findAppointment(int appointmentID);

    // Appointment update operations
    bool updateAppointmentDate(int appointmentID, const string& newDate);
    bool updateAppointmentTime(int appointmentID, const string& newTime);

    bool addSymptomToAppointment(int appointmentID, Symptom symptom);
    bool removeSymptomFromAppointment(int appointmentID, Symptom symptom);

    // Appointment status management
    bool cancelAppointment(int appointmentID);
    bool completeAppointment(int appointmentID, const string& verdict);
    bool setAppointmentWaiting(int appointmentID);
    bool checkInAppointment(int appointmentID, CheckInResult& result);

    // Consultation management
    bool getAssignedAppointmentsForDoctor(int doctorID, vector<AssignedAppointmentInfo>& outList);
    bool completeConsultation(int appointmentID, const string& verdict, ConsultationResult& result);
    bool completeConsultation(int doctorID, int appointmentID, const string& verdict, ConsultationResult& result);

    void displayAllAppointments();
    vector<Appointment> getAllAppointments() const;
    vector<Appointment> getPatientAppointmentHistory(int patientID) const;
    // ---------------- TRIAGE OPERATIONS ----------------

    // Waiting-list structured queries and safe retrieval
    bool getRoutineWaitingList(int departmentID, vector<WaitingAppointmentInfo>& outList);
    bool getUrgentWaitingList(int departmentID, vector<WaitingAppointmentInfo>& outList);
    bool peekNextWaitingAppointment(int departmentID, WaitingAppointmentInfo& outInfo, bool& hasWaiting);
    bool extractNextWaitingAppointment(int departmentID, WaitingAppointmentInfo& outInfo, bool& hasWaiting);
    bool assignNextPatient(int departmentID, DoctorAssignmentResult& result);


    WaitingAppointmentInfo buildWaitingAppointmentInfo(const TriageEntry& entry, int departmentID, const string& departmentName);
    bool getWaitingListByPriority(int departmentID, Priority priority, vector<WaitingAppointmentInfo>& outList);
    bool retrieveNextWaitingAppointment(int departmentID, bool removeEntry, WaitingAppointmentInfo& outInfo, bool& hasWaiting);
    bool completeConsultationInternal(int expectedDoctorID, int appointmentID, const string& verdict, ConsultationResult& result);

    // Waiting-list display operations
    bool displayWaitingLists(int departmentID) const;
    void displayAllWaitingLists() const;

    // ---------------- SYMPTOM OPERATIONS ----------------

    vector<Symptom> getAvailableSymptoms(const string& departmentName); // Wrapper for CLI
    string symptomToString(Symptom symptom); // Wrapper for CLI

    // ---------------- FILE OPERATIONS ----------------

    bool saveHospitalData();
    bool loadHospitalData();

    // ---------------- REPORTS AND STATISTICS ----------------

    void displayReportsAndStatistics();

    // ---------------- DSA VISUALIZATION SNAPSHOTS ----------------

    vector<vector<Patient>> getPatientHashBuckets() const;
    int getPatientHashCapacity() const;
    vector<BST::NodeSnapshot> getAppointmentBstSnapshot() const;
    bool getUrgentHeapArray(int departmentID, vector<TriageEntry>& outEntries) const;
};