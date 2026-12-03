
#include "CLI.h"

// Constructor that takes a reference to an existing HospitalSystem instance
CLI::CLI(HospitalSystem& hospital) : hospital(hospital), running(false) {}

// Starts the CLI 
void CLI::run() 
{
	running = true;
	handleMainMenu();
}

// ---------- Menu Functions ----------

void CLI::handleMainMenu()
{
	int choice;
	do {
		showMainMenu();

		cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
		cin >> choice;
		cout << RESET;

		switch (choice) {
		case 1:
			handlePatientMenu();
			break;
		case 2:
			handleAppointmentMenu();
			break;
		case 3:
			handleDoctorMenu();
			break;
		case 4:
			handleDepartmentMenu();
			break;
		case 5:
			handleWaitingListMenu();
			break;
		case 6:
			displayReportsAndStatistics();
			createPause("\nPress Enter to return to the Main Menu...");
			break;
		case 0:
			Exit();
			break;
		default:
			cout << "Invalid choice. Please try again." << endl;
		}
	} while (choice != 0 && running);
}

void CLI::showMainMenu()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Main Menu:" + RESET << endl;
	cout << "1: Patient Menu" << endl;
	cout << "2: Appointment Menu" << endl;
	cout << "3: Doctor Menu" << endl;
	cout << "4: Department Menu" << endl;
	cout << "5: Waiting List Menu" << endl;
	cout << "6. Reports and Statistics" << endl;
	cout << "0: Exit" << endl;
}

// ---------- Patient Menu Functions ----------
void CLI::handlePatientMenu()
{
	int choice;
	do {
		showPatientMenu();

		cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
		cin >> choice;
		cout << RESET;

		switch (choice) {
		case 1:
			registerPatient();
			break;
		case 2:
			displayPatientDetails();
			break;
		case 3:
			handlePatientUpdation();
			break;
		case 4:
			removePatient();
			break;
		case 5:
			displayPatientHistory();
			break;
		case 99:
			return;
		case 0:
			Exit();
			break;
		default:
			cout << "Invalid choice. Please try again." << endl;
		}
	} while (choice != 0 && choice != 99 && running);
}

void CLI::showPatientMenu()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Patient Menu:" + RESET << endl;
	cout << "1: Register Patient" << endl;
	cout << "2: Display Patient Details" << endl;
	cout << "3: Update Patient Details" << endl;
	cout << "4: Remove Patient" << endl;
	cout << "5: View Patient History" << endl;
	cout << "99: Go back" << endl;
	cout << "0: Exit" << endl;
}

void CLI::registerPatient()
{
	clearScreen();
	string name, gender, phone, address;
	int age;
	double height, weight;

	cout << BOLD + UNDERLINE + "Register New Patient:" + RESET << endl;

	cout << BOLD + GREEN + "Enter patient name: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, name);

	cout << RESET << BOLD + GREEN + "Enter patient age: " + RESET + GRAY + ITALIC;
	cin >> age;

	cout << RESET << BOLD + GREEN + "Enter patient gender: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, gender);

	cout << RESET << BOLD + GREEN + "Enter patient height (in cm): " + RESET + GRAY + ITALIC;
	cin >> height;

	cout << RESET << BOLD + GREEN + "Enter patient weight (in kg): " + RESET + GRAY + ITALIC;
	cin >> weight;

	cout << RESET << BOLD + GREEN + "Enter patient phone number: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, phone);

	cout << RESET << BOLD + GREEN + "Enter patient address: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, address);
	cout << RESET;

	int ID = hospital.registerPatient(name, age, gender, phone, address, height, weight);
	
	if (ID != -1) {
		cout << DYELLOW + BOLD + "Patient registered successfully with ID: " << ID << RESET << endl;
	} else {
		cout << "Failed to register patient." << endl;
	}

	createPause("\nPress Enter to return to the Patient Menu...");
}

