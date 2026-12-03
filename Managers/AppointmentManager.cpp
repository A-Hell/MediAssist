#include "AppointmentManager.h"

// AppointmentManager implementation
// TODO: Implement appointment management functionality

bool AppointmentManager::appointmentExists(int appointmentID) 
{ return appointmentTree.search(appointmentID) != nullptr; }

int AppointmentManager::createAppointment( int patientID, int departmentID , const vector<Symptom> symptoms, const string& appointmentDate, const string& appointmentTime)
{
	if (!isValidDate(appointmentDate)) 
	{
		cout << RED << "Error: Invalid date format. Please use YYYY-MM-DD." << RESET << endl;
		return -1;
	}

	if (!isValidTime(appointmentTime)) 
	{
		cout << RED << "Error: Invalid time format. Please use HH:MM." << RESET << endl;
		return -1;
		return false;
	}

	// Create a new appointment
	Appointment newAppointment(patientID, departmentID, symptoms, appointmentDate, appointmentTime);
	
	// Insert the new appointment into the BST
	appointmentTree.insert(newAppointment);

	return newAppointment.getAppointmentID();
}

Appointment* AppointmentManager::searchAppointment(int appointmentID) 
{
	Appointment* appointment = appointmentTree.search(appointmentID);
	if (appointment) 
		return appointment;
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return nullptr;
	}
}

bool AppointmentManager::updateAppointmentDate(int appointmentID, const string& newDate)
{
	if (!isValidDate(newDate))
	{
		cout << RED << "Error: Invalid date format. Please use YYYY-MM-DD." << RESET << endl;
		return false;
	}
	Appointment* appointment = appointmentTree.search(appointmentID);

	if (appointment)
	{
		if (appointment->status != "Scheduled")
		{
			cout << RED << "Error: Only Scheduled appointments can update their date." << RESET << endl;
			return false;
		}

		// Update and reinsert appointment in the BST
		Appointment updatedAppointment = *appointment;
		appointmentTree.remove(appointmentID, appointment->getAppointmentDate(), appointment->getAppointmentTime());
		updatedAppointment.appointmentDate = newDate;
		appointmentTree.insert(updatedAppointment);

		return true;
	}
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}
}

bool AppointmentManager::updateAppointmentTime(int appointmentID, const string& newTime)
{
	if (!isValidTime(newTime))
	{
		cout << RED << "Error: Invalid time format. Please use HH:MM." << RESET << endl;
		return false;
	}

	Appointment* appointment = appointmentTree.search(appointmentID);

	if (appointment)
	{
		if (appointment->status != "Scheduled")
		{
			cout << RED << "Error: Only Scheduled appointments can update their time." << RESET << endl;
			return false;
		}

		// Update and reinsert appointment in the BST
		Appointment updatedAppointment = *appointment;
		appointmentTree.remove(appointmentID, appointment->getAppointmentDate(), appointment->getAppointmentTime());
		updatedAppointment.appointmentTime = newTime;
		appointmentTree.insert(updatedAppointment);

		return true;
	}
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}
}

bool AppointmentManager::addSymptomToAppointment(int appointmentID, Symptom symptom)
{
	Appointment* appointment = appointmentTree.search(appointmentID);
	if (appointment)
	{
		if (appointment->status != "Scheduled")
		{
			cout << RED << "Error: Symptoms can only be modified for Scheduled appointments." << RESET << endl;
			return false;
		}

		if (appointment->addSymptom(symptom))
			return true;
		else
		{
			cout << RED << "Error: Symptom already exists for this appointment." << RESET << endl;
			return false;
		}
	}
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}
}

bool AppointmentManager::removeSymptomFromAppointment(int appointmentID, Symptom symptom)
{
	Appointment* appointment = appointmentTree.search(appointmentID);
	if (appointment)
	{
		if (appointment->status != "Scheduled")
		{
			cout << RED << "Error: Symptoms can only be modified for Scheduled appointments." << RESET << endl;
			return false;
		}

		if (appointment->getSymptoms().size() <= 1)
		{
			cout << RED << "Error: At least one symptom is required. Cannot remove the last remaining symptom." << RESET << endl;
			return false;
		}

		if (appointment->removeSymptom(symptom))
			return true;
		else
		{
			cout << RED << "Error: Symptom not found for this appointment." << RESET << endl;
			return false;
		}
	}
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}
}

