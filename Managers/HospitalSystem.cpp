#include "HospitalSystem.h"
#include "../Storage/FileManager.h"
// ---------------- PATIENT OPERATIONS ----------------

int HospitalSystem::registerPatient(string name,int age,string gender,string phone,string address,double height,double weight)
{ return patientManager.registerPatient(name, age, gender, phone, address, height, weight); }

const Patient* HospitalSystem::findPatient(int patientID) 
{ return patientManager.searchPatient(patientID);}

bool HospitalSystem::updatePatientName(int patientID, string name) 
{return patientManager.updateName(patientID, name);}

bool HospitalSystem::updatePatientAge(int patientID, int age) 
{return patientManager.updateAge(patientID, age); }

bool HospitalSystem::updatePatientGender(int patientID, string gender) 
{return patientManager.updateGender(patientID, gender); }

bool HospitalSystem::updatePatientPhone(int patientID, string phone) 
{ return patientManager.updatePhone(patientID, phone); }

bool HospitalSystem::updatePatientAddress(int patientID, string address) 
{ return patientManager.updateAddress(patientID, address); }

bool HospitalSystem::updatePatientHeight(int patientID, double height) 
{ return patientManager.updateHeight(patientID, height);}

bool HospitalSystem::updatePatientWeight(int patientID, double weight) 
{ return patientManager.updateWeight(patientID, weight); }

bool HospitalSystem::removePatient(int patientID) 
{ return patientManager.removePatient(patientID); }

void HospitalSystem::displayAllPatients() 
{ patientManager.displayPatients();}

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

    if (departmentID != -1)
    {
        triageManager.addDepartment(departmentID);
    }

    return departmentID;
}

Department* HospitalSystem::findDepartment(int departmentID){
    return departmentManager.searchDepartment(departmentID);
}


bool HospitalSystem::removeDepartment(int departmentID)
{
    if (!departmentManager.departmentExists(departmentID))
    {
        return false;
    }

    if (!triageManager.removeDepartment(departmentID))
    {
        return false;
    }

    return departmentManager.removeDepartment(departmentID);
}

bool HospitalSystem::departmentExists(int departmentID){
    return departmentManager.departmentExists(departmentID);
}

bool HospitalSystem::updateDepartmentName(int departmentID, const string& newName){
    return departmentManager.updateDepartmentName(departmentID, newName);
}

bool HospitalSystem::updateDepartmentDescription(int departmentID, const string& newDescription){
    return departmentManager.updateDepartmentDescription(departmentID, newDescription);
}

bool HospitalSystem::updateDepartmentLocation(int departmentID, const string& newLocation){
    return departmentManager.updateDepartmentLocation(departmentID, newLocation);
}

bool HospitalSystem::addDoctorToDepartment(int departmentID, int doctorID){
    return departmentManager.addDoctorToDepartment(departmentID, doctorID);
}

bool HospitalSystem::removeDoctorFromDepartment(int departmentID, int doctorID){
    return departmentManager.removeDoctorFromDepartment(departmentID, doctorID);
}

bool HospitalSystem::isDoctorFromDepartment(int departmentID, int doctorID){
    return departmentManager.isDoctorFromDepartment(departmentID, doctorID);
}

int HospitalSystem::findDoctorsDepartment(int doctorID){
    return departmentManager.findDoctorsDepartment(doctorID);
}

vector<pair<int, string>> HospitalSystem::getAllDepartmentsIdName(){
    vector<Department*> departments = departmentManager.getAllDepartments();
    vector<pair<int, string>> idNamePairs;
    for (const auto& dept : departments) {
        idNamePairs.emplace_back(dept->getDepartmentId(), dept->getName());
    }
    return idNamePairs;
}

vector<Department*> HospitalSystem::getAllDepartments(){
    return departmentManager.getAllDepartments();
}

void HospitalSystem::displayAllDepartments(){
    departmentManager.displayDepartments();
}

void HospitalSystem::displayDepartmentDoctors(int departmentID){
    departmentManager.displayDepartmentDoctors(departmentID);
}

// ---------------- DOCTOR OPERATIONS ----------------

int HospitalSystem::registerDoctor(int departmentID, const string& name, const string& phone, const string& specialization, bool availability){
    int ID =  doctorManager.registerDoctor(departmentID, name, phone, specialization, availability);
    if (ID != -1) {
        departmentManager.addDoctorToDepartment(departmentID, ID);
	}
	return ID;
}

bool HospitalSystem::removeDoctor(int doctorID){
    int departmentID = departmentManager.findDoctorsDepartment(doctorID);
    if (departmentID != -1) {
        departmentManager.removeDoctorFromDepartment(departmentID, doctorID);
    }
    return doctorManager.removeDoctor(doctorID);
}

