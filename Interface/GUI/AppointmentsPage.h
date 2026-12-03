#pragma once

#include <QWidget>

class QComboBox;
class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class HospitalSystem;

class AppointmentsPage : public QWidget
{
    Q_OBJECT

public:
    explicit AppointmentsPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~AppointmentsPage() override = default;

    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

public slots:
    void onBookAppointment();

private slots:
    void onFilterChanged();
    void onSelectionChanged();
    void onEditAppointment();
    void onCheckInAppointment();
    void onViewDetails();
    void onCancelAppointment();

private:
    void setupUi();
    void applyFilter();
    int selectedAppointmentId() const;
    QString selectedAppointmentStatus() const;

    HospitalSystem& m_hospital;
    QLineEdit* m_searchInput;
    QComboBox* m_statusFilter;
    QLabel* m_countLabel;
    QTableWidget* m_table;
    QPushButton* m_bookButton;
    QPushButton* m_editButton;
    QPushButton* m_checkInButton;
    QPushButton* m_detailsButton;
    QPushButton* m_cancelButton;
};

