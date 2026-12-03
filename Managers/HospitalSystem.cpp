#include "HospitalSystem.h"
#include "../Storage/FileManager.h"
#include <fstream>
#include <iomanip>
// ---------------- PATIENT OPERATIONS ----------------

int HospitalSystem::registerPatient(string name, int age, string gender, string phone, string address, double height, double weight)
{
    return patientManager.registerPatient(name, age, gender, phone, address, height, weight);
}

const Patient* HospitalSystem::findPatient(int patientID)
{
    return patientManager.searchPatient(patientID);
}

bool HospitalSystem::updatePatientName(int patientID, string name)
{
    return patientManager.updateName(patientID, name);
}

bool HospitalSystem::updatePatientAge(int patientID, int age)
{
    return patientManager.updateAge(patientID, age);
}

bool HospitalSystem::updatePatientGender(int patientID, string gender)
{
    return patientManager.updateGender(patientID, gender);
}

bool HospitalSystem::updatePatientPhone(int patientID, string phone)
{
    return patientManager.updatePhone(patientID, phone);
}

bool HospitalSystem::updatePatientAddress(int patientID, string address)
{
    return patientManager.updateAddress(patientID, address);
}

bool HospitalSystem::updatePatientHeight(int patientID, double height)
{
    return patientManager.updateHeight(patientID, height);
}

bool HospitalSystem::updatePatientWeight(int patientID, double weight)
{
    return patientManager.updateWeight(patientID, weight);
}

bool HospitalSystem::removePatient(int patientID)
{
    if (appointmentManager.hasAppointmentsForPatient(patientID))
    {
        cout << RED << "Error: Cannot remove patient ID " << patientID
            << " because they are referenced by existing appointments." << RESET << endl;
        return false;
    }

    return patientManager.removePatient(patientID);
}

void HospitalSystem::displayAllPatients()
{
    patientManager.displayPatients();
}

vector<Patient> HospitalSystem::getAllPatients() const
{
    return patientManager.getAllPatients();
}

bool HospitalSystem::patientExists(int patientID)
{
    Patient* p = patientManager.searchPatient(patientID);
    if (p)
        return true;
    else
        return false;
}

// ---------------- DEPARTMENT OPERATIONS ----------------

int HospitalSystem::createDepartment(const string& name, const string& description, const string& location)
{
    int departmentID = departmentManager.createDepartment(name, description, location);
    if (departmentID == -1)
    {
        return -1;
    }

    // Roll back department creation if triage registration fails
    if (!triageManager.addDepartment(departmentID))
    {
        departmentManager.removeDepartment(departmentID);
        return -1;
    }

    return departmentID;
}

Department* HospitalSystem::findDepartment(int departmentID) {
    return departmentManager.searchDepartment(departmentID);
}


bool HospitalSystem::removeDepartment(int departmentID)
{
    Department* department = departmentManager.searchDepartment(departmentID);
    if (department == nullptr)
    {
        cout << RED << "Error: Department with ID " << departmentID << " not found." << RESET << endl;
        return false;
    }

    // Check all dependencies before modifying either manager
    if (!department->getDoctorIds().empty())
    {
        cout << RED << "Error: Cannot remove department ID " << departmentID
            << " because it still has registered doctors." << RESET << endl;
        return false;
    }

    if (appointmentManager.hasAppointmentsForDepartment(departmentID))
    {
        cout << RED << "Error: Cannot remove department ID " << departmentID
            << " because it is referenced by existing appointments." << RESET << endl;
        return false;
    }

    if (triageManager.hasWaitingAppointments(departmentID))
    {
        cout << RED << "Error: Cannot remove department ID " << departmentID
            << " because it still has waiting-list entries." << RESET << endl;
        return false;
    }

    bool triageExisted = triageManager.departmentExists(departmentID);
    if (triageExisted && !triageManager.removeDepartment(departmentID))
    {
        cout << RED << "Error: Failed to remove department ID " << departmentID
            << " from triage waiting lists." << RESET << endl;
        return false;
    }

    if (!departmentManager.removeDepartment(departmentID))
    {
        if (triageExisted)
        {
            triageManager.addDepartment(departmentID);
        }
        return false;
    }

    FileManager::saveDepartmentConnections(departmentManager);
    return true;
}

bool HospitalSystem::departmentExists(int departmentID) {
    return departmentManager.departmentExists(departmentID);
}

bool HospitalSystem::updateDepartmentName(int departmentID, const string& newName) {
    return departmentManager.updateDepartmentName(departmentID, newName);
}

bool HospitalSystem::updateDepartmentDescription(int departmentID, const string& newDescription) {
    return departmentManager.updateDepartmentDescription(departmentID, newDescription);
}

bool HospitalSystem::updateDepartmentLocation(int departmentID, const string& newLocation) {
    return departmentManager.updateDepartmentLocation(departmentID, newLocation);
}

bool HospitalSystem::addDoctorToDepartment(int departmentID, int doctorID) {
    return departmentManager.addDoctorToDepartment(departmentID, doctorID);
}

bool HospitalSystem::removeDoctorFromDepartment(int departmentID, int doctorID) {
    return departmentManager.removeDoctorFromDepartment(departmentID, doctorID);
}

