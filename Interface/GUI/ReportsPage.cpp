#include "ReportsPage.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QButtonGroup>
#include <QColor>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
QFrame* createKpiCard(const QString& title, QLabel*& valueOut, QWidget* parent)
{
    QFrame* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("sectionCard"));

    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(6);

    QLabel* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("cardDescription"));
    titleLabel->setWordWrap(true);

    valueOut = new QLabel(QStringLiteral("0"), card);
    valueOut->setObjectName(QStringLiteral("cardTitle"));
    QFont f = valueOut->font();
    f.setPointSize(16);
    f.setBold(true);
    valueOut->setFont(f);

    layout->addWidget(titleLabel);
    layout->addWidget(valueOut);
    return card;
}

QFrame* createStatusTile(const QString& labelText, QLabel*& valueOut, QWidget* parent)
{
    QFrame* tile = new QFrame(parent);
    QVBoxLayout* layout = new QVBoxLayout(tile);
    layout->setContentsMargins(10, 6, 10, 6);
    layout->setSpacing(2);

    QLabel* label = new QLabel(labelText, tile);
    label->setObjectName(QStringLiteral("cardDescription"));

    valueOut = new QLabel(QStringLiteral("0"), tile);
    valueOut->setObjectName(QStringLiteral("cardTitle"));
    QFont f = valueOut->font();
    f.setPointSize(14);
    f.setBold(true);
    valueOut->setFont(f);

    layout->addWidget(label);
    layout->addWidget(valueOut);
    return tile;
}
} // namespace

ReportsPage::ReportsPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_patientsValue(nullptr)
    , m_appointmentsValue(nullptr)
    , m_waitingValue(nullptr)
    , m_doctorsValue(nullptr)
    , m_scheduledValue(nullptr)
    , m_waitingStatusValue(nullptr)
    , m_assignedValue(nullptr)
    , m_completedValue(nullptr)
    , m_cancelledValue(nullptr)
    , m_tabGroup(nullptr)
    , m_tableStack(nullptr)
    , m_departmentTable(nullptr)
    , m_doctorTable(nullptr)
    , m_refreshButton(nullptr)
    , m_exportButton(nullptr)
{
    setupUi();
    refresh();
}

