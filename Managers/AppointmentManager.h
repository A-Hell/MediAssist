#pragma once
#include "Common.h"
#include "../models/Appointment.h"
#include "../structures/BST.h"

class AppointmentManager
{
    BST appointmentTree;
    friend class FileManager;
    // Private helper functions
 
    // Check if an appointment with the given ID exists in the BST
    bool appointmentExists(int appointmentID);

public:

    // Appointment operations
    int createAppointment(int patientID, int departmentID, const vector<Symptom> symptoms, const string& appointmentDate, const string& appointmentTime);

    Appointment* searchAppointment(int appointmentID);

    bool updateAppointmentDate(int appointmentID, const string& newDate);
	bool updateAppointmentTime(int appointmentID, const string& newTime);

	bool addSymptomToAppointment(int appointmentID, Symptom symptom);
    bool removeSymptomFromAppointment(int appointmentID, Symptom symptom);

    bool setAppointmentWaiting(int appointmentID);
    bool assignDoctor(int appointmentID, int doctorID);
    bool revertAssignmentToWaiting(int appointmentID);
    bool revertCompletionToAssigned(int appointmentID);
    bool revertCancellationToWaiting(int appointmentID);
    bool cancelAppointment(int appointmentID);
    bool completeAppointment(int appointmentID, const string& verdict);

    vector<Appointment> getAssignedAppointmentsForDoctor(int doctorID) const;
    bool hasAssignedAppointments(int doctorID) const;
    bool hasAppointmentsForDepartment(int departmentID) const;
    bool hasAppointmentsForPatient(int patientID) const;
    vector<Appointment> getAppointmentsByPatientID(int patientID) const;
    vector<Appointment> getAllAppointments() const;
    vector<BST::NodeSnapshot> getTreeSnapshot() const;

    void displayAppointments(); 
};