bool HospitalSystem::isDoctorFromDepartment(int departmentID, int doctorID) {
    return departmentManager.isDoctorFromDepartment(departmentID, doctorID);
}

int HospitalSystem::findDoctorsDepartment(int doctorID) {
    return departmentManager.findDoctorsDepartment(doctorID);
}

vector<pair<int, string>> HospitalSystem::getAllDepartmentsIdName() {
    vector<Department*> departments = departmentManager.getAllDepartments();
    vector<pair<int, string>> idNamePairs;
    for (const auto& dept : departments) {
        idNamePairs.emplace_back(dept->getDepartmentId(), dept->getName());
    }
    return idNamePairs;
}

vector<Department*> HospitalSystem::getAllDepartments() {
    return departmentManager.getAllDepartments();
}

void HospitalSystem::displayAllDepartments() {
    departmentManager.displayDepartments();
}

void HospitalSystem::displayDepartmentDoctors(int departmentID) {
    departmentManager.displayDepartmentDoctors(departmentID);
}

bool HospitalSystem::addDepartmentConnection(int sourceDepartmentID, int destinationDepartmentID) {
    if (!departmentManager.addDepartmentConnection(sourceDepartmentID, destinationDepartmentID)) {
        return false;
    }

    return FileManager::saveDepartmentConnections(departmentManager);
}

bool HospitalSystem::removeDepartmentConnection(int sourceDepartmentID, int destinationDepartmentID) {
    if (!departmentManager.removeDepartmentConnection(sourceDepartmentID, destinationDepartmentID)) {
        return false;
    }

    return FileManager::saveDepartmentConnections(departmentManager);
}

vector<int> HospitalSystem::getConnectedDepartments(int departmentID) const {
    return departmentManager.getConnectedDepartments(departmentID);
}

void HospitalSystem::displayDepartmentGraph() const {
    departmentManager.displayDepartmentGraph();
}

vector<int> HospitalSystem::getDepartmentBFS(int startDepartmentID) const {
    return departmentManager.getDepartmentBFS(startDepartmentID);
}

vector<int> HospitalSystem::getDepartmentDFS(int startDepartmentID) const {
    return departmentManager.getDepartmentDFS(startDepartmentID);
}

// ---------------- DOCTOR OPERATIONS ----------------

int HospitalSystem::registerDoctor(int departmentID, const string& name, const string& phone, const string& specialization, bool availability) {
    if (!departmentManager.departmentExists(departmentID)) {
        return -1;
    }

    int ID = doctorManager.registerDoctor(departmentID, name, phone, specialization, availability);
    if (ID == -1) {
        return -1;
    }

    if (!departmentManager.addDoctorToDepartment(departmentID, ID)) {
        doctorManager.removeDoctor(ID);
        return -1;
    }

    return ID;
}

bool HospitalSystem::removeDoctor(int doctorID){
    if (!doctorManager.doctorExists(doctorID)) {
        return false;
    }

    // Prevent removing a doctor who still has active assigned appointments
    if (appointmentManager.hasAssignedAppointments(doctorID)) {
        return false;
    }

    int departmentID = departmentManager.findDoctorsDepartment(doctorID);
    if (departmentID != -1) {
        departmentManager.removeDoctorFromDepartment(departmentID, doctorID);
    }
    return doctorManager.removeDoctor(doctorID);
}

bool HospitalSystem::doctorExists(int doctorID) {
    return doctorManager.doctorExists(doctorID);
}

Doctor* HospitalSystem::findDoctor(int doctorID) {
    return doctorManager.searchDoctor(doctorID);
}

bool HospitalSystem::updateDoctorDepartment(int doctorID, int newDepartmentID) {
    Doctor* doctor = doctorManager.searchDoctor(doctorID);
    if (doctor == nullptr || !departmentManager.departmentExists(newDepartmentID)) {
        return false;
    }

    if (doctor->getDepartmentId() == newDepartmentID) {
        return false;
    }

    int oldDepartmentID = departmentManager.findDoctorsDepartment(doctorID);
    if (oldDepartmentID != -1 && !departmentManager.removeDoctorFromDepartment(oldDepartmentID, doctorID)) {
        return false;
    }

    if (!departmentManager.addDoctorToDepartment(newDepartmentID, doctorID)) {
        if (oldDepartmentID != -1) {
            departmentManager.addDoctorToDepartment(oldDepartmentID, doctorID);
        }
        return false;
    }

    if (!doctorManager.updateDoctorDepartment(doctorID, newDepartmentID)) {
        departmentManager.removeDoctorFromDepartment(newDepartmentID, doctorID);
        if (oldDepartmentID != -1) {
            departmentManager.addDoctorToDepartment(oldDepartmentID, doctorID);
        }
        return false;
    }

    return true;
}

bool HospitalSystem::updateDoctorName(int doctorID, const string& newName) {
    return doctorManager.updateDoctorName(doctorID, newName);
}

bool HospitalSystem::updateDoctorPhone(int doctorID, const string& newPhone) {
    return doctorManager.updateDoctorPhone(doctorID, newPhone);
}