bool HospitalSystem::doctorExists(int doctorID){
    return doctorManager.doctorExists(doctorID);
}

Doctor* HospitalSystem::findDoctor(int doctorID){
    return doctorManager.searchDoctor(doctorID);
}

bool HospitalSystem::updateDoctorDepartment(int doctorID, int newDepartmentID){
    int oldDepartmentID = departmentManager.findDoctorsDepartment(doctorID);
    if (oldDepartmentID != -1) {
        departmentManager.removeDoctorFromDepartment(oldDepartmentID, doctorID);
    }
    departmentManager.addDoctorToDepartment(newDepartmentID, doctorID);
    return doctorManager.updateDoctorDepartment(doctorID, newDepartmentID);
}

bool HospitalSystem::updateDoctorName(int doctorID, const string& newName){
    return doctorManager.updateDoctorName(doctorID, newName);
}

bool HospitalSystem::updateDoctorPhone(int doctorID, const string& newPhone){
    return doctorManager.updateDoctorPhone(doctorID, newPhone);
}

bool HospitalSystem::updateDoctorSpecialization(int doctorID, const string& newSpecialization){
    return doctorManager.updateDoctorSpecialization(doctorID, newSpecialization);
}

bool HospitalSystem::updateDoctorAvailability(int doctorID, bool newAvailability){
    return doctorManager.updateDoctorAvailability(doctorID, newAvailability);
}

void HospitalSystem::displayAllDoctors(){
    doctorManager.displayDoctors();
}

void HospitalSystem::displayAvailableDoctors(){
    doctorManager.displayAvailableDoctors();
}

void HospitalSystem::displayDoctorsByDepartment(int departmentID){
    doctorManager.displayDoctorsByDepartment(departmentID);
}

// ---------------- APPOINTMENT OPERATIONS ----------------

int HospitalSystem::createAppointment(int patientID, int departmentID, const vector<Symptom>& symptoms, const string& date, const string& time){
    return appointmentManager.createAppointment(patientID, departmentID, symptoms, date, time);
}

const Appointment* HospitalSystem::findAppointment(int appointmentID){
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

    // Remove the appointment from its waiting list if it is waiting
    if (appointment->getStatus() == "Waiting")
    {
        if (!triageManager.removeAppointment(appointment->getDepartmentID(), appointmentID))
        {
            return false;
        }
    }

    return appointmentManager.cancelAppointment(appointmentID);
}


bool HospitalSystem::completeAppointment(int appointmentID)
{
    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);

    if (appointment == NULL)
    {
        return false;
    }

    // Remove the appointment from its waiting list if it is waiting
    if (appointment->getStatus() == "Waiting")
    {
        if (!triageManager.removeAppointment(appointment->getDepartmentID(), appointmentID))
        {
            return false;
        }
    }

    return appointmentManager.completeAppointment(appointmentID);
}


bool HospitalSystem::setAppointmentWaiting(int appointmentID)
{
    Appointment* appointment = appointmentManager.searchAppointment(appointmentID);

    if (appointment == NULL)
    {
        return false;
    }

    if (appointment->getStatus() != "Scheduled")
    {
        return false;
    }

    // Find the department of this appointment
    Department* department = departmentManager.searchDepartment(appointment->getDepartmentID());

    if (department == NULL)
    {
        return false;
    }

    int triageScore = 0;

    // Calculate the triage score and add the appointment to the correct waiting list
    if (!triageManager.insertAppointment(appointment->getDepartmentID(), appointmentID, department->getName(), appointment->getSymptoms(), triageScore))
    {
        return false;
    }

    // Change the appointment status after successfully adding it to a waiting list
    return appointmentManager.setAppointmentWaiting(appointmentID);
}


bool HospitalSystem::addSymptomToAppointment(int appointmentID, Symptom symptom) {
    return appointmentManager.addSymtomToAppointment(appointmentID, symptom);
}

bool HospitalSystem::removeSymptomFromAppointment(int appointmentID, Symptom symptom) {
    return appointmentManager.removeSymptomFromAppointment(appointmentID, symptom);
}

void HospitalSystem::displayAllAppointments() {
    appointmentManager.displayAppointments();
}

// ---------------- TRIAGE OPERATIONS ----------------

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

vector<Symptom> HospitalSystem::getAvailableSymptoms(const string& departmentName){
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
    return FileManager::loadAll(patientManager, departmentManager, doctorManager, appointmentManager, triageManager);
}
