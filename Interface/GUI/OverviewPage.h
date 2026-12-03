#pragma once

#include <QWidget>

class QLabel;
class QTableWidget;
class HospitalSystem;

class OverviewPage : public QWidget
{
    Q_OBJECT

public:
    explicit OverviewPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~OverviewPage() override = default;

    void refresh();

signals:
    void navigateRequested(int pageIndex);
    void bookAppointmentRequested();
    void registerPatientRequested();
    void checkInPatientRequested();
    void registerDoctorRequested();

private:
    void setupUi();
    void assignNextForDepartment(int deptId);

    HospitalSystem& m_hospital;
    QLabel* m_patientsValue;
    QLabel* m_patientsSub;
    QLabel* m_waitingValue;
    QLabel* m_waitingSub;
    QLabel* m_consultationsValue;
    QLabel* m_consultationsSub;
    QLabel* m_departmentsValue;
    QLabel* m_departmentsSub;
    QTableWidget* m_triageTable;
    QTableWidget* m_activeTable;
};