bool HospitalSystem::updateDoctorSpecialization(int doctorID, const string& newSpecialization) {
    return doctorManager.updateDoctorSpecialization(doctorID, newSpecialization);
}

bool HospitalSystem::updateDoctorAvailability(int doctorID, bool newAvailability) {
    if (newAvailability && appointmentManager.hasAssignedAppointments(doctorID)) {
        return false;
    }
    return doctorManager.updateDoctorAvailability(doctorID, newAvailability);
}

void HospitalSystem::displayAllDoctors() {
    doctorManager.displayDoctors();
}

void HospitalSystem::displayAvailableDoctors() {
    doctorManager.displayAvailableDoctors();
}

void HospitalSystem::displayDoctorsByDepartment(int departmentID) {
    doctorManager.displayDoctorsByDepartment(departmentID);
}

vector<Doctor> HospitalSystem::getAllDoctors() const {
    return doctorManager.getAllDoctors();
}

// ---------------- APPOINTMENT OPERATIONS ----------------

int HospitalSystem::createAppointment(int patientID, int departmentID, const vector<Symptom>& symptoms, const string& date, const string& time) {
    if (patientManager.searchPatient(patientID) == nullptr) {
        return -1;
    }

    Department* department = departmentManager.searchDepartment(departmentID);
    if (department == nullptr) {
        return -1;
    }

    // Validate selected symptoms against the target department before creating
    if (!areSymptomsValid(department->getName(), symptoms)) {
        return -1;
    }

    return appointmentManager.createAppointment(patientID, departmentID, symptoms, date, time);
}

const Appointment* HospitalSystem::findAppointment(int appointmentID) {
    return appointmentManager.searchAppointment(appointmentID);
}

bool HospitalSystem::updateAppointmentDate(int appointmentID, const string& newDate) {
    return appointmentManager.updateAppointmentDate(appointmentID, newDate);
}

bool HospitalSystem::updateAppointmentTime(int appointmentID, const string& newTime) {
    return appointmentManager.updateAppointmentTime(appointmentID, newTime);
}


bool HospitalSystem::cancelAppointment(int appointmentID)
{
    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);

    if (appointment == NULL)
    {
        return false;
    }

    string currentStatus = appointment->getStatus();

    // Completed or already cancelled appointments cannot be cancelled
    if (currentStatus == "Completed" || currentStatus == "Cancelled")
    {
        return false;
    }

    // Cancel first, then remove from waiting list; revert status if removal fails
    if (currentStatus == "Waiting")
    {
        int departmentID = appointment->getDepartmentID();

        if (!appointmentManager.cancelAppointment(appointmentID))
        {
            return false;
        }

        if (!triageManager.removeAppointment(departmentID, appointmentID))
        {
            appointmentManager.revertCancellationToWaiting(appointmentID);
            return false;
        }

        return true;
    }

    // Release the assigned doctor when cancelling an Assigned appointment
    if (currentStatus == "Assigned")
    {
        if (!appointment->hasAssignedDoctor())
        {
            return false;
        }

        int doctorID = appointment->getDoctorID();
        Doctor* doctor = doctorManager.searchDoctor(doctorID);
        if (doctor == nullptr)
        {
            return false;
        }

        bool previousAvailability = doctor->isAvailable();
        if (!doctorManager.updateDoctorAvailability(doctorID, true))
        {
            return false;
        }

        if (!appointmentManager.cancelAppointment(appointmentID))
        {
            doctorManager.updateDoctorAvailability(doctorID, previousAvailability);
            return false;
        }

        return true;
    }

    return appointmentManager.cancelAppointment(appointmentID);
}


bool HospitalSystem::completeAppointment(int appointmentID, const string& verdict)
{
    ConsultationResult result;
    return completeConsultation(appointmentID, verdict, result);
}

bool HospitalSystem::getAssignedAppointmentsForDoctor(int doctorID, vector<AssignedAppointmentInfo>& outList)
{
    outList.clear();

    if (doctorManager.searchDoctor(doctorID) == nullptr)
    {
        return false;
    }

    vector<Appointment> assigned = appointmentManager.getAssignedAppointmentsForDoctor(doctorID);
    outList.reserve(assigned.size());

    for (size_t i = 0; i < assigned.size(); ++i)
    {
        AssignedAppointmentInfo info;
        info.appointment = assigned[i];

        Patient* patient = patientManager.searchPatient(assigned[i].getPatientID());
        if (patient != nullptr)
        {
            info.patientFound = true;
            info.patientName = patient->getName();
        }

        Department* department = departmentManager.searchDepartment(assigned[i].getDepartmentID());
        if (department != nullptr)
        {
            info.departmentName = department->getName();
        }

        outList.push_back(info);
    }

    return true;
}

