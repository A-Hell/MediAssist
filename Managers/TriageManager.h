
#ifndef TRIAGEMANAGER_H
#define TRIAGEMANAGER_H

#include "../Structures/Queue.h"
#include "../Structures/Heap.h"
#include "../Models/Symptoms.h"

class FileManager;

struct TriageEntry
{
    int appointmentID;
    int triageScore;
    int arrivalOrder;
    Priority priority;
};

class TriageManager
{
private:
    // Each node stores the waiting lists for one department.
    struct Node
    {
        int departmentID;
        Queue routineQueue;
        MaxHeap urgentHeap;
        Node* next;

        Node(int id, int capacity)
            : departmentID(id), urgentHeap(capacity)
        {
            next = NULL;
        }
    };

    Node* head;
    int heapCapacity;


    // Finds the waiting lists belonging to a department.
    Node* findDepartment(int departmentID) const;

    // Checks whether an appointment is already in any waiting list.
    bool appointmentExists(int appointmentID) const;

    // Checks whether the selected symptoms belong to the chosen department.
    bool areSymptomsAllowed(const string& departmentName,
        const vector<Symptom>& symptoms) const;

    friend class FileManager;

public:

    // Creates an empty TriageManager.
    TriageManager(int heapCapacity = 100);

    // Prevents copying because this class owns dynamically allocated nodes.
    TriageManager(const TriageManager&) = delete;
    TriageManager& operator=(const TriageManager&) = delete;

    // Adds a department and creates its waiting lists.
    bool addDepartment(int departmentID);

	//Removes a department and deletes its waiting lists.
    bool removeDepartment(int departmentID);

    // Adds an appointment using an already calculated triage score.
    bool insertAppointment(int departmentID, int appointmentID, int triageScore);

    // Calculates the score from selected symptoms and adds the appointment.
    bool insertAppointment(int departmentID, int appointmentID,
        const string& departmentName, const vector<Symptom>& symptoms,
        int& triageScore);

    // Removes an appointment from the department's waiting lists.
    bool removeAppointment(int departmentID, int appointmentID);

    // Updates an appointment's score and moves it if its priority changes.
    bool updateTriageScore(int departmentID, int appointmentID, int newScore);

    // Removes and returns the next routine appointment.
    int getNextRoutineAppointment(int departmentID);

    // Removes and returns the most urgent appointment.
    int getNextUrgentAppointment(int departmentID);

    // Checks whether a department has waiting lists registered.
    bool departmentExists(int departmentID) const;

    // Checks whether a department currently has any routine or urgent waiting entries.
    bool hasWaitingAppointments(int departmentID) const;

    // Retrieves a department's routine waiting list in FIFO order without modifying it.
    bool getRoutineWaitingList(int departmentID, vector<TriageEntry>& entries) const;

    // Retrieves a department's urgent waiting list in priority order without modifying it.
    bool getUrgentWaitingList(int departmentID, vector<TriageEntry>& entries) const;

    // Retrieves the raw internal MaxHeap array [0..size-1] for visualization.
    bool getUrgentHeapArray(int departmentID, vector<TriageEntry>& entries) const;

    // Peeks at the next routine appointment without removing it.
    bool peekNextRoutineAppointment(int departmentID, TriageEntry& entry) const;

    // Peeks at the next urgent appointment without removing it.
    bool peekNextUrgentAppointment(int departmentID, TriageEntry& entry) const;

    // Peeks at the next eligible appointment (urgent first, then routine) without removing it.
    bool peekNextAppointment(int departmentID, TriageEntry& entry) const;

    // Extracts and removes the next eligible appointment (urgent first, then routine).
    bool extractNextAppointment(int departmentID, TriageEntry& entry);

    // Displays both waiting lists belonging to a department.
    bool displayWaitingLists(int departmentID) const;

    // Displays the waiting lists of all registered departments.
    void displayAllWaitingLists() const;

    // Deletes all department nodes when the TriageManager is destroyed.
    ~TriageManager();
};

#endif