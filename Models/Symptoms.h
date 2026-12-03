#ifndef SYMPTOMS_H
#define SYMPTOMS_H

#include "Common.h"

// All the symptoms that patients can select in MediAssist.
enum class Symptom
{
    // General symptoms available in every department
    Fever,
    Fatigue,
    Headache,
    Dizziness,
    GeneralWeakness,

    // Cardiology symptoms
    ChestDiscomfort,
    Palpitations,
    Fainting,
    LegSwelling,

    // Respiratory symptoms
    Cough,
    SoreThroat,
    Wheezing,
    BreathingDifficulty,
    ChestTightness,

    // Gastroenterology symptoms
    AbdominalPain,
    Nausea,
    Vomiting,
    Diarrhea,
    BloodInStool,

    // Orthopedics symptoms
    JointPain,
    BackPain,
    JointSwelling,
    LimitedMovement,
    LimbInjury,
    SuspectedFracture
};


// These are the two possible priorities for an appointment.
enum class Priority
{
    Routine,
    Urgent
};

// Returns the string representation of a selected symptom.
string symptomToString(Symptom symptom);

// Returns the points assigned to a selected symptom.
int getSymptomPoints(Symptom symptom);

// Adds the points of all selected symptoms.
int calculateTriageScore(const vector<Symptom>& symptoms);

// Minimum triage score required for an appointment to be classified as Urgent.
const int URGENT_TRIAGE_THRESHOLD = 8;

// Checks the score and decides the appointment's priority.
Priority determinePriority(int triageScore);

// Returns general symptoms and symptoms of the selected department.
vector<Symptom> getAvailableSymptoms(const string& departmentName);

// Checks whether the selected symptoms belong to the chosen department.
bool areSymptomsValid(const string& departmentName, const vector<Symptom>& selectedSymptoms);

#endif