bool HospitalSystem::completeConsultationInternal(int expectedDoctorID, int appointmentID, const string& verdict, ConsultationResult& result)
{
    result = ConsultationResult();
    result.appointmentID = appointmentID;

    if (expectedDoctorID != -1 && doctorManager.searchDoctor(expectedDoctorID) == nullptr)
    {
        result.status = ConsultationStatus::DoctorNotFound;
        result.message = "Doctor not found.";
        return false;
    }

    if (!Appointment::isValidVerdict(verdict))
    {
        result.status = ConsultationStatus::InvalidVerdict;
        result.message = "Consultation verdict cannot be empty or 'No Verdict'.";
        return false;
    }

    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);
    if (appointment == nullptr)
    {
        result.status = ConsultationStatus::AppointmentNotFound;
        result.message = "Appointment not found.";
        return false;
    }

    result.patientID = appointment->getPatientID();
    result.departmentID = appointment->getDepartmentID();

    Patient* patient = patientManager.searchPatient(result.patientID);
    if (patient != nullptr)
    {
        result.patientName = patient->getName();
    }

    Department* department = departmentManager.searchDepartment(result.departmentID);
    if (department != nullptr)
    {
        result.departmentName = department->getName();
    }

    if (appointment->getStatus() != "Assigned")
    {
        result.status = ConsultationStatus::InvalidAppointmentStatus;
        result.message = (appointment->getStatus() == "Completed")
            ? "Appointment has already been completed."
            : "Only Assigned appointments can be completed.";
        return false;
    }

    if (!appointment->hasAssignedDoctor())
    {
        result.status = ConsultationStatus::NoAssignedDoctor;
        result.message = "Appointment does not have an assigned doctor.";
        return false;
    }

    int assignedDoctorID = appointment->getDoctorID();
    if (expectedDoctorID != -1 && assignedDoctorID != expectedDoctorID)
    {
        result.status = ConsultationStatus::DoctorMismatch;
        result.message = "This appointment is not assigned to the selected doctor.";
        return false;
    }

    Doctor* doctor = doctorManager.searchDoctor(assignedDoctorID);
    if (doctor == nullptr)
    {
        result.status = ConsultationStatus::DoctorNotFound;
        result.message = "Assigned doctor record not found.";
        return false;
    }

    if (doctor->isAvailable())
    {
        result.status = ConsultationStatus::DoctorAlreadyAvailable;
        result.message = "Assigned doctor is not currently marked unavailable.";
        return false;
    }

    result.doctorID = doctor->getDoctorId();
    result.doctorName = doctor->getName();

    // Save verdict and mark Completed, then restore doctor availability with rollback if needed
    if (!appointmentManager.completeAppointment(appointmentID, verdict))
    {
        result.status = ConsultationStatus::Failed;
        result.message = "Failed to complete appointment.";
        return false;
    }

    if (!doctorManager.updateDoctorAvailability(result.doctorID, true))
    {
        appointmentManager.revertCompletionToAssigned(appointmentID);
        result.status = ConsultationStatus::Failed;
        result.message = "Failed to restore doctor availability. Changes rolled back.";
        return false;
    }

    result.success = true;
    result.status = ConsultationStatus::Success;
    result.verdict = appointment->getVerdict();
    result.message = "Consultation completed successfully.";
    return true;
}

bool HospitalSystem::completeConsultation(int appointmentID, const string& verdict, ConsultationResult& result)
{
    return completeConsultationInternal(-1, appointmentID, verdict, result);
}

bool HospitalSystem::completeConsultation(int doctorID, int appointmentID, const string& verdict, ConsultationResult& result)
{
    return completeConsultationInternal(doctorID, appointmentID, verdict, result);
}


bool HospitalSystem::checkInAppointment(int appointmentID, CheckInResult& result)
{
    result = CheckInResult();
    result.appointmentID = appointmentID;

    if (appointmentID <= 0)
    {
        result.status = CheckInStatus::AppointmentNotFound;
        result.message = "Invalid appointment ID.";
        return false;
    }

    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);
    if (appointment == nullptr)
    {
        result.status = CheckInStatus::AppointmentNotFound;
        result.message = "Appointment not found.";
        return false;
    }

    result.patientID = appointment->getPatientID();
    result.departmentID = appointment->getDepartmentID();

    Patient* patient = patientManager.searchPatient(result.patientID);
    if (patient != nullptr)
    {
        result.patientName = patient->getName();
    }

    string currentStatus = appointment->getStatus();
    if (currentStatus == "Waiting")
    {
        result.status = CheckInStatus::AlreadyCheckedIn;
        result.message = "Appointment is already checked in and waiting.";
        return false;
    }

    if (currentStatus == "Assigned")
    {
        result.status = CheckInStatus::AlreadyAssigned;
        result.message = "Appointment is already assigned to a doctor.";
        return false;
    }

    if (currentStatus != "Scheduled")
    {
        result.status = CheckInStatus::InvalidAppointmentStatus;
        result.message = "Only Scheduled appointments can be checked in.";
        return false;
    }

    if (appointment->hasAssignedDoctor())
    {
        result.status = CheckInStatus::AlreadyAssigned;
        result.message = "Appointment is already assigned to a doctor.";
        return false;
    }

    Department* department = departmentManager.searchDepartment(result.departmentID);
    if (department == nullptr || !triageManager.departmentExists(result.departmentID))
    {
        result.status = CheckInStatus::DepartmentNotFound;
        result.message = "Department not found.";
        return false;
    }

    result.departmentName = department->getName();

    int triageScore = 0;

    // Insert into the department's queue or heap before switching status to Waiting
    if (!triageManager.insertAppointment(result.departmentID, appointmentID, department->getName(), appointment->getSymptoms(), triageScore))
    {
        result.status = CheckInStatus::InsertionFailed;
        result.message = "Failed to add appointment to the waiting list.";
        return false;
    }

    if (!appointmentManager.setAppointmentWaiting(appointmentID))
    {
        triageManager.removeAppointment(result.departmentID, appointmentID);
        result.status = CheckInStatus::InsertionFailed;
        result.message = "Failed to update appointment status. Waiting list insertion rolled back.";
        return false;
    }

    result.success = true;
    result.status = CheckInStatus::Success;
    result.triageScore = triageScore;
    result.priority = determinePriority(triageScore);
    result.message = "Appointment checked in successfully.";
    return true;
}

