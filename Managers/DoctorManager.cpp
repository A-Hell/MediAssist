#include "DoctorManager.h"

// Doctor Management Functions

int DoctorManager::registerDoctor(int departmentId, const string& name, const string& phone, const string& specialization, bool availability) 
{
	Doctor newDoctor(departmentId, name, phone, specialization, availability);
	doctors.push_back(newDoctor);
	return newDoctor.getDoctorId();
}

bool DoctorManager::removeDoctor(int doctorId) 
{
	size_t size = doctors.size();

	for (size_t i = 0; i < size; ++i)
		if (doctors[i].getDoctorId() == doctorId)
		{
			doctors.erase(doctors.begin() + i);
			return true;
		}
	return false;
}

bool DoctorManager::doctorExists(int doctorId) const
{
	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i)
		if (doctors[i].getDoctorId() == doctorId)
			return true;
	return false;
}

Doctor* DoctorManager::searchDoctor(int doctorId)
{
	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i) 
		if (doctors[i].getDoctorId() == doctorId)
			return &doctors[i];
	return nullptr;
}

// Returns the first available doctor belonging to the given department
Doctor* DoctorManager::findAvailableDoctor(int departmentId)
{
	if (departmentId <= 0)
		return nullptr;

	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i)
	{
		if (doctors[i].getDepartmentId() == departmentId && doctors[i].isAvailable())
			return &doctors[i];
	}
	return nullptr;
}

// Returns all available doctors in the given department in stored order
vector<Doctor*> DoctorManager::getAvailableDoctorsByDepartment(int departmentId)
{
	vector<Doctor*> available;
	if (departmentId <= 0)
		return available;

	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i)
	{
		if (doctors[i].getDepartmentId() == departmentId && doctors[i].isAvailable())
			available.push_back(&doctors[i]);
	}
	return available;
}

vector<Doctor> DoctorManager::getAllDoctors() const
{
	return doctors;
}

// Update Functions for Doctor Attributes

bool DoctorManager::updateDoctorDepartment(int doctorId, int newDepartmentId) 
{
	Doctor* doctor = searchDoctor(doctorId);
	if (doctor)
	{
		doctor->setDepartmentId(newDepartmentId);
		return true;
	}
	return false;
}

bool DoctorManager::updateDoctorName(int doctorId, const string& newName) 
{
	Doctor* doctor = searchDoctor(doctorId);
	if (doctor)
	{
		doctor->setName(newName);
		return true;
	}
	return false;
}

bool DoctorManager::updateDoctorPhone(int doctorId, const string& newPhone) 
{
	Doctor* doctor = searchDoctor(doctorId);
	if (doctor)
	{
		doctor->setPhone(newPhone);
		return true;
	}
	return false;
}

bool DoctorManager::updateDoctorSpecialization(int doctorId, const string& newSpecialization) 
{
	Doctor* doctor = searchDoctor(doctorId);
	if (doctor)
	{
		doctor->setSpecialization(newSpecialization);
		return true;
	}
	return false;
}

bool DoctorManager::updateDoctorAvailability(int doctorId, bool newAvailability) 
{
	Doctor* doctor = searchDoctor(doctorId);
	if (doctor)
	{
		doctor->setAvailability(newAvailability);
		return true;
	}
	return false;
}

// Display Functions

void DoctorManager::displayDoctors() 
{
	if (doctors.empty())
	{
		cout << RED << "No doctors registered." << RESET << endl;
		return;
	}

	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i) 
		cout << doctors[i] << endl;
}

void DoctorManager::displayAvailableDoctors() 
{
	bool found = false;
	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i) 
		if (doctors[i].isAvailable()) 
		{
			cout << doctors[i] << endl;
			found = true;
		}
	if (!found)
		cout << RED << "No available doctors found." << RESET << endl;
}

void DoctorManager::displayDoctorsByDepartment(int departmentID) 
{
	bool found = false;
	size_t size = doctors.size();
	for (size_t i = 0; i < size; ++i) 
		if (doctors[i].getDepartmentId() == departmentID) 
		{
			cout << doctors[i] << endl;
			found = true;
		}
	if (!found)
		cout << RED << "No doctors found in department ID " << departmentID << "." << RESET << endl;
}