void CLI::displayPatientDetails()
{
	clearScreen();

	int patientID;
	cout << BOLD + GREEN + "Enter Patient ID to display details: " + RESET + GRAY + ITALIC;
	cin >> patientID;
	cout << RESET;

	const Patient* patient = hospital.findPatient(patientID);
	if (patient) {
		cout << *patient;
	} else {
		cout << RED + BOLD + "Patient with ID " << patientID << " not found." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Patient Menu...");
}

void CLI::displayPatientHistory()
{
	clearScreen();

	int patientID;

	cout << BOLD + GREEN + "Enter Patient ID: " + RESET;
	cin >> patientID;

	const Patient* patient = hospital.findPatient(patientID);

	if (patient == nullptr)
	{
		cout << RED + BOLD
			+ "Patient with ID " << patientID
			<< " not found." + RESET << endl;

		createPause("\nPress Enter to return to the Patient Menu...");
		return;
	}

	vector<Appointment> history =
		hospital.getPatientAppointmentHistory(patientID);

	clearScreen();

	cout << BOLD + UNDERLINE
		+ "Patient Appointment History" + RESET << endl;

	cout << BOLD + "Patient Name: " + RESET
		<< patient->getName() << endl;

	cout << BOLD + "Patient ID: " + RESET
		<< patientID << endl;

	cout << BOLD + "Total Appointments: " + RESET
		<< history.size() << endl;

	if (history.empty())
	{
		cout << YELLOW
			<< "\nNo appointment history found for this patient."
			<< RESET << endl;
	}
	else
	{
		for (size_t i = 0; i < history.size(); i++)
		{
			cout << "\n----------------------------------" << endl;

			cout << BOLD + "Appointment #" << i + 1
				<< RESET << endl << endl;

			cout << history[i];
		}

		cout << "\n----------------------------------" << endl;
	}

	createPause("\nPress Enter to return to the Patient Menu...");
}


void CLI::removePatient()
{
	clearScreen();

	int patientID;
	cout << BOLD + GREEN + "Enter ID of Patient to remove: " + RESET + GRAY + ITALIC;
	cin >> patientID;
	cout << RESET;

	if (hospital.removePatient(patientID)) {
		cout << DYELLOW + BOLD + "Patient removed successfully!" << endl;
	}
	else {
		cout << RED + BOLD + "Failed to remove Patient with ID " << patientID << RESET << endl;
	}

	createPause("\nPress Enter to return to the Patient Menu...");
}

void CLI::handlePatientUpdation()
{
	int choice, patientID;
	int temp1;
	double temp2;
	string temp3;

	cout << BOLD + GREEN + "Enter Patient ID to update details: " + RESET + GRAY + ITALIC;
	cin >> patientID;
	cout << RESET;

	const Patient* patient = hospital.findPatient(patientID);

	if (patient)
	{
		do {
			clearScreen();
			cout << BOLD + UNDERLINE + "Update Patient Details:" + RESET << endl;
			cout << "1: Update Name "<< "( Current: " << patient->getName() << " )" << endl;
			cout << "2: Update Age " << "( Current: " << patient->getAge() << " )" << endl;
			cout << "3: Update Gender " << "( Current: " << patient->getGender() << " )" << endl;
			cout << "4: Update Height " << "( Current: " << patient->getHeight() << " )" << endl;
			cout << "5: Update Weight " << "( Current: " << patient->getWeight() << " )" << endl;
			cout << "6: Update Phone number " << "( Current: " << patient->getPhone() << " )" << endl;
			cout << "7: Update Address " << "( Current: " << patient->getAddress() << " )" << endl;
			cout << "99: Go Back" << endl;
			cout << "0: Exit" << endl;

			cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
			cin >> choice;
			cout << RESET;

			switch (choice) 
			{
			case 1:
				cout << BOLD + GREEN + "\nEnter new name: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updatePatientName(patientID, temp3)){
					cout << DYELLOW + BOLD + "Patient name updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update patient name." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 2:
				cout << BOLD + GREEN + "\nEnter new age: " + RESET + GRAY + ITALIC;
				cin >> temp1;
				cout << RESET;
				if (hospital.updatePatientAge(patientID, temp1)){
					cout << DYELLOW + BOLD + "Patient age updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update patient age." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 3:
				cout << BOLD + GREEN + "\nEnter new gender: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updatePatientGender(patientID, temp3)){
					cout << DYELLOW + BOLD + "Patient Gender updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update patient Gender." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 4:
				cout << BOLD + GREEN + "\nEnter new height: " + RESET + GRAY + ITALIC;
				cin >> temp2;
				cout << RESET;
				if (hospital.updatePatientHeight(patientID, temp2)){
					cout << DYELLOW + BOLD + "Patient height updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update patient height." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 5:
				cout << BOLD + GREEN + "\nEnter new weight: " + RESET + GRAY + ITALIC;
				cin >> temp2;
				cout << RESET;
				if (hospital.updatePatientWeight(patientID, temp2)) {
					cout << DYELLOW + BOLD + "Patient weight updated successfully." << RESET << endl;
				} else {
					cout << RED + BOLD + "Failed to update patient weight." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 6:
				cout << BOLD + GREEN + "\nEnter new phone number: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updatePatientPhone(patientID, temp3)) {
					cout << DYELLOW + BOLD + "Patient phone number updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update patient phone number." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 7:
				cout << BOLD + GREEN + "\nEnter new address: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if( hospital.updatePatientAddress(patientID, temp3) ) {
					cout << DYELLOW + BOLD + "Patient address updated successfully." << RESET << endl;
				} else {
					cout << RED + BOLD + "Failed to update patient address." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 99:
				break;
			case 0:
				Exit();
				break;
			default:
				cout << "Invalid choice. Please try again." << endl;
			}
		} while (choice != 0 && choice != 99 && running);
	}
	else
		cout << RED + BOLD + "Patient with ID " << patientID << " not found." << RESET << endl;

	createPause("\nPress Enter to return to the Patient Menu...");
}


// ---------- Appointment Menu Functions ----------

void CLI::handleAppointmentMenu()
{
	int choice;
	do {
		showAppointmentMenu();

		cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
		cin >> choice;
		cout << RESET;

		switch (choice) {
		case 1:
			registerAppointment();
			break;
		case 2:
			displayAppointmentDetails();
			break;
		case 3:
			handleAppointmentUpdation();
			break;
		case 4:
			clearScreen();
			cout << BOLD + UNDERLINE + "All Appointments:" + RESET << endl;
			hospital.displayAllAppointments();
			createPause("\nPress Enter to return to the Appointment Menu...");
			break;
		case 5:
			cancelAppointment();
			break;
		case 99:
			return;
		case 0:
			Exit();
			break;
		default:
			cout << "Invalid choice. Please try again." << endl;
		}
	} while (choice != 0 && choice != 99 && running);
}

void CLI::showAppointmentMenu()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Appointment Menu:" + RESET << endl;
	cout << "1: Register Appointment" << endl;
	cout << "2: Display Appointment Details" << endl;
	cout << "3: Update Appointment Details" << endl;
	cout << "4: Display All Appointments" << endl;
	cout << "5: Cancel Appointment" << endl;
	cout << "99: Go back" << endl;
	cout << "0: Exit" << endl;
}

void CLI::registerAppointment()
{
	clearScreen();
	int patientID = -1, departmentID = -1;
	string date, time, departmentName;
	vector<Symptom> symptoms, available;
	vector<pair<int, string>> departments = hospital.getAllDepartmentsIdName();

	cout << BOLD + UNDERLINE + "Register New Appointment:" + RESET << endl;

	if (departments.empty()) {
		cout << RED + BOLD + "No departments registered. Cannot create appointment." + RESET << endl;
		createPause("\nPress Enter to return to the Appointment Menu...");
		return;
	}

	// Validate each field immediately before moving to the next
	while (true) {
		cout << BOLD + GREEN + "Enter Patient ID: " + RESET + GRAY + ITALIC;
		cin >> patientID;
		cout << RESET;

		if (cin.fail()) {
			if (cin.eof()) return;
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << RED + BOLD + "Invalid Patient ID. Please enter a numeric ID." + RESET << endl;
			continue;
		}

		if (!hospital.patientExists(patientID)) {
			cout << RED + BOLD + "Patient with ID " << patientID << " not found. Please try again." + RESET << endl;
			continue;
		}
		break;
	}

	cout << RESET << BOLD + GREEN + "Available Departments:" + RESET << endl;
	for (size_t i = 0; i < departments.size(); ++i) {
		cout << "ID " << departments[i].first << ": " << departments[i].second << endl;
	}

	while (true) {
		cout << RESET << BOLD + GREEN + "Enter Department ID: " + RESET + GRAY + ITALIC;
		cin >> departmentID;
		cout << RESET;

		if (cin.fail()) {
			if (cin.eof()) return;
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << RED + BOLD + "Invalid Department ID. Please enter a numeric ID." + RESET << endl;
			continue;
		}

		Department* dept = hospital.findDepartment(departmentID);
		if (dept == nullptr) {
			cout << RED + BOLD + "Department with ID " << departmentID << " not found. Please try again." + RESET << endl;
			continue;
		}

		departmentName = dept->getName();
		available = hospital.getAvailableSymptoms(departmentName);
		if (available.empty()) {
			cout << RED + BOLD + "Department '" << departmentName << "' has no available symptoms configured. Please choose another department." + RESET << endl;
			continue;
		}
		break;
	}

	// Symptom selection
	do
	{
		clearScreen();
		cout << BOLD + UNDERLINE + "Register New Appointment:" + RESET << endl;

		size_t symptomCount = available.size();
		size_t chosenCount = symptoms.size();
		cout << RESET << BOLD + GREEN + "Available Symptoms for " + departmentName + ":" + RESET << endl;
		for (size_t i = 0; i < symptomCount; ++i) {
			cout << i + 1 << ": " << hospital.symptomToString(available[i]) << endl;
		}
		// Display Chosen Symptoms
		cout << RESET << BOLD + GREEN + "Chosen Symptoms (Enter Negative Index To remove):" + RESET << endl;
		if (chosenCount == 0) {
			cout << GRAY + ITALIC + "None" << RESET << endl;
		}
		for (size_t i = 0; i < chosenCount; ++i) {
			cout << RED << -1 * int(i + 1) << RESET + ": " << hospital.symptomToString(symptoms[i]) << endl;
		}

		int symptomChoice;
		cout << RESET << BOLD + GREEN + "Choose a Symptom (or 0 to finish): " + RESET + GRAY + ITALIC;
		cin >> symptomChoice;
		cout << RESET;

		if (cin.fail()) {
			if (cin.eof()) return;
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << RED + BOLD + "Invalid input. Please enter a symptom number." + RESET << endl;
			cout << "\nPress Enter to continue...";
			cin.get();
			continue;
		}

		if (symptomChoice == 0) {
			if (symptoms.empty()) {
				cout << RED + BOLD + "At least one symptom is required. Please select a symptom before finishing." + RESET << endl;
				createPause("\nPress Enter to continue...");
				continue;
			}
			break;
		}
		else if (symptomChoice > 0 && static_cast<size_t>(symptomChoice) <= symptomCount) {
			Symptom chosen = available[symptomChoice - 1];
			bool isDuplicate = false;
			for (size_t i = 0; i < symptoms.size(); ++i) {
				if (symptoms[i] == chosen) {
					isDuplicate = true;
					break;
				}
			}

			if (isDuplicate) {
				cout << RED + BOLD + "Duplicate symptom. '" << hospital.symptomToString(chosen) << "' is already selected." + RESET << endl;
				createPause("\nPress Enter to continue...");
			}
			else {
				symptoms.push_back(chosen);
				cout << DYELLOW + BOLD + "Symptom added." << RESET << endl;
			}
		}
		else if (symptomChoice < 0 && static_cast<size_t>(-1 * symptomChoice) <= chosenCount) {
			int indexToRemove = -1 * symptomChoice - 1;
			symptoms.erase(symptoms.begin() + indexToRemove);
			cout << DYELLOW + BOLD + "Symptom removed." << RESET << endl;
		}
		else {
			cout << RED + BOLD + "Invalid symptom selection. Please try again." + RESET << endl;
			createPause("\nPress Enter to continue...");
		}
	} while (true);

	clearInputBuffer();
	while (true) {
		cout << RESET << BOLD + GREEN + "Enter Appointment Date (YYYY-MM-DD): " + RESET + GRAY + ITALIC;
		if (!getline(cin, date)) return;
		cout << RESET;

		if (!isValidDate(date)) {
			cout << RED + BOLD + "Invalid date. Please use YYYY-MM-DD with a valid calendar date." + RESET << endl;
			continue;
		}
		break;
	}

	while (true) {
		cout << RESET << BOLD + GREEN + "Enter Appointment Time (HH:MM): " + RESET + GRAY + ITALIC;
		if (!getline(cin, time)) return;
		cout << RESET;

		if (!isValidTime(time)) {
			cout << RED + BOLD + "Invalid time. Please use HH:MM (00:00 - 23:59)." + RESET << endl;
			continue;
		}
		break;
	}

	int ID = hospital.createAppointment(patientID, departmentID, symptoms, date, time);
	if (ID != -1) {
		cout << DYELLOW + BOLD + "Appointment registered successfully with ID: " << ID << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to register appointment." << RESET << endl;
	}
	createPause("\nPress Enter to return to the Appointment Menu...");
}

void CLI::displayAppointmentDetails()
{
	clearScreen();
	int appointmentID;
	cout << BOLD + GREEN + "Enter Appointment ID to display details: " + RESET + GRAY + ITALIC;
	cin >> appointmentID;
	cout << RESET;
	const Appointment* appointment = hospital.findAppointment(appointmentID);
	if (appointment) {
		cout << *appointment;
	}
	else {
		cout << RED + BOLD + "Appointment with ID " << appointmentID << " not found." << RESET << endl;
	}
	createPause("\nPress Enter to return to the Appointment Menu...");
}

void CLI::handleAppointmentUpdation()
{
	int choice, appointmentID;
	string temp3;

	cout << BOLD + GREEN + "Enter Appointment ID to update details: " + RESET + GRAY + ITALIC;
	cin >> appointmentID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Appointment ID input." + RESET << endl;
		cout << "\nPress Enter to return to the Appointment Menu...";
		cin.get();
		return;
	}

	const Appointment* appointment = hospital.findAppointment(appointmentID);
	if (appointment)
	{
		do {
			// Refresh pointer each iteration because BST date/time updates reinsert the node
			appointment = hospital.findAppointment(appointmentID);
			if (!appointment) {
				break;
			}

			clearScreen();
			cout << BOLD + UNDERLINE + "Update Appointment Details:" + RESET << endl;
			cout << BOLD + "Status: " + RESET << appointment->getStatus() << endl;
			cout << BOLD + "Current Symptoms: " + RESET;
			{
				const vector<Symptom>& curSymptoms = appointment->getSymptoms();
				if (curSymptoms.empty()) {
					cout << GRAY + ITALIC + "None" + RESET;
				}
				else {
					for (size_t i = 0; i < curSymptoms.size(); ++i) {
						cout << hospital.symptomToString(curSymptoms[i]);
						if (i + 1 < curSymptoms.size()) {
							cout << ", ";
						}
					}
				}
				cout << endl;
			}
			cout << "1: Update Date" << "( Current: " << appointment->getAppointmentDate() << " )" << endl;
			cout << "2: Update Time" << "( Current: " << appointment->getAppointmentTime() << " )" << endl;
			cout << "3: Update Symptoms" << endl;
			cout << "99: Go Back" << endl;
			cout << "0: Exit" << endl;

			cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
			cin >> choice;
			cout << RESET;

			if (cin.fail()) {
				cin.clear();
				cin.ignore(numeric_limits<streamsize>::max(), '\n');
				cout << RED + BOLD + "Invalid input. Please enter a number." + RESET << endl;
				cout << "\nPress Enter to continue...";
				cin.get();
				continue;
			}

			switch (choice)
			{
			case 1:
				if (appointment->getStatus() != "Scheduled") {
					cout << RED + BOLD + "\nOnly Scheduled appointments can update their date (current status: "
						<< appointment->getStatus() << ")." + RESET << endl;
					createPause("\nPress Enter to return to continue...");
					break;
				}
				cout << BOLD + GREEN + "\nEnter new Date: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateAppointmentDate(appointmentID, temp3)) {
					cout << DYELLOW + BOLD + "Appointment date updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update appointment date." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 2:
				if (appointment->getStatus() != "Scheduled") {
					cout << RED + BOLD + "\nOnly Scheduled appointments can update their time (current status: "
						<< appointment->getStatus() << ")." + RESET << endl;
					createPause("\nPress Enter to return to continue...");
					break;
				}
				cout << BOLD + GREEN + "\nEnter new Time: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateAppointmentTime(appointmentID, temp3)) {
					cout << DYELLOW + BOLD + "Appointment time updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update appointment time." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 3:
				handleAppointmentSymptomUpdation(appointmentID);
				break;

			case 99:
				return;
			case 0:
				Exit();
				break;
			default:
				cout << "Invalid choice. Please try again." << endl;
			}
		} while (choice != 0 && choice != 99 && running);
	}
	else
		cout << RED + BOLD + "Appointment with ID " << appointmentID << " not found." << RESET << endl;

	createPause("\nPress Enter to return to the Appointment Menu...");
}

// Edits symptoms for a Scheduled appointment using its department's symptom list
void CLI::handleAppointmentSymptomUpdation(int appointmentID)
{
	while (true)
	{
		const Appointment* appointment = hospital.findAppointment(appointmentID);
		if (!appointment) {
			cout << RED + BOLD + "Appointment not found." + RESET << endl;
			createPause("\nPress Enter to continue...");
			return;
		}

		if (appointment->getStatus() != "Scheduled") {
			cout << RED + BOLD + "\nSymptoms are locked because the appointment status is "
				<< appointment->getStatus() << " (must be Scheduled)." + RESET << endl;
			createPause("\nPress Enter to continue...");
			return;
		}

		Department* department = hospital.findDepartment(appointment->getDepartmentID());
		if (!department) {
			cout << RED + BOLD + "Appointment department not found." + RESET << endl;
			createPause("\nPress Enter to continue...");
			return;
		}

		string departmentName = department->getName();
		vector<Symptom> available = hospital.getAvailableSymptoms(departmentName);
		const vector<Symptom>& currentSymptoms = appointment->getSymptoms();

		clearScreen();
		cout << BOLD + UNDERLINE + "Update Appointment Symptoms (ID: " << appointmentID << "):" + RESET << endl;
		cout << BOLD + "Department: " + RESET << departmentName << endl;

		cout << RESET << BOLD + GREEN + "Available Symptoms for " + departmentName + ":" + RESET << endl;
		for (size_t i = 0; i < available.size(); ++i) {
			cout << (i + 1) << ": " << hospital.symptomToString(available[i]) << endl;
		}

		cout << RESET << BOLD + GREEN + "Current Symptoms (Enter Negative Index To Remove):" + RESET << endl;
		if (currentSymptoms.empty()) {
			cout << GRAY + ITALIC + "None" << RESET << endl;
		}
		for (size_t i = 0; i < currentSymptoms.size(); ++i) {
			cout << RED << (-1 * static_cast<int>(i + 1)) << RESET + ": " << hospital.symptomToString(currentSymptoms[i]) << endl;
		}

		int symptomChoice;
		cout << RESET << BOLD + GREEN + "Choose a Symptom (or 0 to finish): " + RESET + GRAY + ITALIC;
		cin >> symptomChoice;
		cout << RESET;

		if (cin.fail()) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << RED + BOLD + "Invalid input. Please enter a number." + RESET << endl;
			cout << "\nPress Enter to continue...";
			cin.get();
			continue;
		}

		if (symptomChoice == 0) {
			return;
		}
		else if (symptomChoice > 0 && static_cast<size_t>(symptomChoice) <= available.size()) {
			Symptom chosen = available[symptomChoice - 1];
			if (hospital.addSymptomToAppointment(appointmentID, chosen)) {
				cout << DYELLOW + BOLD + "Symptom added: " << hospital.symptomToString(chosen) << RESET << endl;
			}
			else {
				cout << RED + BOLD + "Could not add symptom (duplicate or invalid for this appointment)." + RESET << endl;
			}
			createPause("\nPress Enter to continue...");
		}
		else if (symptomChoice < 0 && static_cast<size_t>(-1 * symptomChoice) <= currentSymptoms.size()) {
			Symptom toRemove = currentSymptoms[(-1 * symptomChoice) - 1];
			if (hospital.removeSymptomFromAppointment(appointmentID, toRemove)) {
				cout << DYELLOW + BOLD + "Symptom removed: " << hospital.symptomToString(toRemove) << RESET << endl;
			}
			else if (currentSymptoms.size() <= 1) {
				cout << RED + BOLD + "At least one symptom is required. Cannot remove the last remaining symptom." + RESET << endl;
			}
			else {
				cout << RED + BOLD + "Could not remove symptom (absent or appointment not Scheduled)." + RESET << endl;
			}
			createPause("\nPress Enter to continue...");
		}
		else {
			cout << RED + BOLD + "Invalid symptom choice. Symptom not found or out of range." + RESET << endl;
			createPause("\nPress Enter to continue...");
		}
	}
}

void CLI::cancelAppointment()
{
	clearScreen();
	int appointmentID;
	cout << BOLD + GREEN + "Enter Appointment ID to cancel: " + RESET + GRAY + ITALIC;
	cin >> appointmentID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Appointment ID input." + RESET << endl;
		cout << "\nPress Enter to return to the Appointment Menu...";
		cin.get();
		return;
	}

	if (hospital.cancelAppointment(appointmentID)) {
		cout << DYELLOW + BOLD + "Appointment cancelled successfully." << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to cancel appointment (it may not exist, or is already Completed/Cancelled)." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Appointment Menu...");
}


