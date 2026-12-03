#pragma once

#include <QWidget>

class QComboBox;
class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class HospitalSystem;

class DoctorsPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorsPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~DoctorsPage() override = default;

    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

public slots:
    void onRegisterDoctor();

private slots:
    void onFilterChanged();
    void onSelectionChanged();
    void onEditDoctor();
    void onManageConsultations();
    void onRemoveDoctor();

private:
    void setupUi();
    void populateDepartmentFilter();
    void applyFilter();
    int selectedDoctorId() const;

    HospitalSystem& m_hospital;
    QLineEdit* m_searchInput;
    QComboBox* m_departmentFilter;
    QComboBox* m_availabilityFilter;
    QLabel* m_countLabel;
    QTableWidget* m_table;
    QPushButton* m_registerButton;
    QPushButton* m_editButton;
    QPushButton* m_consultationsButton;
    QPushButton* m_removeButton;
};