bool HospitalSystem::setAppointmentWaiting(int appointmentID)
{
    CheckInResult result;
    return checkInAppointment(appointmentID, result);
}


bool HospitalSystem::addSymptomToAppointment(int appointmentID, Symptom symptom) {
    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);
    if (appointment == nullptr || appointment->getStatus() != "Scheduled") {
        return false;
    }

    Department* department = departmentManager.searchDepartment(appointment->getDepartmentID());
    if (department == nullptr || !areSymptomsValid(department->getName(), { symptom })) {
        return false;
    }

    return appointmentManager.addSymptomToAppointment(appointmentID, symptom);
}

bool HospitalSystem::removeSymptomFromAppointment(int appointmentID, Symptom symptom) {
    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);
    if (appointment == nullptr || appointment->getStatus() != "Scheduled") {
        return false;
    }

    if (departmentManager.searchDepartment(appointment->getDepartmentID()) == nullptr) {
        return false;
    }

    if (appointment->getSymptoms().size() <= 1) {
        cout << RED << "Error: At least one symptom is required. Cannot remove the last remaining symptom." << RESET << endl;
        return false;
    }

    return appointmentManager.removeSymptomFromAppointment(appointmentID, symptom);
}

void HospitalSystem::displayAllAppointments() 
{
    appointmentManager.displayAppointments();
}

vector<Appointment> HospitalSystem::getAllAppointments() const
{
    return appointmentManager.getAllAppointments();
}

vector<Appointment> HospitalSystem::getPatientAppointmentHistory(int patientID) const
{
    if (patientID <= 0)
        return vector<Appointment>();

    return appointmentManager.getAppointmentsByPatientID(patientID);
}
// ---------------- TRIAGE OPERATIONS ----------------

// Enriches a triage entry with appointment and patient details when available
WaitingAppointmentInfo HospitalSystem::buildWaitingAppointmentInfo(const TriageEntry& entry, int departmentID, const string& departmentName)
{
    WaitingAppointmentInfo info;
    info.appointmentID = entry.appointmentID;
    info.departmentID = departmentID;
    info.departmentName = departmentName;
    info.triageScore = entry.triageScore;
    info.arrivalOrder = entry.arrivalOrder;
    info.priority = entry.priority;

    Appointment* appointment = appointmentManager.searchAppointment(entry.appointmentID);
    if (appointment != nullptr)
    {
        info.appointmentFound = true;
        info.patientID = appointment->getPatientID();
        info.appointmentDate = appointment->getAppointmentDate();
        info.appointmentTime = appointment->getAppointmentTime();
        info.status = appointment->getStatus();

        Patient* patient = patientManager.searchPatient(info.patientID);
        if (patient != nullptr)
        {
            info.patientFound = true;
            info.patientName = patient->getName();
        }
        else
        {
            info.patientFound = false;
            info.patientName = "Patient Record Not Found";
        }
    }
    else
    {
        info.appointmentFound = false;
        info.patientFound = false;
        info.patientName = "Appointment Record Not Found";
    }

    return info;
}

// Retrieves a department waiting list for the requested priority without modifying it
bool HospitalSystem::getWaitingListByPriority(int departmentID, Priority priority, vector<WaitingAppointmentInfo>& outList)
{
    outList.clear();

    Department* department = departmentManager.searchDepartment(departmentID);
    if (department == nullptr)
    {
        return false;
    }

    vector<TriageEntry> entries;
    bool ok = (priority == Priority::Urgent)
        ? triageManager.getUrgentWaitingList(departmentID, entries)
        : triageManager.getRoutineWaitingList(departmentID, entries);

    if (!ok)
    {
        return false;
    }

    outList.reserve(entries.size());
    for (size_t i = 0; i < entries.size(); ++i)
    {
        outList.push_back(buildWaitingAppointmentInfo(entries[i], departmentID, department->getName()));
    }

    return true;
}

// Peeks or extracts the next eligible appointment (urgent first, then routine)
bool HospitalSystem::retrieveNextWaitingAppointment(int departmentID, bool removeEntry, WaitingAppointmentInfo& outInfo, bool& hasWaiting)
{
    hasWaiting = false;
    outInfo = WaitingAppointmentInfo();

    Department* department = departmentManager.searchDepartment(departmentID);
    if (department == nullptr || !triageManager.departmentExists(departmentID))
    {
        return false;
    }

    TriageEntry entry;
    bool retrieved = removeEntry
        ? triageManager.extractNextAppointment(departmentID, entry)
        : triageManager.peekNextAppointment(departmentID, entry);

    if (!retrieved)
    {
        return true;
    }

    hasWaiting = true;
    outInfo = buildWaitingAppointmentInfo(entry, departmentID, department->getName());
    return true;
}