// ---------- Doctor Menu Functions ----------
void CLI::handleDoctorMenu()
{
	int choice;
	do {
		showDoctorMenu();

		cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
		cin >> choice;
		cout << RESET;

		switch (choice) {
		case 1:
			registerDoctor();
			break;
		case 2:
			displayDoctorDetails();
			break;
		case 3:
			handleDoctorUpdation();
			break;
		case 4:
			removeDoctor();
			break;
		case 5:
			clearScreen();
			cout <<BOLD + UNDERLINE + "All Doctors:" + RESET << endl;
			hospital.displayAllDoctors();
			createPause("\nPress Enter to return to the Doctor Menu...");
			break;
		case 6:
			clearScreen();
			cout <<BOLD + UNDERLINE + "Available Doctors:" + RESET << endl;
			hospital.displayAvailableDoctors();
			createPause("\nPress Enter to return to the Doctor Menu...");
			break;
		case 7:
			int departmentID;
			cout << BOLD + GREEN + "Enter Department ID to display doctors: " + RESET + GRAY + ITALIC;
			cin >> departmentID;
			cout << RESET << endl;

			hospital.displayDoctorsByDepartment(departmentID);
			createPause("\nPress Enter to return to the Doctor Menu...");
			break;
		case 8:
			viewAssignedPatients();
			break;
		case 9:
			provideConsultation();
			break;
		case 99:
			return;
		case 0:
			Exit();
			break;
		default:
			cout << "Invalid choice. Please try again." << endl;
		}
	} while (choice != 0 && choice != 99 && running);
}