void ReportsPage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    // Top KPI cards
    QHBoxLayout* kpiLayout = new QHBoxLayout();
    kpiLayout->setSpacing(14);
    kpiLayout->addWidget(createKpiCard(QStringLiteral("Registered Patients"), m_patientsValue, this), 1);
    kpiLayout->addWidget(createKpiCard(QStringLiteral("Total Appointments"), m_appointmentsValue, this), 1);
    kpiLayout->addWidget(createKpiCard(QStringLiteral("Waiting (Urgent / Routine)"), m_waitingValue, this), 1);
    kpiLayout->addWidget(createKpiCard(QStringLiteral("Doctors (Available / Total)"), m_doctorsValue, this), 1);
    rootLayout->addLayout(kpiLayout);

    // Appointment Workflow Breakdown Card (5 clean stat tiles + Refresh/Export)
    QFrame* breakdownCard = new QFrame(this);
    breakdownCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* breakdownOuter = new QVBoxLayout(breakdownCard);
    breakdownOuter->setContentsMargins(20, 14, 20, 14);
    breakdownOuter->setSpacing(10);

    QHBoxLayout* breakdownHeader = new QHBoxLayout();
    QLabel* breakdownTitle = new QLabel(QStringLiteral("Appointment Workflow Breakdown"), breakdownCard);
    breakdownTitle->setObjectName(QStringLiteral("cardTitle"));
    breakdownHeader->addWidget(breakdownTitle);
    breakdownHeader->addStretch(1);

    m_refreshButton = new QPushButton(QStringLiteral("Refresh"), breakdownCard);
    m_refreshButton->setProperty("variant", QStringLiteral("secondary"));
    m_refreshButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_refreshButton->setCursor(Qt::PointingHandCursor);
    connect(m_refreshButton, &QPushButton::clicked, this, &ReportsPage::refresh);
    breakdownHeader->addWidget(m_refreshButton);

    m_exportButton = new QPushButton(QStringLiteral("Export Report"), breakdownCard);
    m_exportButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_exportButton->setCursor(Qt::PointingHandCursor);
    connect(m_exportButton, &QPushButton::clicked, this, &ReportsPage::onExportReport);
    breakdownHeader->addWidget(m_exportButton);

    breakdownOuter->addLayout(breakdownHeader);

    QHBoxLayout* tilesLayout = new QHBoxLayout();
    tilesLayout->setSpacing(12);
    tilesLayout->addWidget(createStatusTile(QStringLiteral("Scheduled"), m_scheduledValue, breakdownCard), 1);
    tilesLayout->addWidget(createStatusTile(QStringLiteral("Waiting"), m_waitingStatusValue, breakdownCard), 1);
    tilesLayout->addWidget(createStatusTile(QStringLiteral("Assigned"), m_assignedValue, breakdownCard), 1);
    tilesLayout->addWidget(createStatusTile(QStringLiteral("Completed"), m_completedValue, breakdownCard), 1);
    tilesLayout->addWidget(createStatusTile(QStringLiteral("Cancelled"), m_cancelledValue, breakdownCard), 1);
    breakdownOuter->addLayout(tilesLayout);

    rootLayout->addWidget(breakdownCard);

    // Full-width Tabbed Detail Card (Department Statistics | Doctor Workload)
    QFrame* detailCard = new QFrame(this);
    detailCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* detailLayout = new QVBoxLayout(detailCard);
    detailLayout->setContentsMargins(20, 16, 20, 18);
    detailLayout->setSpacing(12);

    QHBoxLayout* tabRow = new QHBoxLayout();
    tabRow->setSpacing(8);

    m_tabGroup = new QButtonGroup(this);
    m_tabGroup->setExclusive(true);

    QPushButton* deptTab = new QPushButton(QStringLiteral("Department Statistics"), detailCard);
    deptTab->setObjectName(QStringLiteral("deptTabButton"));
    deptTab->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    deptTab->setCheckable(true);
    deptTab->setChecked(true);
    deptTab->setCursor(Qt::PointingHandCursor);

    QPushButton* docTab = new QPushButton(QStringLiteral("Doctor Workload"), detailCard);
    docTab->setObjectName(QStringLiteral("deptTabButton"));
    docTab->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    docTab->setCheckable(true);
    docTab->setCursor(Qt::PointingHandCursor);

    m_tabGroup->addButton(deptTab, 0);
    m_tabGroup->addButton(docTab, 1);
    tabRow->addWidget(deptTab);
    tabRow->addWidget(docTab);
    tabRow->addStretch(1);
    detailLayout->addLayout(tabRow);

    m_tableStack = new QStackedWidget(detailCard);

    // Tab 0: Department Statistics Table (full width)
    m_departmentTable = new QTableWidget(0, 7, m_tableStack);
    m_departmentTable->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Department"),
        QStringLiteral("Registered Doctors"),
        QStringLiteral("Urgent Waiting"),
        QStringLiteral("Routine Waiting"),
        QStringLiteral("Total Appointments"),
        QStringLiteral("Completed")
    });
    m_departmentTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_departmentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_departmentTable->setAlternatingRowColors(true);
    m_departmentTable->setShowGrid(true);
    m_departmentTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_departmentTable->setTextElideMode(Qt::ElideRight);
    m_departmentTable->verticalHeader()->setVisible(false);
    m_departmentTable->verticalHeader()->setDefaultSectionSize(38);

    QHeaderView* dHeader = m_departmentTable->horizontalHeader();
    dHeader->setSectionResizeMode(0, QHeaderView::Fixed);
    dHeader->setSectionResizeMode(1, QHeaderView::Stretch);
    dHeader->setSectionResizeMode(2, QHeaderView::Stretch);
    dHeader->setSectionResizeMode(3, QHeaderView::Stretch);
    dHeader->setSectionResizeMode(4, QHeaderView::Stretch);
    dHeader->setSectionResizeMode(5, QHeaderView::Stretch);
    dHeader->setSectionResizeMode(6, QHeaderView::Stretch);
    m_departmentTable->setColumnWidth(0, 58);

    // Tab 1: Doctor Workload Table (full width)
    m_doctorTable = new QTableWidget(0, 7, m_tableStack);
    m_doctorTable->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Doctor"),
        QStringLiteral("Department"),
        QStringLiteral("Availability"),
        QStringLiteral("Active Assigned"),
        QStringLiteral("Completed"),
        QStringLiteral("Total Handled")
    });
    m_doctorTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_doctorTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_doctorTable->setAlternatingRowColors(true);
    m_doctorTable->setShowGrid(true);
    m_doctorTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_doctorTable->setTextElideMode(Qt::ElideRight);
    m_doctorTable->verticalHeader()->setVisible(false);
    m_doctorTable->verticalHeader()->setDefaultSectionSize(38);

    QHeaderView* docHeader = m_doctorTable->horizontalHeader();
    docHeader->setSectionResizeMode(0, QHeaderView::Fixed);
    docHeader->setSectionResizeMode(1, QHeaderView::Stretch);
    docHeader->setSectionResizeMode(2, QHeaderView::Stretch);
    docHeader->setSectionResizeMode(3, QHeaderView::Fixed);
    docHeader->setSectionResizeMode(4, QHeaderView::Stretch);
    docHeader->setSectionResizeMode(5, QHeaderView::Stretch);
    docHeader->setSectionResizeMode(6, QHeaderView::Stretch);
    m_doctorTable->setColumnWidth(0, 58);
    m_doctorTable->setColumnWidth(3, 115);

    m_tableStack->addWidget(m_departmentTable);
    m_tableStack->addWidget(m_doctorTable);
    connect(m_tabGroup, &QButtonGroup::idClicked, m_tableStack, &QStackedWidget::setCurrentIndex);

    detailLayout->addWidget(m_tableStack, 1);
    rootLayout->addWidget(detailCard, 1);
}

