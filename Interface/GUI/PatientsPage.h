#pragma once

#include <QWidget>

class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class HospitalSystem;

class PatientsPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientsPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~PatientsPage() override = default;

    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

public slots:
    void onRegisterPatient();

private slots:
    void onSearchTextChanged(const QString& text);
    void onSelectionChanged();
    void onEditPatient();
    void onViewHistory();
    void onDeletePatient();

private:
    void setupUi();
    void applyFilter();
    int selectedPatientId() const;

    HospitalSystem& m_hospital;
    QLineEdit* m_searchInput;
    QLabel* m_countLabel;
    QTableWidget* m_table;
    QPushButton* m_registerButton;
    QPushButton* m_editButton;
    QPushButton* m_historyButton;
    QPushButton* m_deleteButton;
};