bool HospitalSystem::getRoutineWaitingList(int departmentID, vector<WaitingAppointmentInfo>& outList)
{
    return getWaitingListByPriority(departmentID, Priority::Routine, outList);
}

bool HospitalSystem::getUrgentWaitingList(int departmentID, vector<WaitingAppointmentInfo>& outList)
{
    return getWaitingListByPriority(departmentID, Priority::Urgent, outList);
}

bool HospitalSystem::peekNextWaitingAppointment(int departmentID, WaitingAppointmentInfo& outInfo, bool& hasWaiting)
{
    return retrieveNextWaitingAppointment(departmentID, false, outInfo, hasWaiting);
}

bool HospitalSystem::extractNextWaitingAppointment(int departmentID, WaitingAppointmentInfo& outInfo, bool& hasWaiting)
{
    return retrieveNextWaitingAppointment(departmentID, true, outInfo, hasWaiting);
}

bool HospitalSystem::assignNextPatient(int departmentID, DoctorAssignmentResult& result)
{
    result = DoctorAssignmentResult();

    Department* department = departmentManager.searchDepartment(departmentID);
    if (department == nullptr || !triageManager.departmentExists(departmentID))
    {
        result.status = AssignmentStatus::InvalidDepartment;
        result.message = "Department not found.";
        return false;
    }

    result.departmentID = departmentID;
    result.departmentName = department->getName();

    // Peek without removing so validation or unavailability leaves the waiting list untouched.
    TriageEntry nextEntry;
    if (!triageManager.peekNextAppointment(departmentID, nextEntry))
    {
        result.status = AssignmentStatus::EmptyWaitingList;
        result.message = "No patients are currently waiting in this department.";
        return false;
    }

    result.appointmentID = nextEntry.appointmentID;
    result.triageScore = nextEntry.triageScore;
    result.arrivalOrder = nextEntry.arrivalOrder;
    result.priority = nextEntry.priority;

    // Validate appointment state before touching doctors or waiting lists
    Appointment* appointment = appointmentManager.searchAppointment(nextEntry.appointmentID);
    if (appointment == nullptr)
    {
        result.status = AssignmentStatus::AppointmentNotFound;
        result.message = "Appointment record not found. Waiting list unchanged.";
        return false;
    }

    if (appointment->getDepartmentID() != departmentID)
    {
        result.status = AssignmentStatus::Failed;
        result.message = "Appointment department mismatch. Waiting list unchanged.";
        return false;
    }

    if (appointment->hasAssignedDoctor() || appointment->getStatus() == "Assigned")
    {
        result.status = AssignmentStatus::AlreadyAssigned;
        result.message = "Appointment is already assigned to a doctor.";
        return false;
    }

    if (appointment->getStatus() != "Waiting")
    {
        result.status = AssignmentStatus::InvalidAppointmentStatus;
        result.message = "Appointment is not in Waiting status.";
        return false;
    }

    result.patientID = appointment->getPatientID();
    Patient* patient = patientManager.searchPatient(result.patientID);
    if (patient == nullptr)
    {
        result.status = AssignmentStatus::PatientNotFound;
        result.message = "Patient record not found. Appointment remains in the waiting list.";
        return false;
    }
    result.patientName = patient->getName();

    // Select the first available doctor belonging to this department.
    vector<Doctor*> candidates = doctorManager.getAvailableDoctorsByDepartment(departmentID);
    Doctor* selectedDoctor = nullptr;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        Doctor* candidate = candidates[i];
        if (candidate != nullptr &&
            candidate->getDepartmentId() == departmentID &&
            candidate->isAvailable() &&
            departmentManager.isDoctorFromDepartment(departmentID, candidate->getDoctorId()))
        {
            selectedDoctor = candidate;
            break;
        }
    }

    if (selectedDoctor == nullptr)
    {
        result.status = AssignmentStatus::NoAvailableDoctor;
        result.message = "No available doctor in this department. Appointment remains in the waiting list.";
        return false;
    }

    // Mark doctor busy, assign appointment, then pop from waiting list with rollback on failure
    int doctorID = selectedDoctor->getDoctorId();
    string doctorName = selectedDoctor->getName();

    if (!doctorManager.updateDoctorAvailability(doctorID, false))
    {
        result.status = AssignmentStatus::Failed;
        result.message = "Failed to update doctor availability. Waiting list unchanged.";
        return false;
    }

    if (!appointmentManager.assignDoctor(nextEntry.appointmentID, doctorID))
    {
        doctorManager.updateDoctorAvailability(doctorID, true);
        result.status = AssignmentStatus::Failed;
        result.message = "Failed to assign doctor to appointment. Changes rolled back.";
        return false;
    }

    TriageEntry extracted;
    if (!triageManager.extractNextAppointment(departmentID, extracted) ||
        extracted.appointmentID != nextEntry.appointmentID)
    {
        appointmentManager.revertAssignmentToWaiting(nextEntry.appointmentID);
        doctorManager.updateDoctorAvailability(doctorID, true);
        if (extracted.appointmentID > 0 && extracted.appointmentID != nextEntry.appointmentID)
        {
            triageManager.insertAppointment(departmentID, extracted.appointmentID, extracted.triageScore);
        }
        result.status = AssignmentStatus::Failed;
        result.message = "Failed to remove appointment from waiting list. Changes rolled back.";
        return false;
    }

    result.success = true;
    result.status = AssignmentStatus::Success;
    result.doctorID = doctorID;
    result.doctorName = doctorName;
    result.message = "Patient assigned to doctor successfully.";
    return true;
}

