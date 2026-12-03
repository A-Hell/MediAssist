#pragma once
#pragma once
#include "Common.h"
#include "../Models/Appointment.h"
#include <queue>

/*
	Binary Search Tree for storing and managing appointments
	Sorted by appointment date and time
	Stores complete Appointment objects
*/
class BST
{
public:
	struct NodeSnapshot
	{
		int appointmentID;
		string date;
		string time;
		string status;
		int leftIndex;
		int rightIndex;
	};

private:
	struct Node
	{
		Appointment appointment;
		Node* left;
		Node* right;
		Node(const Appointment& app) : appointment(app), left(nullptr), right(nullptr) {}
	};
	Node* root;

	// Private Methods
	Node* insert(Node* node, const Appointment& appointment)
	{
		if (!node)
		{
			return new Node(appointment);
		}

		// Compare date and time to decide where to insert
		if (appointment.getAppointmentDate() < node->appointment.getAppointmentDate() || 
			(appointment.getAppointmentDate() == node->appointment.getAppointmentDate() && 
			 appointment.getAppointmentTime() < node->appointment.getAppointmentTime()))
			node->left = insert(node->left, appointment);
		else
			node->right = insert(node->right, appointment); // store duplicate date|time values on right

		return node;
	}

	Node* remove(Node* node, int appointmentID, const string& date, const string& time)
	{
		if (!node)
			return nullptr;

		// Compare date and time to find the node
		if (node->appointment.getAppointmentID() == appointmentID && 
			node->appointment.getAppointmentDate() == date && 
			node->appointment.getAppointmentTime() == time)
		{
			// Node to be deleted found
			if (node->left == nullptr)
			{
				Node* temp = node->right;
				delete node;
				return temp;
			}
			else if (node->right == nullptr)
			{
				Node* temp = node->left;
				delete node;
				return temp;
			}
			// Case: 2 Children - replace with inorder successor
			else
			{
				Node* minNode = node->right;
				while (minNode->left)
					minNode = minNode->left;

				node->appointment = minNode->appointment;
				node->right = remove(node->right, minNode->appointment.getAppointmentID(), 
					minNode->appointment.getAppointmentDate(), minNode->appointment.getAppointmentTime());
			}
		}
		else if (date < node->appointment.getAppointmentDate() || 
				(date == node->appointment.getAppointmentDate() && time < node->appointment.getAppointmentTime()))
			node->left = remove(node->left, appointmentID, date, time);
		else
			node->right = remove(node->right, appointmentID, date, time);

		return node;
	}

	Node* search(Node* node, int appointmentID, const string& date, const string& time) const
	{
		if (!node)
			return nullptr;

		if (node->appointment.getAppointmentID() == appointmentID && 
			node->appointment.getAppointmentDate() == date && 
			node->appointment.getAppointmentTime() == time)
			return node;
		else if (date < node->appointment.getAppointmentDate() || 
				(date == node->appointment.getAppointmentDate() && time < node->appointment.getAppointmentTime()))
			return search(node->left, appointmentID, date, time);
		else
			return search(node->right, appointmentID, date, time);
	}

	void inorderTraversal(Node* node) const
	{
		if (!node)
			return;
		inorderTraversal(node->left);
		cout << node->appointment << endl;
		inorderTraversal(node->right);
	}

	// Collects matching appointments in chronological order
	void collectByDoctorAndStatus(Node* node, int doctorID, const string& status, vector<Appointment>& results) const
	{
		if (!node)
			return;
		collectByDoctorAndStatus(node->left, doctorID, status, results);
		if (node->appointment.getDoctorID() == doctorID && node->appointment.getStatus() == status)
			results.push_back(node->appointment);
		collectByDoctorAndStatus(node->right, doctorID, status, results);
	}

	void collectByPatientID(Node* node, int patientID, vector<Appointment>& results) const
	{
		if (!node)
			return;

		collectByPatientID(node->left, patientID, results);

		if (node->appointment.getPatientID() == patientID)
			results.push_back(node->appointment);

		collectByPatientID(node->right, patientID, results);
	}

	bool hasDoctorAppointmentWithStatus(Node* node, int doctorID, const string& status) const
	{
		if (!node)
			return false;
		if (node->appointment.getDoctorID() == doctorID && node->appointment.getStatus() == status)
			return true;
		return hasDoctorAppointmentWithStatus(node->left, doctorID, status) ||
			hasDoctorAppointmentWithStatus(node->right, doctorID, status);
	}

	bool hasDepartmentAppointments(Node* node, int departmentID) const
	{
		if (!node)
			return false;
		if (node->appointment.getDepartmentID() == departmentID)
			return true;
		return hasDepartmentAppointments(node->left, departmentID) ||
			hasDepartmentAppointments(node->right, departmentID);
	}