void ReportsPage::refresh()
{
    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

    const vector<Patient> patients = m_hospital.getAllPatients();
    const vector<Appointment> appointments = m_hospital.getAllAppointments();
    vector<Doctor> doctors = m_hospital.getAllDoctors();
    vector<Department*> departments = m_hospital.getAllDepartments();

    std::sort(doctors.begin(), doctors.end(), [](const Doctor& a, const Doctor& b) {
        return a.getDoctorId() < b.getDoctorId();
    });
    std::sort(departments.begin(), departments.end(), [](const Department* a, const Department* b) {
        return a->getDepartmentId() < b->getDepartmentId();
    });

    int scheduled = 0;
    int waiting = 0;
    int assigned = 0;
    int completed = 0;
    int cancelled = 0;

    for (const Appointment& appt : appointments)
    {
        const string& st = appt.getStatus();
        if (st == "Scheduled") scheduled++;
        else if (st == "Waiting") waiting++;
        else if (st == "Assigned") assigned++;
        else if (st == "Completed") completed++;
        else if (st == "Cancelled") cancelled++;
    }

    int totalUrgent = 0;
    int totalRoutine = 0;

    m_departmentTable->setRowCount(static_cast<int>(departments.size()));
    for (int row = 0; row < static_cast<int>(departments.size()); ++row)
    {
        const Department* dept = departments[row];
        const int deptId = dept->getDepartmentId();

        vector<WaitingAppointmentInfo> urgentList;
        vector<WaitingAppointmentInfo> routineList;
        m_hospital.getUrgentWaitingList(deptId, urgentList);
        m_hospital.getRoutineWaitingList(deptId, routineList);

        const int uCount = static_cast<int>(urgentList.size());
        const int rCount = static_cast<int>(routineList.size());
        totalUrgent += uCount;
        totalRoutine += rCount;

        int deptAppts = 0;
        int deptCompleted = 0;
        for (const Appointment& appt : appointments)
        {
            if (appt.getDepartmentID() == deptId)
            {
                deptAppts++;
                if (appt.getStatus() == "Completed")
                {
                    deptCompleted++;
                }
            }
        }

        m_departmentTable->setItem(row, 0, new QTableWidgetItem(QString::number(deptId)));
        m_departmentTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(dept->getName())));
        m_departmentTable->setItem(row, 2, new QTableWidgetItem(QString::number(dept->getDoctorIds().size())));
        m_departmentTable->setItem(row, 3, new QTableWidgetItem(QString::number(uCount)));
        m_departmentTable->setItem(row, 4, new QTableWidgetItem(QString::number(rCount)));
        m_departmentTable->setItem(row, 5, new QTableWidgetItem(QString::number(deptAppts)));
        m_departmentTable->setItem(row, 6, new QTableWidgetItem(QString::number(deptCompleted)));
    }

    int availableDoctors = 0;
    m_doctorTable->setRowCount(static_cast<int>(doctors.size()));
    for (int row = 0; row < static_cast<int>(doctors.size()); ++row)
    {
        const Doctor& doc = doctors[row];
        const int docId = doc.getDoctorId();
        if (doc.isAvailable())
        {
            availableDoctors++;
        }

        QString deptName = QStringLiteral("Dept #%1").arg(doc.getDepartmentId());
        if (Department* dept = m_hospital.findDepartment(doc.getDepartmentId()))
        {
            deptName = QString::fromStdString(dept->getName());
        }

        int docAssigned = 0;
        int docCompleted = 0;
        for (const Appointment& appt : appointments)
        {
            if (appt.hasAssignedDoctor() && appt.getDoctorID() == docId)
            {
                if (appt.getStatus() == "Assigned") docAssigned++;
                else if (appt.getStatus() == "Completed") docCompleted++;
            }
        }

        const QString statusText = doc.isAvailable() ? QStringLiteral("Available") : QStringLiteral("Unavailable");
        QTableWidgetItem* statusItem = new QTableWidgetItem(statusText);
        QFont f = statusItem->font();
        f.setBold(true);
        statusItem->setFont(f);
        statusItem->setForeground(QColor(doc.isAvailable()
            ? (isDark ? QStringLiteral("#68D391") : QStringLiteral("#2F855A"))
            : (isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030"))));

        m_doctorTable->setItem(row, 0, new QTableWidgetItem(QString::number(docId)));
        m_doctorTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(doc.getName())));
        m_doctorTable->setItem(row, 2, new QTableWidgetItem(deptName));
        m_doctorTable->setItem(row, 3, statusItem);
        m_doctorTable->setItem(row, 4, new QTableWidgetItem(QString::number(docAssigned)));
        m_doctorTable->setItem(row, 5, new QTableWidgetItem(QString::number(docCompleted)));
        m_doctorTable->setItem(row, 6, new QTableWidgetItem(QString::number(docAssigned + docCompleted)));
    }

    m_patientsValue->setText(QString::number(patients.size()));
    m_appointmentsValue->setText(QString::number(appointments.size()));
    m_waitingValue->setText(QStringLiteral("%1  (%2 / %3)").arg(totalUrgent + totalRoutine).arg(totalUrgent).arg(totalRoutine));
    m_doctorsValue->setText(QStringLiteral("%1 / %2").arg(availableDoctors).arg(doctors.size()));

    m_scheduledValue->setText(QString::number(scheduled));
    m_waitingStatusValue->setText(QString::number(waiting));
    m_assignedValue->setText(QString::number(assigned));
    m_completedValue->setText(QString::number(completed));
    m_cancelledValue->setText(QString::number(cancelled));
}