void CLI::showDoctorMenu()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Doctor Menu:" + RESET << endl;
	cout << "1: Register Doctor" << endl;
	cout << "2: Display Doctor Details" << endl;
	cout << "3: Update Doctor Details" << endl;
	cout << "4: Remove Doctor" << endl;
	cout << "5: Display All Doctors" << endl;
	cout << "6: Display Available Doctors" << endl;
	cout << "7: Display Doctors by Department" << endl;
	cout << "8: View Assigned Patients" << endl;
	cout << "9: Provide Consultation" << endl;
	cout << "99: Go back" << endl;
	cout << "0: Exit" << endl;
}

void CLI::registerDoctor()
{
	clearScreen();
	string name, phone, specialization;
	int departmentID;

	cout << BOLD + UNDERLINE + "Register New Doctor:" + RESET << endl;
	cout << BOLD + GREEN + "Enter Doctor's name: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, name);

	cout << RESET << BOLD + GREEN + "Enter Doctor's department ID: " + RESET + GRAY + ITALIC;
	cin >> departmentID;

	cout << RESET << BOLD + GREEN + "Enter Doctor's phone number: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, phone);

	cout << RESET << BOLD + GREEN + "Enter Doctor's specialization: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, specialization);
	cout << RESET;

	int ID = hospital.registerDoctor(departmentID, name, phone, specialization);

	if (ID != -1) {
		cout << DYELLOW + BOLD + "Doctor registered successfully with ID: " << ID << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to register doctor." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Patient Menu...");
}