bool AppointmentManager::setAppointmentWaiting(int appointmentID)
{
	Appointment* appointment = appointmentTree.search(appointmentID);

	if (appointment)
	{
		appointment->status = "Waiting";
		return true;
	}
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}
}

// Assigns a doctor only while the appointment is waiting and unassigned
bool AppointmentManager::assignDoctor(int appointmentID, int doctorID)
{
	if (appointmentID <= 0 || doctorID <= 0)
		return false;

	Appointment* appointment = appointmentTree.search(appointmentID);
	if (!appointment)
		return false;

	if (appointment->hasAssignedDoctor() || appointment->status != "Waiting")
		return false;

	appointment->doctorID = doctorID;
	appointment->status = "Assigned";
	return true;
}

// Restores Waiting status if a downstream assignment step fails
bool AppointmentManager::revertAssignmentToWaiting(int appointmentID)
{
	if (appointmentID <= 0)
		return false;

	Appointment* appointment = appointmentTree.search(appointmentID);
	if (!appointment || appointment->status != "Assigned")
		return false;

	appointment->doctorID = -1;
	appointment->status = "Waiting";
	return true;
}

// Restores Waiting status if waiting-list removal fails during cancellation
bool AppointmentManager::revertCancellationToWaiting(int appointmentID)
{
	if (appointmentID <= 0)
		return false;

	Appointment* appointment = appointmentTree.search(appointmentID);
	if (!appointment || appointment->status != "Cancelled")
		return false;

	appointment->status = "Waiting";
	return true;
}

bool AppointmentManager::cancelAppointment(int appointmentID)
{
	Appointment* appointment = appointmentTree.search(appointmentID);

	if (appointment)
	{
		// Completed or already cancelled appointments cannot be cancelled
		if (appointment->status == "Completed" || appointment->status == "Cancelled")
			return false;

		if (appointment->status == "Assigned")
			appointment->doctorID = -1;

		appointment->status = "Cancelled";
		return true;
	}
	else
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}
}

// Completes an Assigned appointment after validating verdict and status
bool AppointmentManager::completeAppointment(int appointmentID, const string& verdict)
{
	if (appointmentID <= 0 || !Appointment::isValidVerdict(verdict))
		return false;

	Appointment* appointment = appointmentTree.search(appointmentID);
	if (!appointment)
	{
		cout << RED << "Error: Appointment with ID " << appointmentID << " not found." << RESET << endl;
		return false;
	}

	if (appointment->status != "Assigned" || !appointment->hasAssignedDoctor())
		return false;

	if (!appointment->setVerdict(verdict))
		return false;

	appointment->status = "Completed";
	return true;
}

// Restores Assigned status and default verdict if completion rollback is needed
bool AppointmentManager::revertCompletionToAssigned(int appointmentID)
{
	if (appointmentID <= 0)
		return false;

	Appointment* appointment = appointmentTree.search(appointmentID);
	if (!appointment || appointment->status != "Completed")
		return false;

	appointment->verdict = "No Verdict";
	appointment->status = "Assigned";
	return true;
}

vector<Appointment> AppointmentManager::getAssignedAppointmentsForDoctor(int doctorID) const
{
	if (doctorID <= 0)
		return vector<Appointment>();

	return appointmentTree.getAppointmentsByDoctorAndStatus(doctorID, "Assigned");
}

bool AppointmentManager::hasAssignedAppointments(int doctorID) const
{
	if (doctorID <= 0)
		return false;

	return appointmentTree.hasDoctorAppointmentWithStatus(doctorID, "Assigned");
}

bool AppointmentManager::hasAppointmentsForDepartment(int departmentID) const
{
	if (departmentID <= 0)
		return false;

	return appointmentTree.hasDepartmentAppointments(departmentID);
}

bool AppointmentManager::hasAppointmentsForPatient(int patientID) const
{
	if (patientID <= 0)
		return false;

	return appointmentTree.hasPatientAppointments(patientID);
}

vector<Appointment> AppointmentManager::getAppointmentsByPatientID(int patientID) const
{
	if (patientID <= 0)
		return vector<Appointment>();

	return appointmentTree.getAppointmentsByPatientID(patientID);
}

vector<Appointment> AppointmentManager::getAllAppointments() const
{
	return appointmentTree.getAllAppointments();
}

vector<BST::NodeSnapshot> AppointmentManager::getTreeSnapshot() const
{
	return appointmentTree.getTreeSnapshot();
}

void AppointmentManager::displayAppointments()
{ appointmentTree.display(); }