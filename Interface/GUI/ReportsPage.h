#pragma once

#include <QWidget>

class QButtonGroup;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class HospitalSystem;

class ReportsPage : public QWidget
{
    Q_OBJECT

public:
    explicit ReportsPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~ReportsPage() override = default;

    void refresh();

private slots:
    void onExportReport();

private:
    void setupUi();

    HospitalSystem& m_hospital;
    QLabel* m_patientsValue;
    QLabel* m_appointmentsValue;
    QLabel* m_waitingValue;
    QLabel* m_doctorsValue;
    QLabel* m_scheduledValue;
    QLabel* m_waitingStatusValue;
    QLabel* m_assignedValue;
    QLabel* m_completedValue;
    QLabel* m_cancelledValue;
    QButtonGroup* m_tabGroup;
    QStackedWidget* m_tableStack;
    QTableWidget* m_departmentTable;
    QTableWidget* m_doctorTable;
    QPushButton* m_refreshButton;
    QPushButton* m_exportButton;
};
