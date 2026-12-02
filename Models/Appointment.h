#ifndef APPOINTMENT_H
#define APPOINTMENT_H
#include "Common.h"
#include "../Models/Symptoms.h"

class AppointmentManager;
class FileManager;

class Appointment
{
    int appointmentID;
    int departmentID;
    int patientID;
    int doctorID;
	vector<Symptom> symptoms;
    string appointmentTime;
    string appointmentDate;
    string status;
    string verdict = "No Verdict";

    inline static int counter = 1;

    friend class AppointmentManager;
    friend class FileManager;

    int generateAppointmentID()
    {
        return counter++;
    }

    // Controlled setter for friends after validation
    bool setVerdict(const string& newVerdict)
    {
        if (!isValidVerdict(newVerdict))
            return false;
        verdict = newVerdict;
        return true;
    }

public:
	// Constructors
    Appointment() : appointmentID(0), patientID(0), departmentID(0), doctorID(-1), appointmentDate("N/A"), appointmentTime("N/A"), status("Scheduled"), verdict("No Verdict")
    { appointmentID = generateAppointmentID(); }

    Appointment(int patientID, int departmentID, const vector<Symptom> symptoms, string appointmentDate, string appointmentTime, string status = "Scheduled", int doctorID = -1, string verdict = "No Verdict") : appointmentID(0), patientID(patientID), departmentID(departmentID), doctorID(doctorID), symptoms(symptoms), appointmentDate(appointmentDate), appointmentTime(appointmentTime), status(status), verdict(verdict)
    { appointmentID = generateAppointmentID(); }

    // Rejects empty, whitespace-only, or default "No Verdict" values
    static bool isValidVerdict(const string& candidate)
    {
        if (candidate.empty() || candidate == "No Verdict")
            return false;

        for (size_t i = 0; i < candidate.length(); ++i)
        {
            if (!isspace(static_cast<unsigned char>(candidate[i])))
                return true;
        }
        return false;
    }

    // Public Getters
    string getStatus() const { return status; }
    string getVerdict() const { return verdict; }
    int getPatientID() const { return patientID; }
    int getDepartmentID() const { return departmentID; }
    int getDoctorID() const { return doctorID; }
    bool hasAssignedDoctor() const { return doctorID > 0; }
    int getAppointmentID() const { return appointmentID; }
    string getAppointmentDate() const { return appointmentDate; }
    string getAppointmentTime() const { return appointmentTime; }
    const vector<Symptom>& getSymptoms() const { return symptoms; }

    bool addSymptom(Symptom symptom)
    {
		size_t size = symptoms.size();
        for (size_t i = 0; i < size; ++i)
        {
            if (symptoms[i] == symptom)
                return false;
		}
        symptoms.push_back(symptom);
		return true;
    }

    bool removeSymptom(Symptom symptom)
    {
		size_t size = symptoms.size();
        // Keep at least one symptom on the appointment
        if (size <= 1)
            return false;

        for (size_t i = 0; i < size; ++i)
        {
            if (symptoms[i] == symptom)
            {
                symptoms.erase(symptoms.begin() + i);
                return true;
            }
        }
		return false;
    }

    friend ostream& operator<<(ostream& out, const Appointment& appointment)
    {
        out << BOLD + "Appointment ID: " + RESET << appointment.appointmentID << endl;
        out << BOLD + "Patient ID: " + RESET << appointment.patientID << endl;
        out << BOLD + "Department ID: " + RESET << appointment.departmentID << endl;
        out << BOLD + "Assigned Doctor ID: " + RESET << (appointment.doctorID > 0 ? to_string(appointment.doctorID) : string("Unassigned")) << endl;
        out << BOLD + "Date: " + RESET << appointment.appointmentDate << endl;
        out << BOLD + "Time: " + RESET << appointment.appointmentTime << endl;
		out << BOLD + "Symptoms: " + RESET;
		size_t symptomCount = appointment.symptoms.size();
        for(size_t i = 0; i < symptomCount; ++i)
        {
            out << symptomToString(appointment.symptoms[i]);
            if (i < symptomCount - 1)
                out << ", ";
		}
        out << endl;
        out << BOLD + "Status: " + RESET;
        if (appointment.status == "Scheduled")
            out << YELLOW + appointment.status + RESET << endl;
        else if (appointment.status == "Completed")
            out << GREEN + appointment.status + RESET << endl;
        else if (appointment.status == "Cancelled")
            out << RED + appointment.status + RESET << endl;
        else if (appointment.status == "Waiting")
            out << BLUE + appointment.status + RESET << endl;
        else if (appointment.status == "Assigned")
            out << CYAN + appointment.status + RESET << endl;
        else
			out << appointment.status << endl;
        out << BOLD + "Verdict: " + RESET << appointment.verdict << endl;
        return out;
    }
};

#endif