// Display the waiting lists of a department
bool HospitalSystem::displayWaitingLists(int departmentID) const
{
    return triageManager.displayWaitingLists(departmentID);
}

// Display the waiting lists of all departments
void HospitalSystem::displayAllWaitingLists() const
{
    triageManager.displayAllWaitingLists();
}

// ---------------- SYMPTOM OPERATIONS ----------------

vector<Symptom> HospitalSystem::getAvailableSymptoms(const string& departmentName) {
    return ::getAvailableSymptoms(departmentName);
}

string HospitalSystem::symptomToString(Symptom symptom) {
    return ::symptomToString(symptom);
}


// ---------------- FILE OPERATIONS ----------------

bool HospitalSystem::saveHospitalData()
{
    return FileManager::saveAll(patientManager, departmentManager, doctorManager, appointmentManager, triageManager);
}

bool HospitalSystem::loadHospitalData()
{
    ifstream connectionsCheck("Data/department_connections.txt");
    bool connectionsFileExists = connectionsCheck.is_open();
    connectionsCheck.close();

    if (!FileManager::loadAll(patientManager, departmentManager, doctorManager, appointmentManager, triageManager))
    {
        return false;
    }

    // Ensure all six base departments exist without duplicating or altering IDs 1-4
    bool departmentsAdded = false;
    if (!departmentManager.departmentExists(1))
    {
        createDepartment("Cardiology", "Heart-related treatments and procedures.", "Building A, Floor 2");
        departmentsAdded = true;
    }
    if (!departmentManager.departmentExists(2))
    {
        createDepartment("Respiratory", "Treatment of lung and breathing disorders.", "Building B, Floor 1");
        departmentsAdded = true;
    }
    if (!departmentManager.departmentExists(3))
    {
        createDepartment("Gastroenterology", "Treatment of digestive system disorders.", "Building C, Floor 1");
        departmentsAdded = true;
    }
    if (!departmentManager.departmentExists(4))
    {
        createDepartment("Orthopedics", "Treatment of bones, joints, and muscles.", "Building D, Floor 2");
        departmentsAdded = true;
    }
    if (!departmentManager.departmentExists(5))
    {
        createDepartment("Emergency", "Emergency and trauma care.", "Building E, Floor 1");
        departmentsAdded = true;
    }
    if (!departmentManager.departmentExists(6))
    {
        createDepartment("General Medicine", "Primary and general medical care.", "Building F, Floor 1");
        departmentsAdded = true;
    }

    if (departmentsAdded)
    {
        FileManager::saveDepartments(departmentManager);
        FileManager::saveTriage(triageManager);
    }

    // Seed the 12 default directed connections only when the connections file does not exist
    if (!connectionsFileExists)
    {
        const pair<int, int> defaultConnections[] = {
            { 1, 2 },
            { 1, 5 },
            { 2, 3 },
            { 2, 6 },
            { 3, 4 },
            { 3, 1 },
            { 4, 5 },
            { 4, 6 },
            { 5, 1 },
            { 5, 6 },
            { 6, 2 },
            { 6, 4 }
        };

        for (size_t i = 0; i < 12; i++)
        {
            departmentManager.addDepartmentConnection(defaultConnections[i].first, defaultConnections[i].second);
        }

        FileManager::saveDepartmentConnections(departmentManager);
    }

    return true;
}

