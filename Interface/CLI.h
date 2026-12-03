#pragma once
#include "Common.h"
#include "../Managers/HospitalSystem.h"
#include "../Models/Patient.h"
#include "../Models/Appointment.h"

class CLI
{
    bool running;

private:
    HospitalSystem& hospital;

    // Menu functions
    void handleMainMenu();
    void showMainMenu();

    // ---------- Patient Menu Functions ----------
    void handlePatientMenu();
    void showPatientMenu();

    void registerPatient();
    void displayPatientDetails();
	void displayPatientHistory();
    void handlePatientUpdation();
    void removePatient();

    // ---------- Appointment Menu Functions ----------
    void handleAppointmentMenu();
	void showAppointmentMenu();

	void registerAppointment();
	void displayAppointmentDetails();
	void handleAppointmentUpdation();
	void handleAppointmentSymptomUpdation(int appointmentID);
	void cancelAppointment();

    // ---------- Doctor Menu Functions ----------
    void handleDoctorMenu();
	void showDoctorMenu();

	void registerDoctor();
	void displayDoctorDetails();
	void handleDoctorUpdation();
	void removeDoctor();
	void viewAssignedPatients();
	void provideConsultation();
	void printAssignedAppointments(const vector<AssignedAppointmentInfo>& assignedList) const;

	// ---------- Department Menu Functions ----------
	void handleDepartmentMenu();
	void showDepartmentMenu(int selectedDepartmentID);

    void registerDepartment();
	void displayDepartmentDetails(int departmentID);
	void handleDepartmentUpdation(int departmentID);
	bool removeDepartment(int departmentID);

	void addDoctorToDepartment(int departmentID);
	void removeDoctorFromDepartment(int departmentID);

	// ---------- Department Graph CLI Functions ----------
	void addDepartmentConnection();
	void removeDepartmentConnection();
	void displayDepartmentGraph();
	void displayDepartmentBFS();
	void displayDepartmentDFS();

	// ---------- Waiting List Menu Functions ----------
	void handleWaitingListMenu();
	void showWaitingListMenu(int selectedDepartmentID);
	void displayDepartmentRoutineWaitingList(int departmentID);
	void displayDepartmentUrgentWaitingList(int departmentID);
	void displayNextEligibleAppointment(int departmentID);
	void processNextPatientForDepartment(int departmentID);
	void checkInAppointment();
	void printWaitingAppointmentEntry(const WaitingAppointmentInfo& entry, bool showScore) const;

	// ---------- Utility Functions ----------
	int selectDepartment(const string& title, const string& returnMenuName);
	void printSelectedDepartmentStatus(int selectedDepartmentID);
    void clearInputBuffer();
    void createPause(const string& message);
    void clearScreen();
    void Exit();

	// ---------- Reports and Statistics ----------
	void displayReportsAndStatistics();
public:
    // Receive the existing HospitalSystem instance
    CLI(HospitalSystem& hospital);

    // Starts the CLI application
    void run();
};