void CLI::displayDoctorDetails()
{
	clearScreen();

	int doctorID;
	cout << BOLD + GREEN + "Enter Doctor ID to display details: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;

	Doctor* doctor = hospital.findDoctor(doctorID);
	if (doctor) {
		cout << *doctor;
	}
	else {
		cout << RED + BOLD + "Doctor with ID " << doctorID << " not found." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Doctor Menu...");
}

void CLI::removeDoctor()
{
	clearScreen();

	int doctorID;
	cout << BOLD + GREEN + "Enter ID of Doctor to remove: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;

	if (hospital.removeDoctor(doctorID)) {
		cout << DYELLOW + BOLD + "Doctor removed successfully!" << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to remove Doctor with ID " << doctorID << RESET << endl;
	}

	createPause("\nPress Enter to return to the Doctor Menu...");
}

void CLI::handleDoctorUpdation()
{
	int choice, doctorID;
	int temp1;
	bool temp2;
	string temp3;

	cout << BOLD + GREEN + "Enter Doctor ID to update details: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;

	const Doctor* doctor = hospital.findDoctor(doctorID);
	if (doctor)
	{
		do {
			clearScreen();
			cout << BOLD + UNDERLINE + "Update Doctor Details:" + RESET << endl;
			cout << "1: Update Name " << "( Current: " << doctor->getName() << " )" << endl;
			cout << "2: Update Department " << "( Current: " << doctor->getDepartmentId() << " )" << endl;
			cout << "3: Update Phone number" << "( Current: " << doctor->getPhone() << " )" << endl;
			cout << "4: Update Specialization " << "( Current: " << doctor->getSpecialization() << " )" << endl;
			cout << "5: Update Availability " << "( Current: " << (doctor->isAvailable() ? "Available" : "Not Available") << " )" << endl;
			cout << "99: Go Back" << endl;
			cout << "0: Exit" << endl;

			cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
			cin >> choice;
			cout << RESET;

			switch (choice)
			{
			case 1:
				cout << BOLD + GREEN + "\nEnter new name: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateDoctorName(doctorID, temp3)) {
					cout << DYELLOW + BOLD + "Doctor name updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update doctor name." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 2:
				cout << BOLD + GREEN + "\nEnter new department ID: " + RESET + GRAY + ITALIC;
				cin >> temp1;
				cout << RESET;
				if (hospital.updateDoctorDepartment(doctorID, temp1)) {
					cout << DYELLOW + BOLD + "Doctor department updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update doctor department." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 3:
				cout << BOLD + GREEN + "\nEnter new phone number: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateDoctorPhone(doctorID, temp3)) {
					cout << DYELLOW + BOLD + "Doctor phone number updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update doctor phone number." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 4:
				cout << BOLD + GREEN + "\nEnter new specialization: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateDoctorSpecialization(doctorID, temp3)) {
					cout << DYELLOW + BOLD + "Doctor specialization updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update Doctor specialization." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 5:
				cout << BOLD + GREEN + "\nEnter new availability (1 for Available, 0 for Not Available): " + RESET + GRAY + ITALIC;
				cin >> temp2;
				cout << RESET;
				if (hospital.updateDoctorAvailability(doctorID, temp2)) {
					cout << DYELLOW + BOLD + "Doctor availability updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update Doctor's availability." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 99:
				return;
				break;
			case 0:
				Exit();
				break;
			default:
				cout << "Invalid choice. Please try again." << endl;
			}
		} while (choice != 0 && choice != 99 && running);
	}
	else
		cout << RED + BOLD + "Doctor with ID " << doctorID << " not found." << RESET << endl;

	createPause("\nPress Enter to return to the Doctor Menu...");
}

void CLI::printAssignedAppointments(const vector<AssignedAppointmentInfo>& assignedList) const
{
	for (size_t i = 0; i < assignedList.size(); ++i) {
		const Appointment& appt = assignedList[i].appointment;
		cout << "\n" << CYAN + BOLD + "[Assigned #" << (i + 1) << "]" + RESET << endl;
		cout << BOLD + "Patient Name: " + RESET << assignedList[i].patientName << endl;
		cout << BOLD + "Department: " + RESET << assignedList[i].departmentName << endl;
		cout << appt;
	}
}

void CLI::viewAssignedPatients()
{
	clearScreen();
	int doctorID;
	cout << BOLD + GREEN + "Enter Doctor ID to view assigned patients: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Doctor ID input." + RESET << endl;
		cout << "\nPress Enter to return to the Doctor Menu...";
		cin.get();
		return;
	}

	Doctor* doctor = hospital.findDoctor(doctorID);
	if (!doctor) {
		cout << RED + BOLD + "Doctor with ID " << doctorID << " not found." + RESET << endl;
		createPause("\nPress Enter to return to the Doctor Menu...");
		return;
	}

	vector<AssignedAppointmentInfo> assignedList;
	hospital.getAssignedAppointmentsForDoctor(doctorID, assignedList);

	cout << BOLD + UNDERLINE + "Assigned Patients - " << doctor->getName()
		<< " (ID: " << doctor->getDoctorId() << ")" + RESET << endl;

	if (assignedList.empty()) {
		cout << YELLOW + "No patients currently assigned to this doctor." + RESET << endl;
	}
	else {
		printAssignedAppointments(assignedList);
	}

	createPause("\nPress Enter to return to the Doctor Menu...");
}

void CLI::provideConsultation()
{
	clearScreen();
	int doctorID;
	cout << BOLD + UNDERLINE + "Provide Consultation:" + RESET << endl;
	cout << BOLD + GREEN + "Enter Doctor ID: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Doctor ID input." + RESET << endl;
		cout << "\nPress Enter to return to the Doctor Menu...";
		cin.get();
		return;
	}

	Doctor* doctor = hospital.findDoctor(doctorID);
	if (!doctor) {
		cout << RED + BOLD + "Doctor with ID " << doctorID << " not found." + RESET << endl;
		createPause("\nPress Enter to return to the Doctor Menu...");
		return;
	}

	vector<AssignedAppointmentInfo> assignedList;
	hospital.getAssignedAppointmentsForDoctor(doctorID, assignedList);

	cout << BOLD + "\nAssigned Appointments for " << doctor->getName()
		<< " (ID: " << doctor->getDoctorId() << "):" + RESET << endl;

	if (assignedList.empty()) {
		cout << YELLOW + "No assigned appointments found for this doctor." + RESET << endl;
		createPause("\nPress Enter to return to the Doctor Menu...");
		return;
	}

	printAssignedAppointments(assignedList);

	int appointmentID;
	cout << BOLD + GREEN + "\nEnter Appointment ID to consult: " + RESET + GRAY + ITALIC;
	cin >> appointmentID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Appointment ID input." + RESET << endl;
		cout << "\nPress Enter to return to the Doctor Menu...";
		cin.get();
		return;
	}

	// Find selected appointment within this doctor's assigned list
	int selectedIndex = -1;
	for (size_t i = 0; i < assignedList.size(); ++i) {
		if (assignedList[i].appointment.getAppointmentID() == appointmentID) {
			selectedIndex = static_cast<int>(i);
			break;
		}
	}

	if (selectedIndex == -1) {
		cout << RED + BOLD + "Appointment ID " << appointmentID
			<< " is not currently assigned to " << doctor->getName() << "." + RESET << endl;
		createPause("\nPress Enter to return to the Doctor Menu...");
		return;
	}

	clearScreen();
	cout << BOLD + UNDERLINE + "Consultation Details:" + RESET << endl;
	cout << BOLD + "Patient Name: " + RESET << assignedList[selectedIndex].patientName << endl;
	cout << BOLD + "Department: " + RESET << assignedList[selectedIndex].departmentName << endl;
	cout << assignedList[selectedIndex].appointment << endl;

	string verdict;
	cout << BOLD + GREEN + "Enter consultation verdict / prescription: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, verdict);
	cout << RESET;

	char confirm;
	cout << BOLD + GREEN + "Confirm consultation completion? (y/n): " + RESET + GRAY + ITALIC;
	cin >> confirm;
	cout << RESET;

	if (confirm != 'y' && confirm != 'Y') {
		cout << YELLOW + "Consultation completion cancelled. Appointment remains Assigned." + RESET << endl;
		createPause("\nPress Enter to return to the Doctor Menu...");
		return;
	}

	ConsultationResult result;
	if (hospital.completeConsultation(doctorID, appointmentID, verdict, result)) {
		cout << GREEN + BOLD + result.message + RESET << endl;
		cout << BOLD + "Appointment ID: " + RESET << result.appointmentID << endl;
		cout << BOLD + "Patient: " + RESET << result.patientName << " (ID: " << result.patientID << ")" << endl;
		cout << BOLD + "Doctor: " + RESET << result.doctorName << " (ID: " << result.doctorID << ") is now Available." << endl;
		cout << BOLD + "Saved Verdict: " + RESET << result.verdict << endl;
	}
	else {
		cout << RED + BOLD + "Consultation Failed: " << result.message + RESET << endl;
	}

	createPause("\nPress Enter to return to the Doctor Menu...");
}

// ---------- Department Menu Functions ----------
void CLI::handleDepartmentMenu()
{
	int choice = -1;
	int selectedDepartmentID = -1;

	do {
		showDepartmentMenu(selectedDepartmentID);

		cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
		cin >> choice;
		cout << RESET;

		if (cin.fail()) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << RED + BOLD + "Invalid input. Please enter a number." + RESET << endl;
			cout << "\nPress Enter to continue...";
			cin.get();
			continue;
		}

		switch (choice) {
		case 1:
			selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			break;
		case 2:
			registerDepartment();
			break;
		case 3:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			}
			if (selectedDepartmentID != -1) {
				displayDepartmentDetails(selectedDepartmentID);
			}
			break;
		case 4:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			}
			if (selectedDepartmentID != -1) {
				handleDepartmentUpdation(selectedDepartmentID);
			}
			break;
		case 5:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			}
			// Clear selection if the active department was removed
			if (selectedDepartmentID != -1 && removeDepartment(selectedDepartmentID)) {
				selectedDepartmentID = -1;
			}
			break;
		case 6:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			}
			if (selectedDepartmentID != -1) {
				addDoctorToDepartment(selectedDepartmentID);
			}
			break;
		case 7:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			}
			if (selectedDepartmentID != -1) {
				removeDoctorFromDepartment(selectedDepartmentID);
			}
			break;
		case 8:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department:", "Department Menu");
			}
			if (selectedDepartmentID != -1) {
				clearScreen();
				hospital.displayDepartmentDoctors(selectedDepartmentID);
				createPause("\nPress Enter to return to the Department Menu...");
			}
			break;
		case 9:
			clearScreen();

			cout << BOLD + UNDERLINE + "All Departments:" + RESET << endl;
			hospital.displayAllDepartments();
			createPause("\nPress Enter to return to the Department Menu...");
			break;
		case 10:
			addDepartmentConnection();
			break;
		case 11:
			removeDepartmentConnection();
			break;
		case 12:
			displayDepartmentGraph();
			break;
		case 13:
			displayDepartmentBFS();
			break;
		case 14:
			displayDepartmentDFS();
			break;

		case 99:
			return;
		case 0:
			Exit();
			break;
		default:
			cout << RED + BOLD + "Invalid choice. Please try again." + RESET << endl;
			createPause("\nPress Enter to continue...");
		}
	} while (choice != 0 && choice != 99 && running);
}