	bool hasPatientAppointments(Node* node, int patientID) const
	{
		if (!node)
			return false;
		if (node->appointment.getPatientID() == patientID)
			return true;
		return hasPatientAppointments(node->left, patientID) ||
			hasPatientAppointments(node->right, patientID);
	}

	// Post-order memory cleanup for BST
	Node* postOrderDelete(Node* node)
	{
		if (!node)
			return nullptr;
		node->left = postOrderDelete(node->left);
		node->right = postOrderDelete(node->right);
		delete node;
		return nullptr;
	}

	void collectAllAppointments(Node* node, vector<Appointment>& appointments) const
	{
		if (node == nullptr)
			return;

		collectAllAppointments(node->left, appointments);

		appointments.push_back(node->appointment);

		collectAllAppointments(node->right, appointments);
	}

	int collectSnapshot(Node* node, vector<NodeSnapshot>& nodes) const
	{
		if (node == nullptr)
			return -1;

		int myIndex = static_cast<int>(nodes.size());
		nodes.push_back({
			node->appointment.getAppointmentID(),
			node->appointment.getAppointmentDate(),
			node->appointment.getAppointmentTime(),
			node->appointment.getStatus(),
			-1,
			-1
		});
		int leftIdx = collectSnapshot(node->left, nodes);
		int rightIdx = collectSnapshot(node->right, nodes);
		nodes[myIndex].leftIndex = leftIdx;
		nodes[myIndex].rightIndex = rightIdx;
		return myIndex;
	}

	friend class FileManager;

public:
	// Public Interfaces
	BST() : root(nullptr) {}
	BST(const BST&) = delete;
	BST& operator=(const BST&) = delete;

	// Insert an appointment into the BST
	void insert(const Appointment& appointment)
	{
		if (appointment.getAppointmentID() <= 0 || appointment.getAppointmentDate().empty() || appointment.getAppointmentTime().empty())
			throw invalid_argument("Invalid appointment data");
		root = insert(root, appointment);
	}

	// Remove an appointment based on appointmentID, date, and time
	void remove(int appointmentID, const string& date, const string& time)
	{ 
		root = remove(root, appointmentID, date, time); 
	}

	// Search for an appointment, returns pointer to Appointment object if found, nullptr otherwise
	Appointment* search(int appointmentID, const string& date, const string& time)
	{
		Node* res = search(root, appointmentID, date, time);
		if (res)
			return &(res->appointment);
		return nullptr;
	}

	// BFS Search for appointment by ID only
	Appointment* search(int appointmentID)
	{
		if (!root)
			return nullptr;

		queue<Node*> q;
		q.push(root);

		while (!q.empty())
		{
			Node* cur = q.front();
			q.pop();

			if (cur->appointment.getAppointmentID() == appointmentID)
				return &(cur->appointment);

			if (cur->left)
				q.push(cur->left);

			if (cur->right)
				q.push(cur->right);
		}

		return nullptr;
	}

	// Display all appointments in chronological order
	void display() const
	{
		cout << "Appointments in chronological order:" << endl << endl;
		if (!root)
			cout << "No appointments found." << endl;
		else 
			inorderTraversal(root);
	}

	// Returns appointments matching a doctor ID and status in chronological order
	vector<Appointment> getAppointmentsByDoctorAndStatus(int doctorID, const string& status) const
	{
		vector<Appointment> results;
		collectByDoctorAndStatus(root, doctorID, status, results);
		return results;
	}
	
	vector<Appointment> getAppointmentsByPatientID(int patientID) const
	{
		vector<Appointment> results;

		collectByPatientID(root, patientID, results);

		return results;
	}

	// Checks whether a doctor has any appointment in the given status
	bool hasDoctorAppointmentWithStatus(int doctorID, const string& status) const
	{
		return hasDoctorAppointmentWithStatus(root, doctorID, status);
	}

	// Checks whether any appointment references the given department
	bool hasDepartmentAppointments(int departmentID) const
	{
		return hasDepartmentAppointments(root, departmentID);
	}

	// Checks whether any appointment references the given patient
	bool hasPatientAppointments(int patientID) const
	{
		return hasPatientAppointments(root, patientID);
	}

	vector<Appointment> getAllAppointments() const
	{
		vector<Appointment> appointments;

		collectAllAppointments(root, appointments);

		return appointments;
	}

	// Public method to delete the entire tree
	void deleteTree()
	{
		root = postOrderDelete(root);
		cout << "All appointments have been deleted." << endl;
	}

	vector<NodeSnapshot> getTreeSnapshot() const
	{
		vector<NodeSnapshot> nodes;
		collectSnapshot(root, nodes);
		return nodes;
	}

	// Free memory allocated for the BST
	~BST() 
	{ 
		root = postOrderDelete(root);
	}
};