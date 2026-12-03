
# MediAssist
### Healthcare Management System

MediAssist is a C++ healthcare management system developed as a Data Structures semester project. It simulates the core operations of a hospital, including patient registration, doctor and department management, appointment scheduling, patient triage, and consultation tracking.

The application combines custom data structure implementations with a modern desktop interface built using Qt.

> **Note:** MediAssist is an educational simulation. It uses fictional patient data and predefined triage rules. It is not intended for real-world clinical use or medical decision-making.

---

## Features

### Patient Management
- Register and manage patient records.
- Update patient information.
- Search patients using their unique IDs.
- View patient details and appointment history.
- Prevent deletion of patients who have associated appointments.

### Doctor & Department Management
- Register, update, and manage doctors.
- Organize doctors into clinical departments.
- Manage department information and doctor assignments.
- Transfer doctors between departments while preserving existing appointment records.
- Create and manage connections between departments.

### Appointment Management
- Create, edit, search, and cancel appointments.
- Schedule appointments using calendar-based date selection and time pickers.
- View appointments in chronological list and calendar views.
- Track appointment status and consultation verdicts.
- Validate appointment details and prevent scheduling in the past.

### Patient Triage & Waiting
- Check in patients with scheduled appointments.
- Calculate triage scores using predefined symptom-based rules.
- Separate urgent and routine patients within each department.
- Prioritize urgent patients while maintaining arrival order for patients with equal priority.
- Assign the next eligible patient to an available doctor.

### Reports & Overview
- View hospital-wide operational statistics.
- Monitor registered patients, waiting patients, active consultations, and departments.
- Access department-level triage summaries.
- Generate operational reports.

### Data Structure Visualizations
A dedicated visualization section demonstrates the data structures used by the system, including:
- Patient Hash Table
- Appointment Binary Search Tree
- Urgent Patient Max Heap
- Routine Patient Queue
- Department Referral Graph

### User Interface
- Qt 6 desktop application.
- Light and dark themes.
- Sidebar-based navigation.
- Consistent interface across management modules.
- Interactive tables, forms, dialogs, and visualizations.

---

## Data Structures

Custom data structures are implemented to demonstrate their application in a healthcare management system.

| Data Structure | Application |
|---|---|
| Hash Table | Efficient patient lookup using patient IDs |
| Binary Search Tree (BST) | Stores appointments in chronological order |
| Queue | Maintains FIFO order for routine waiting patients |
| Max Heap | Prioritizes urgent patients using triage scores and arrival order |
| Graph | Represents connections between hospital departments |

Each department maintains its own routine queue and urgent Max Heap.

The triage system prioritizes urgent patients first. When no urgent patients are waiting, the next routine patient is selected from the FIFO queue.

---

## Appointment Workflow

Appointments follow an explicit lifecycle controlled by staff actions:

```text
Scheduled
    |
    v
  Waiting
    |
    v
 Assigned
    |
    v
 Completed
```

An appointment can also be cancelled where permitted by the existing lifecycle rules.

Appointment scheduling validates date, time, and associated records. However, the system does not automatically change appointment statuses based on the passage of time. Appointment progression is controlled through staff actions, allowing the application to remain flexible as an educational simulation.

---

## Technology Stack

| Technology | Purpose |
|---|---|
| C++ | Core application logic and data structures |
| Qt 6 Widgets | Desktop graphical interface |
| Qt Charts | Data visualization |
| Visual Studio 2022 | Development environment |
| MSVC 2022 | C++ compiler |
| Text Files | Local data persistence |
| Git & GitHub | Version control and collaboration |

No external database or cloud backend is required. Application records are stored locally using text files.

---

## Getting Started

### Requirements

- Windows
- Visual Studio 2022
- Desktop development with C++ workload
- Qt 6 with the MSVC 2022 64-bit kit
- Qt Visual Studio Tools / Qt MSBuild integration

The project is configured to use the `Qt6_MSVC2022` Qt installation for x64 builds.

### Installation

1. Clone the repository:

   ```bash
   git clone https://github.com/A-Hell/MediAssist.git
   ```

2. Open `MediAssist.sln` in Visual Studio 2022.

3. Ensure the Qt 6 MSVC 2022 kit is installed and configured in Qt Visual Studio Tools.

4. Select the **Debug | x64** or **Release | x64** configuration.

5. Build and run the project.

### Data Persistence

MediAssist stores application data locally in text files. Patient, doctor, department, and appointment records are loaded when the application starts and saved through the system's persistence mechanism.

The repository includes sample data for demonstration purposes.

---

## Project Structure

The repository is organized into the following main components:

| Directory | Purpose |
|---|---|
| `Models/` | Core application entities |
| `Managers/` | Business logic and coordination |
| `Structures/` | Custom data structure implementations |
| `Storage/` | File-based persistence |
| `Interface/` | User interface components |
| `Data/` | Local application data and sample records |

`HospitalSystem` acts as the central interface between the application UI and the underlying managers and data structures.

---

## Educational Scope

MediAssist demonstrates the practical application of data structures and object-oriented programming concepts in a simulated healthcare environment.

The project focuses on:
- Implementing and integrating custom data structures.
- Managing relationships between application entities.
- Applying searching, sorting, and priority-based processing.
- Managing appointment and patient workflows.
- Persisting application data locally.
- Presenting system operations through a desktop GUI.

**Disclaimer:** MediAssist is strictly an academic project. All patient records are fictional, and its triage functionality is a predefined educational simulation, not a clinical assessment or medical recommendation.

---

## Contributors

Developed as a collaborative Data Structures semester project by:

- **Armaghan**
- **Fatima**

Repository: [A-Hell/MediAssist](https://github.com/A-Hell/MediAssist)