void CLI::showDepartmentMenu(int selectedDepartmentID)
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Department Menu:" + RESET << endl;
	printSelectedDepartmentStatus(selectedDepartmentID);
	cout << "1: Select Department" << endl;
	cout << "2: Register Department" << endl;
	cout << "3: Display Department Details" << endl;
	cout << "4: Update Department Details" << endl;
	cout << "5: Remove Department" << endl;
	cout << "6: Add Doctor to Department" << endl;
	cout << "7: Remove Doctor from Department" << endl;
	cout << "8: Display Doctors in Department" << endl;
	cout << "9: Display All Departments" << endl;
	cout << "10: Add Department Connection" << endl;
	cout << "11: Remove Department Connection" << endl;
	cout << "12: Display Department Graph" << endl;
	cout << "13: Department BFS" << endl;
	cout << "14: Department DFS" << endl;
	cout << "99: Go back" << endl;
	cout << "0: Exit" << endl;
}

void CLI::registerDepartment()
{
	string name, description, location;

	cout << BOLD + UNDERLINE + "Register New Patient:" + RESET << endl;

	cout << BOLD + GREEN + "Enter department name: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, name);

	cout << BOLD + GREEN + "Enter department description: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, description);

	cout << BOLD + GREEN + "Enter department location	: " + RESET + GRAY + ITALIC;
	clearInputBuffer();
	getline(cin, location);

	int departmentID = hospital.createDepartment(name, description, location);

	if (departmentID != -1) {
		cout << DYELLOW + BOLD + "Department registered successfully with ID: " << departmentID << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to register department." << RESET << endl;
	}
}