void HospitalSystem::displayReportsAndStatistics()
{
    cout << "\n" << BOLD + CYAN << "============================================================" << RESET << "\n";
    cout << BOLD + CYAN << "           MEDIASSIST REPORTS AND STATISTICS" << RESET << "\n";
    cout << BOLD + CYAN << "============================================================" << RESET << "\n";

    // Get all required records
    vector<Appointment> appointments = appointmentManager.getAllAppointments();
    vector<Doctor> doctors = doctorManager.getAllDoctors();
    vector<Department*> departments = getAllDepartments();

    // ---------------- PATIENT STATISTICS ----------------

    cout << "\n" << BOLD + DCYAN << "--- PATIENT STATISTICS -------------------------------------" << RESET << "\n";

    cout << "  " << left << setw(30) << "Total Registered Patients:"
        << BOLD + WHITE_ << patientManager.getTotalPatients() << RESET << endl;


    // ---------------- APPOINTMENT STATISTICS ----------------

    cout << "\n" << BOLD + DCYAN << "--- APPOINTMENT STATISTICS ---------------------------------" << RESET << "\n";

    int totalAppointments = appointments.size();

    int scheduled = 0;
    int waiting = 0;
    int assigned = 0;
    int completed = 0;
    int cancelled = 0;

    for (int i = 0; i < appointments.size(); i++)
    {
        string status = appointments[i].getStatus();

        if (status == "Scheduled")
            scheduled++;
        else if (status == "Waiting")
            waiting++;
        else if (status == "Assigned")
            assigned++;
        else if (status == "Completed")
            completed++;
        else if (status == "Cancelled")
            cancelled++;
    }

    cout << "  " << left << setw(30) << "Total Appointments:"
        << BOLD + WHITE_ << totalAppointments << RESET << endl;
    cout << "  " << left << setw(30) << "Scheduled:"
        << YELLOW << scheduled << RESET << endl;
    cout << "  " << left << setw(30) << "Waiting:"
        << BLUE << waiting << RESET << endl;
    cout << "  " << left << setw(30) << "Assigned:"
        << CYAN << assigned << RESET << endl;
    cout << "  " << left << setw(30) << "Completed:"
        << GREEN << completed << RESET << endl;
    cout << "  " << left << setw(30) << "Cancelled:"
        << RED << cancelled << RESET << endl;


    // ---------------- WAITING LIST STATISTICS ----------------

    cout << "\n" << BOLD + DCYAN << "--- WAITING LIST STATISTICS --------------------------------" << RESET << "\n";

    int totalRoutine = 0;
    int totalUrgent = 0;

    for (int i = 0; i < departments.size(); i++)
    {
        vector<WaitingAppointmentInfo> routineList;
        vector<WaitingAppointmentInfo> urgentList;

        int departmentID = departments[i]->getDepartmentId();

        getRoutineWaitingList(departmentID, routineList);
        getUrgentWaitingList(departmentID, urgentList);

        totalRoutine += routineList.size();
        totalUrgent += urgentList.size();
    }

    cout << "  " << left << setw(30) << "Routine Patients Waiting:"
        << BLUE << totalRoutine << RESET << endl;
    cout << "  " << left << setw(30) << "Urgent Patients Waiting:"
        << RED << totalUrgent << RESET << endl;
    cout << "  " << left << setw(30) << "Total Patients Waiting:"
        << BOLD + WHITE_ << (totalRoutine + totalUrgent) << RESET << endl;


    // ---------------- DOCTOR WORKLOAD ----------------

    cout << "\n" << BOLD + DCYAN << "--- DOCTOR WORKLOAD ----------------------------------------" << RESET << "\n";

    if (doctors.empty())
    {
        cout << "  " << YELLOW << "No doctors registered." << RESET << "\n";
    }

    for (int i = 0; i < doctors.size(); i++)
    {
        int doctorID = doctors[i].getDoctorId();
        int workload = 0;

        for (int j = 0; j < appointments.size(); j++)
        {
            if (appointments[j].hasAssignedDoctor() &&
                appointments[j].getDoctorID() == doctorID)
            {
                workload++;
            }
        }

        cout << "  " << BOLD + CYAN << left << setw(22) << doctors[i].getName() << RESET
            << GRAY << " (ID: " << setw(3) << doctorID << ")" << RESET
            << " | Assigned Appointments: " << DYELLOW << BOLD << workload << RESET << endl;
    }


    // ---------------- DEPARTMENT STATISTICS ----------------

    cout << "\n" << BOLD + DCYAN << "--- DEPARTMENT STATISTICS ----------------------------------" << RESET << "\n";

    if (departments.empty())
    {
        cout << "  " << YELLOW << "No departments registered." << RESET << "\n";
    }

    for (int i = 0; i < departments.size(); i++)
    {
        int departmentID = departments[i]->getDepartmentId();
        int departmentAppointments = 0;

        for (int j = 0; j < appointments.size(); j++)
        {
            if (appointments[j].getDepartmentID() == departmentID)
            {
                departmentAppointments++;
            }
        }

        cout << "\n  " << BOLD + MAGENTA << departments[i]->getName() << RESET
            << GRAY << " (ID: " << departmentID << ")" << RESET << endl;
        cout << "    " << left << setw(28) << "Registered Doctors:"
            << WHITE_ << departments[i]->getDoctorIds().size() << RESET << endl;
        cout << "    " << left << setw(28) << "Total Appointments:"
            << DYELLOW << departmentAppointments << RESET << endl;
    }

    cout << "\n" << BOLD + CYAN << "============================================================" << RESET << "\n";
}

vector<vector<Patient>> HospitalSystem::getPatientHashBuckets() const
{
    return patientManager.getHashBuckets();
}

int HospitalSystem::getPatientHashCapacity() const
{
    return patientManager.getHashCapacity();
}

vector<BST::NodeSnapshot> HospitalSystem::getAppointmentBstSnapshot() const
{
    return appointmentManager.getTreeSnapshot();
}

bool HospitalSystem::getUrgentHeapArray(int departmentID, vector<TriageEntry>& outEntries) const
{
    return triageManager.getUrgentHeapArray(departmentID, outEntries);
}