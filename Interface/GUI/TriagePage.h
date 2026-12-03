#pragma once

#include <QWidget>

class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QScrollArea;
class QTableWidget;
class HospitalSystem;

class TriagePage : public QWidget
{
    Q_OBJECT

public:
    explicit TriagePage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~TriagePage() override = default;

    void refresh();

public slots:
    void onCheckInAppointment();

private slots:
    void onDepartmentSelected(int departmentId);
    void onAssignNextPatient();

private:
    void setupUi();
    void populateDepartments();
    void loadDepartmentWaitingLists();

    HospitalSystem& m_hospital;
    int m_selectedDepartmentId;

    QScrollArea* m_deptScrollArea;
    QWidget* m_deptBarContainer;
    QHBoxLayout* m_deptBarLayout;
    QButtonGroup* m_deptGroup;

    QLabel* m_summaryLabel;
    QPushButton* m_checkInButton;
    QPushButton* m_assignButton;

    QLabel* m_nextUpTitle;
    QLabel* m_nextUpBadge;
    QLabel* m_nextUpDetails;

    QTableWidget* m_urgentTable;
    QTableWidget* m_routineTable;
};