void CLI::displayDepartmentDetails(int departmentID)
{
	clearScreen();

	Department* department = hospital.findDepartment(departmentID);
	if (department) {
		cout << *department;
	}
	else {
		cout << RED + BOLD + "Department with ID " << departmentID << " not found." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::handleDepartmentUpdation(int departmentID)
{
	int choice;
	string temp3;

	const Department* department = hospital.findDepartment(departmentID);
	if (department)
	{
		do {
			clearScreen();
			cout << BOLD + UNDERLINE + "Update Department Details:" + RESET << endl;
			cout << "1: Update Name " << "( Current: " << department->getName() << " )" << endl;
			cout << "2: Update Description " << "( Current: " << department->getDescription() << " )" << endl;
			cout << "3: Update Location" << "( Current: " << department->getLocation() << " )" << endl;
			cout << "99: Go Back" << endl;
			cout << "0: Exit" << endl;

			cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
			cin >> choice;
			cout << RESET;

			switch (choice)
			{
			case 1:
				cout << BOLD + GREEN + "\nEnter new name: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateDepartmentName(departmentID, temp3)) {
					cout << DYELLOW + BOLD + "Department name updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update department name." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 2:
				cout << BOLD + GREEN + "\nEnter new name: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateDepartmentDescription(departmentID, temp3)) {
					cout << DYELLOW + BOLD + "Department description updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update department description." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 3:
				cout << BOLD + GREEN + "\nEnter new Location: " + RESET + GRAY + ITALIC;
				clearInputBuffer();
				getline(cin, temp3);
				cout << RESET;
				if (hospital.updateDepartmentLocation(departmentID, temp3)) {
					cout << DYELLOW + BOLD + "Department location updated successfully." << RESET << endl;
				}
				else {
					cout << RED + BOLD + "Failed to update department location." << RESET << endl;
				}
				createPause("\nPress Enter to return to continue...");
				break;

			case 99:
				return;
			case 0:
				Exit();
				break;
			default:
				cout << "Invalid choice. Please try again." << endl;
			}
		} while (choice != 0 && choice != 99 && running);
	}
	else
		cout << RED + BOLD + "Department with ID " << departmentID << " not found." << RESET << endl;

	createPause("\nPress Enter to return to the Department Menu...");
}

bool CLI::removeDepartment(int departmentID) {
	clearScreen();
	bool removed = hospital.removeDepartment(departmentID);
	if (removed) {
		cout << DYELLOW + BOLD + "Department removed successfully!" << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to remove Department with ID " << departmentID << RESET << endl;
	}
	createPause("\nPress Enter to return to the Department Menu...");
	return removed;
}

void CLI::addDoctorToDepartment(int departmentID) {
	clearScreen();
	int doctorID;

	cout << BOLD + GREEN + "Enter ID of Doctor to add: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;

	if (hospital.doctorExists(doctorID) && hospital.departmentExists(departmentID)) {
		if (hospital.addDoctorToDepartment(departmentID, doctorID)) {
			cout << DYELLOW + BOLD + "Doctor added to Department successfully!" << RESET << endl;
		}
		else {
			cout << RED + BOLD + "Failed to add Doctor to Department." << RESET << endl;
		}
	}
	else {
		cout << RED + BOLD + "Invalid Doctor ID or Department ID." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::removeDoctorFromDepartment(int departmentID) {
	clearScreen();
	int doctorID;
	cout << BOLD + GREEN + "Enter ID of Doctor to remove: " + RESET + GRAY + ITALIC;
	cin >> doctorID;
	cout << RESET;
	if (hospital.doctorExists(doctorID) && hospital.departmentExists(departmentID)) {
		if (hospital.removeDoctorFromDepartment(departmentID, doctorID)) {
			cout << DYELLOW + BOLD + "Doctor removed from Department successfully!" << RESET << endl;
		}
		else {
			cout << RED + BOLD + "Failed to remove Doctor from Department." << RESET << endl;
		}
	}
	else {
		cout << RED + BOLD + "Invalid Doctor ID or Department ID." << RESET << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::addDepartmentConnection()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Add Department Connection:" + RESET << endl;

	int sourceID, destinationID;
	cout << BOLD + GREEN + "Enter source Department ID: " + RESET + GRAY + ITALIC;
	cin >> sourceID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid input. Please enter a valid Department ID." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (!hospital.departmentExists(sourceID)) {
		cout << RED + BOLD + "Source Department ID " << sourceID << " does not exist." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	cout << BOLD + GREEN + "Enter destination Department ID: " + RESET + GRAY + ITALIC;
	cin >> destinationID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid input. Please enter a valid Department ID." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (!hospital.departmentExists(destinationID)) {
		cout << RED + BOLD + "Destination Department ID " << destinationID << " does not exist." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (hospital.addDepartmentConnection(sourceID, destinationID)) {
		cout << DYELLOW + BOLD + "Department connection added successfully (" << sourceID << " -> " << destinationID << ")." + RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to add department connection (connection may already exist)." + RESET << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::removeDepartmentConnection()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Remove Department Connection:" + RESET << endl;

	int sourceID, destinationID;
	cout << BOLD + GREEN + "Enter source Department ID: " + RESET + GRAY + ITALIC;
	cin >> sourceID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid input. Please enter a valid Department ID." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (!hospital.departmentExists(sourceID)) {
		cout << RED + BOLD + "Source Department ID " << sourceID << " does not exist." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	cout << BOLD + GREEN + "Enter destination Department ID: " + RESET + GRAY + ITALIC;
	cin >> destinationID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid input. Please enter a valid Department ID." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (!hospital.departmentExists(destinationID)) {
		cout << RED + BOLD + "Destination Department ID " << destinationID << " does not exist." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (hospital.removeDepartmentConnection(sourceID, destinationID)) {
		cout << DYELLOW + BOLD + "Department connection removed successfully (" << sourceID << " -> " << destinationID << ")." + RESET << endl;
	}
	else {
		cout << RED + BOLD + "Failed to remove department connection (connection does not exist)." + RESET << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::displayDepartmentGraph()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Department Graph:" + RESET << endl;
	hospital.displayDepartmentGraph();
	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::displayDepartmentBFS()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Department BFS Traversal:" + RESET << endl;

	int startID;
	cout << BOLD + GREEN + "Enter starting Department ID: " + RESET + GRAY + ITALIC;
	cin >> startID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid input. Please enter a valid Department ID." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (!hospital.departmentExists(startID)) {
		cout << RED + BOLD + "Department ID " << startID << " does not exist." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	vector<int> order = hospital.getDepartmentBFS(startID);
	if (order.empty()) {
		cout << YELLOW + "No departments reachable from Department ID " << startID << "." + RESET << endl;
	}
	else {
		cout << BOLD + "BFS Traversal Order: " + RESET;
		for (size_t i = 0; i < order.size(); i++) {
			cout << order[i];
			if (i + 1 < order.size()) {
				cout << " -> ";
			}
		}
		cout << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

void CLI::displayDepartmentDFS()
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Department DFS Traversal:" + RESET << endl;

	int startID;
	cout << BOLD + GREEN + "Enter starting Department ID: " + RESET + GRAY + ITALIC;
	cin >> startID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid input. Please enter a valid Department ID." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	if (!hospital.departmentExists(startID)) {
		cout << RED + BOLD + "Department ID " << startID << " does not exist." + RESET << endl;
		createPause("\nPress Enter to return to the Department Menu...");
		return;
	}

	vector<int> order = hospital.getDepartmentDFS(startID);
	if (order.empty()) {
		cout << YELLOW + "No departments reachable from Department ID " << startID << "." + RESET << endl;
	}
	else {
		cout << BOLD + "DFS Traversal Order: " + RESET;
		for (size_t i = 0; i < order.size(); i++) {
			cout << order[i];
			if (i + 1 < order.size()) {
				cout << " -> ";
			}
		}
		cout << endl;
	}

	createPause("\nPress Enter to return to the Department Menu...");
}

// ---------- Waiting List Menu Functions ----------

void CLI::handleWaitingListMenu()
{
	int choice = -1;
	int selectedDepartmentID = -1;

	do {
		showWaitingListMenu(selectedDepartmentID);

		cout << BOLD + GREEN + "Enter your choice: " + RESET + GRAY + ITALIC;
		cin >> choice;
		cout << RESET;

		if (cin.fail()) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << RED + BOLD + "Invalid input. Please enter a number." + RESET << endl;
			cout << "\nPress Enter to continue...";
			cin.get();
			continue;
		}

		switch (choice) {
		case 1:
			selectedDepartmentID = selectDepartment("Select Department for Waiting List:", "Waiting List Menu");
			break;
		case 2:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department for Waiting List:", "Waiting List Menu");
			}
			if (selectedDepartmentID != -1) {
				displayDepartmentRoutineWaitingList(selectedDepartmentID);
			}
			break;
		case 3:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department for Waiting List:", "Waiting List Menu");
			}
			if (selectedDepartmentID != -1) {
				displayDepartmentUrgentWaitingList(selectedDepartmentID);
			}
			break;
		case 4:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department for Waiting List:", "Waiting List Menu");
			}
			if (selectedDepartmentID != -1) {
				displayNextEligibleAppointment(selectedDepartmentID);
			}
			break;
		case 5:
			if (selectedDepartmentID == -1) {
				selectedDepartmentID = selectDepartment("Select Department for Waiting List:", "Waiting List Menu");
			}
			if (selectedDepartmentID != -1) {
				processNextPatientForDepartment(selectedDepartmentID);
			}
			break;
		case 6:
			checkInAppointment();
			break;
		case 99:
			return;
		case 0:
			Exit();
			break;
		default:
			cout << RED + BOLD + "Invalid choice. Please try again." + RESET << endl;
			createPause("\nPress Enter to continue...");
		}
	} while (choice != 0 && choice != 99 && running);
}

void CLI::showWaitingListMenu(int selectedDepartmentID)
{
	clearScreen();
	cout << BOLD + UNDERLINE + "Waiting List Menu:" + RESET << endl;
	printSelectedDepartmentStatus(selectedDepartmentID);
	cout << "1: Select Department" << endl;
	cout << "2: View Routine Waiting List" << endl;
	cout << "3: View Urgent Waiting List" << endl;
	cout << "4: View Next Eligible Appointment" << endl;
	cout << "5: Process / Assign Next Patient" << endl;
	cout << "6: Check In Appointment" << endl;
	cout << "99: Go back" << endl;
	cout << "0: Exit" << endl;
}

void CLI::printSelectedDepartmentStatus(int selectedDepartmentID)
{
	Department* selectedDept = (selectedDepartmentID != -1) ? hospital.findDepartment(selectedDepartmentID) : nullptr;
	if (selectedDept != nullptr) {
		cout << BOLD + "Selected Department: " + RESET << CYAN << selectedDept->getName()
			<< " (ID: " << selectedDept->getDepartmentId() << ")" << RESET << endl;
	}
	else {
		cout << BOLD + "Selected Department: " + RESET << GRAY + ITALIC + "None" + RESET << endl;
	}
}

// Prompts the operator to pick a valid department from the registered list
int CLI::selectDepartment(const string& title, const string& returnMenuName)
{
	clearScreen();
	cout << BOLD + UNDERLINE + title + RESET << endl;

	vector<pair<int, string>> departments = hospital.getAllDepartmentsIdName();
	if (departments.empty()) {
		cout << RED + BOLD + "No departments registered." + RESET << endl;
		createPause("\nPress Enter to return to the " + returnMenuName + "...");
		return -1;
	}

	cout << BOLD + "Available Departments:" + RESET << endl;
	for (size_t i = 0; i < departments.size(); ++i) {
		cout << "ID " << departments[i].first << ": " << departments[i].second << endl;
	}

	int departmentID;
	cout << BOLD + GREEN + "\nEnter Department ID: " + RESET + GRAY + ITALIC;
	cin >> departmentID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Department ID input." + RESET << endl;
		cout << "\nPress Enter to return to the " << returnMenuName << "...";
		cin.get();
		return -1;
	}

	Department* department = hospital.findDepartment(departmentID);
	if (department == nullptr) {
		cout << RED + BOLD + "Department with ID " << departmentID << " not found." + RESET << endl;
		createPause("\nPress Enter to return to the " + returnMenuName + "...");
		return -1;
	}

	cout << DYELLOW + BOLD + "Selected Department: " << department->getName()
		<< " (ID: " << department->getDepartmentId() << ")" << RESET << endl;
	createPause("\nPress Enter to continue...");
	return departmentID;
}

void CLI::printWaitingAppointmentEntry(const WaitingAppointmentInfo& entry, bool showScore) const
{
	cout << BOLD + "Appointment ID: " + RESET << entry.appointmentID << endl;
	cout << BOLD + "Patient ID: " + RESET << (entry.appointmentFound ? to_string(entry.patientID) : string("N/A")) << endl;
	cout << BOLD + "Patient Name: " + RESET << entry.patientName << endl;
	cout << BOLD + "Department: " + RESET << entry.departmentName << " (ID: " << entry.departmentID << ")" << endl;
	if (showScore) {
		cout << BOLD + "Triage Priority Score: " + RESET << entry.triageScore << endl;
	}
	cout << BOLD + "Arrival Order: " + RESET << entry.arrivalOrder << endl;
}

void CLI::displayDepartmentRoutineWaitingList(int departmentID)
{
	clearScreen();
	vector<WaitingAppointmentInfo> routineList;

	if (!hospital.getRoutineWaitingList(departmentID, routineList)) {
		cout << RED + BOLD + "Department with ID " << departmentID << " not found." + RESET << endl;
		createPause("\nPress Enter to return to the Waiting List Menu...");
		return;
	}

	Department* dept = hospital.findDepartment(departmentID);
	string deptName = (dept != nullptr) ? dept->getName() : "Unknown";

	cout << BOLD + UNDERLINE + "Routine Waiting List - " << deptName << " (ID: " << departmentID << ")" + RESET << endl;

	if (routineList.empty()) {
		cout << YELLOW + "No routine appointments currently waiting." + RESET << endl;
	}
	else {
		for (size_t i = 0; i < routineList.size(); ++i) {
			cout << "\n" << BLUE + BOLD + "[Routine #" << (i + 1) << "]" + RESET << endl;
			printWaitingAppointmentEntry(routineList[i], false);
		}
		cout << "\n" << BOLD + "Total Routine Waiting: " + RESET << routineList.size() << endl;
	}

	createPause("\nPress Enter to return to the Waiting List Menu...");
}

void CLI::displayDepartmentUrgentWaitingList(int departmentID)
{
	clearScreen();
	vector<WaitingAppointmentInfo> urgentList;

	if (!hospital.getUrgentWaitingList(departmentID, urgentList)) {
		cout << RED + BOLD + "Department with ID " << departmentID << " not found." + RESET << endl;
		createPause("\nPress Enter to return to the Waiting List Menu...");
		return;
	}

	Department* dept = hospital.findDepartment(departmentID);
	string deptName = (dept != nullptr) ? dept->getName() : "Unknown";

	cout << BOLD + UNDERLINE + "Urgent Waiting List - " << deptName << " (ID: " << departmentID << ")" + RESET << endl;

	if (urgentList.empty()) {
		cout << YELLOW + "No urgent appointments currently waiting." + RESET << endl;
	}
	else {
		for (size_t i = 0; i < urgentList.size(); ++i) {
			cout << "\n" << RED + BOLD + "[Priority #" << (i + 1) << "]" + RESET << endl;
			printWaitingAppointmentEntry(urgentList[i], true);
		}
		cout << "\n" << BOLD + "Total Urgent Waiting: " + RESET << urgentList.size() << endl;
	}

	createPause("\nPress Enter to return to the Waiting List Menu...");
}

void CLI::displayNextEligibleAppointment(int departmentID)
{
	clearScreen();
	WaitingAppointmentInfo nextInfo;
	bool hasWaiting = false;

	if (!hospital.peekNextWaitingAppointment(departmentID, nextInfo, hasWaiting)) {
		cout << RED + BOLD + "Department with ID " << departmentID << " not found." + RESET << endl;
		createPause("\nPress Enter to return to the Waiting List Menu...");
		return;
	}

	Department* dept = hospital.findDepartment(departmentID);
	string deptName = (dept != nullptr) ? dept->getName() : "Unknown";

	cout << BOLD + UNDERLINE + "Next Eligible Appointment - " << deptName << " (ID: " << departmentID << ")" + RESET << endl;

	if (!hasWaiting) {
		cout << YELLOW + "No patients are currently waiting in this department." + RESET << endl;
	}
	else {
		bool isUrgent = (nextInfo.priority == Priority::Urgent);
		cout << BOLD + "Queue Type: " + RESET << (isUrgent ? (RED + BOLD + "Urgent" + RESET) : (BLUE + BOLD + "Routine" + RESET)) << endl;
		printWaitingAppointmentEntry(nextInfo, true);
		cout << GRAY + ITALIC + "(Peeked only: appointment remains in the waiting list.)" + RESET << endl;
	}

	createPause("\nPress Enter to return to the Waiting List Menu...");
}

// Assigns the next waiting patient in the department to an available doctor
void CLI::processNextPatientForDepartment(int departmentID)
{
	clearScreen();
	DoctorAssignmentResult result;
	bool assigned = hospital.assignNextPatient(departmentID, result);

	Department* dept = hospital.findDepartment(departmentID);
	string deptName = (dept != nullptr) ? dept->getName() : result.departmentName;

	cout << BOLD + UNDERLINE + "Process / Assign Next Patient - " << deptName << " (ID: " << departmentID << ")" + RESET << endl;

	if (assigned) {
		cout << BOLD + "Assignment Result: " + RESET << GREEN + BOLD + result.message + RESET << endl;
		cout << BOLD + "Patient: " + RESET << result.patientName << " (ID: " << result.patientID << ")" << endl;
		cout << BOLD + "Appointment ID: " + RESET << result.appointmentID << endl;
		cout << BOLD + "Department: " + RESET << result.departmentName << " (ID: " << result.departmentID << ")" << endl;
		cout << BOLD + "Triage Category: " + RESET
			<< (result.priority == Priority::Urgent ? (RED + BOLD + "Urgent" + RESET) : (BLUE + BOLD + "Routine" + RESET))
			<< " (Score: " << result.triageScore << ")" << endl;
		cout << BOLD + "Assigned Doctor: " + RESET << result.doctorName << " (ID: " << result.doctorID << ")" << endl;
	}
	else if (result.status == AssignmentStatus::NoAvailableDoctor) {
		cout << BOLD + "Assignment Result: " + RESET << YELLOW + BOLD + result.message + RESET << endl;
		cout << BOLD + "Patient: " + RESET << result.patientName << " (ID: " << result.patientID << ")" << endl;
		cout << BOLD + "Appointment ID: " + RESET << result.appointmentID << endl;
		cout << BOLD + "Department: " + RESET << result.departmentName << " (ID: " << result.departmentID << ")" << endl;
		cout << BOLD + "Triage Category: " + RESET
			<< (result.priority == Priority::Urgent ? (RED + BOLD + "Urgent" + RESET) : (BLUE + BOLD + "Routine" + RESET))
			<< " (Score: " << result.triageScore << ")" << endl;
	}
	else if (result.status == AssignmentStatus::EmptyWaitingList) {
		cout << YELLOW << result.message << RESET << endl;
	}
	else {
		cout << RED + BOLD + "Assignment Failed: " << result.message + RESET << endl;
	}

	createPause("\nPress Enter to return to the Waiting List Menu...");
}

// Checks in a Scheduled appointment into its department's waiting list
void CLI::checkInAppointment()
{
	clearScreen();
	int appointmentID;
	cout << BOLD + UNDERLINE + "Check In Appointment:" + RESET << endl;
	cout << BOLD + GREEN + "Enter Appointment ID: " + RESET + GRAY + ITALIC;
	cin >> appointmentID;
	cout << RESET;

	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << RED + BOLD + "Invalid Appointment ID input." + RESET << endl;
		cout << "\nPress Enter to return to the Waiting List Menu...";
		cin.get();
		return;
	}

	CheckInResult result;
	if (hospital.checkInAppointment(appointmentID, result)) {
		cout << GREEN + BOLD + result.message + RESET << endl;
		cout << BOLD + "Appointment ID: " + RESET << result.appointmentID << endl;
		cout << BOLD + "Patient: " + RESET << result.patientName << " (ID: " << result.patientID << ")" << endl;
		cout << BOLD + "Department: " + RESET << result.departmentName << " (ID: " << result.departmentID << ")" << endl;
		cout << BOLD + "Triage Category: " + RESET
			<< (result.priority == Priority::Urgent ? (RED + BOLD + "Urgent" + RESET) : (BLUE + BOLD + "Routine" + RESET))
			<< " (Score: " << result.triageScore << ")" << endl;
	}
	else {
		cout << RED + BOLD + "Check-In Failed: " << result.message + RESET << endl;
	}

	createPause("\nPress Enter to return to the Waiting List Menu...");
}

// ---------- Utility Functions ----------

void CLI::clearInputBuffer() { if (cin.peek() == '\n') cin.ignore(); }

void CLI::createPause(const string& message)
{
	cout << message;
	cin.get();
	cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void CLI::clearScreen() { cout << RESET; system("cls"); }

void CLI::Exit() {
	running = false;
	createPause("Exiting the system.Goodbye!");
}

void CLI::displayReportsAndStatistics()
{
	clearScreen();
	hospital.displayReportsAndStatistics();
}