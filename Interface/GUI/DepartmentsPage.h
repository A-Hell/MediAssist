#pragma once

#include <QWidget>

class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class HospitalSystem;

class DepartmentsPage : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentsPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~DepartmentsPage() override = default;

    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

public slots:
    void onCreateDepartment();

private slots:
    void onSearchChanged();
    void onSelectionChanged();
    void onEditDepartment();
    void onManageNetwork();
    void onRemoveDepartment();

private:
    void setupUi();
    void applyFilter();
    int selectedDepartmentId() const;

    HospitalSystem& m_hospital;
    QLineEdit* m_searchInput;
    QLabel* m_countLabel;
    QTableWidget* m_table;
    QPushButton* m_createButton;
    QPushButton* m_editButton;
    QPushButton* m_networkButton;
    QPushButton* m_removeButton;
};