void ReportsPage::onExportReport()
{
    const QString defaultName = QStringLiteral("MediAssist_Report_%1.txt")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));

    const QString filePath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Export Operational Report"),
        defaultName,
        QStringLiteral("Text Files (*.txt);;All Files (*)")
    );

    if (filePath.isEmpty())
    {
        return;
    }

    QFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, QStringLiteral("Export Failed"), QStringLiteral("Could not open file for writing."));
        return;
    }

    QTextStream out(&outFile);
    out << "============================================================\n";
    out << "MEDIASSIST OPERATIONAL REPORT\n";
    out << "Generated: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n";
    out << "============================================================\n\n";
    out << "Registered Patients: " << m_patientsValue->text() << "\n";
    out << "Total Appointments:  " << m_appointmentsValue->text() << "\n";
    out << "Waiting Queue:       " << m_waitingValue->text() << "\n";
    out << "Doctors (Avail/Tot): " << m_doctorsValue->text() << "\n";
    out << "Workflow Breakdown:  Scheduled: " << m_scheduledValue->text()
        << " | Waiting: " << m_waitingStatusValue->text()
        << " | Assigned: " << m_assignedValue->text()
        << " | Completed: " << m_completedValue->text()
        << " | Cancelled: " << m_cancelledValue->text() << "\n\n";

    out << "--- DEPARTMENT STATISTICS ---\n";
    for (int row = 0; row < m_departmentTable->rowCount(); ++row)
    {
        out << "ID " << m_departmentTable->item(row, 0)->text()
            << " | " << m_departmentTable->item(row, 1)->text()
            << " | Doctors: " << m_departmentTable->item(row, 2)->text()
            << " | Urgent: " << m_departmentTable->item(row, 3)->text()
            << " | Routine: " << m_departmentTable->item(row, 4)->text()
            << " | Total Appts: " << m_departmentTable->item(row, 5)->text()
            << " | Completed: " << m_departmentTable->item(row, 6)->text()
            << "\n";
    }

    out << "\n--- DOCTOR WORKLOAD ---\n";
    for (int row = 0; row < m_doctorTable->rowCount(); ++row)
    {
        out << "ID " << m_doctorTable->item(row, 0)->text()
            << " | " << m_doctorTable->item(row, 1)->text()
            << " (" << m_doctorTable->item(row, 2)->text() << ")"
            << " | " << m_doctorTable->item(row, 3)->text()
            << " | Assigned: " << m_doctorTable->item(row, 4)->text()
            << " | Completed: " << m_doctorTable->item(row, 5)->text()
            << " | Total: " << m_doctorTable->item(row, 6)->text()
            << "\n";
    }

    outFile.close();
    QMessageBox::information(this, QStringLiteral("Report Exported"), QStringLiteral("Operational report saved to:\n%1").arg(filePath));
}
