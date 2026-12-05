#include "OverviewPage.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"
#include "FlowLayout.h"
#include "SmoothScroll.h"

namespace
{
QFrame* createMetricCard(const QString& title, QLabel*& valueOut, QLabel*& subOut, QWidget* parent)
{
    QFrame* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("sectionCard"));

    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(4);

    QLabel* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("cardDescription"));
    titleLabel->setWordWrap(true);

    valueOut = new QLabel(QStringLiteral("0"), card);
    valueOut->setObjectName(QStringLiteral("cardTitle"));
    QFont f = valueOut->font();
    f.setPointSize(18);
    f.setBold(true);
    valueOut->setFont(f);

    subOut = new QLabel(card);
    subOut->setObjectName(QStringLiteral("cardNote"));
    subOut->setWordWrap(true);

    layout->addWidget(titleLabel);
    layout->addWidget(valueOut);
    layout->addWidget(subOut);
    return card;
}
} // namespace

OverviewPage::OverviewPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_patientsValue(nullptr)
    , m_patientsSub(nullptr)
    , m_waitingValue(nullptr)
    , m_waitingSub(nullptr)
    , m_consultationsValue(nullptr)
    , m_consultationsSub(nullptr)
    , m_departmentsValue(nullptr)
    , m_departmentsSub(nullptr)
    , m_triageTable(nullptr)
    , m_activeTable(nullptr)
{
    setupUi();
    refresh();
}

void OverviewPage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    // Top KPI Row
    QHBoxLayout* kpiLayout = new QHBoxLayout();
    kpiLayout->setSpacing(14);
    kpiLayout->addWidget(createMetricCard(QStringLiteral("Registered Patients"), m_patientsValue, m_patientsSub, this), 1);
    kpiLayout->addWidget(createMetricCard(QStringLiteral("Waiting in Triage"), m_waitingValue, m_waitingSub, this), 1);
    kpiLayout->addWidget(createMetricCard(QStringLiteral("Active Consultations"), m_consultationsValue, m_consultationsSub, this), 1);
    kpiLayout->addWidget(createMetricCard(QStringLiteral("Clinical Departments"), m_departmentsValue, m_departmentsSub, this), 1);
    rootLayout->addLayout(kpiLayout);

    // Quick Actions Bar
    QFrame* actionsCard = new QFrame(this);
    actionsCard->setObjectName(QStringLiteral("sectionCard"));
    QHBoxLayout* actionsLayout = new QHBoxLayout(actionsCard);
    actionsLayout->setContentsMargins(20, 14, 20, 14);
    actionsLayout->setSpacing(12);

    QLabel* actionsLabel = new QLabel(QStringLiteral("Quick Actions:"), actionsCard);
    actionsLabel->setObjectName(QStringLiteral("cardTitle"));
    actionsLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    actionsLayout->addWidget(actionsLabel, 0, Qt::AlignTop);

    FlowWidget* actionsFlow = new FlowWidget(actionsCard, 10, 8);

    QPushButton* bookBtn = new QPushButton(QStringLiteral("Book Appointment"), actionsFlow);
    bookBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    bookBtn->setCursor(Qt::PointingHandCursor);
    connect(bookBtn, &QPushButton::clicked, this, &OverviewPage::bookAppointmentRequested);
    actionsFlow->flowLayout()->addWidget(bookBtn);

    QPushButton* regPatientBtn = new QPushButton(QStringLiteral("Register Patient"), actionsFlow);
    regPatientBtn->setProperty("variant", QStringLiteral("secondary"));
    regPatientBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    regPatientBtn->setCursor(Qt::PointingHandCursor);
    connect(regPatientBtn, &QPushButton::clicked, this, &OverviewPage::registerPatientRequested);
    actionsFlow->flowLayout()->addWidget(regPatientBtn);

    QPushButton* checkInBtn = new QPushButton(QStringLiteral("Check In Patient"), actionsFlow);
    checkInBtn->setProperty("variant", QStringLiteral("secondary"));
    checkInBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    checkInBtn->setCursor(Qt::PointingHandCursor);
    connect(checkInBtn, &QPushButton::clicked, this, &OverviewPage::checkInPatientRequested);
    actionsFlow->flowLayout()->addWidget(checkInBtn);

    QPushButton* regDoctorBtn = new QPushButton(QStringLiteral("Register Doctor"), actionsFlow);
    regDoctorBtn->setProperty("variant", QStringLiteral("secondary"));
    regDoctorBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    regDoctorBtn->setCursor(Qt::PointingHandCursor);
    connect(regDoctorBtn, &QPushButton::clicked, this, &OverviewPage::registerDoctorRequested);
    actionsFlow->flowLayout()->addWidget(regDoctorBtn);

    QPushButton* triageBtn = new QPushButton(QStringLiteral("Triage && Waiting"), actionsFlow);
    triageBtn->setProperty("variant", QStringLiteral("secondary"));
    triageBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    triageBtn->setCursor(Qt::PointingHandCursor);
    connect(triageBtn, &QPushButton::clicked, this, [this]() { emit navigateRequested(2); });
    actionsFlow->flowLayout()->addWidget(triageBtn);

    QPushButton* reportsBtn = new QPushButton(QStringLiteral("View Reports"), actionsFlow);
    reportsBtn->setProperty("variant", QStringLiteral("secondary"));
    reportsBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    reportsBtn->setCursor(Qt::PointingHandCursor);
    connect(reportsBtn, &QPushButton::clicked, this, [this]() { emit navigateRequested(6); });
    actionsFlow->flowLayout()->addWidget(reportsBtn);

    actionsLayout->addWidget(actionsFlow, 1);
    rootLayout->addWidget(actionsCard);

    // Bottom 2-card live operational view
    QHBoxLayout* tablesLayout = new QHBoxLayout();
    tablesLayout->setSpacing(16);

    // Left Card: Next Eligible Patient per Department
    QFrame* triageCard = new QFrame(this);
    triageCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* triageLayout = new QVBoxLayout(triageCard);
    triageLayout->setContentsMargins(18, 16, 18, 16);
    triageLayout->setSpacing(10);

    QHBoxLayout* triageHeader = new QHBoxLayout();
    QLabel* triageTitle = new QLabel(QStringLiteral("Triage Spotlight (Next Eligible per Department)"), triageCard);
    triageTitle->setObjectName(QStringLiteral("cardTitle"));
    triageTitle->setWordWrap(true);
    triageHeader->addWidget(triageTitle, 1);
    triageLayout->addLayout(triageHeader);

    m_triageTable = new QTableWidget(0, 6, triageCard);
    m_triageTable->setHorizontalHeaderLabels({
        QStringLiteral("Department"),
        QStringLiteral("Next Patient"),
        QStringLiteral("Priority"),
        QStringLiteral("Score"),
        QStringLiteral("Waiting"),
        QStringLiteral("Action")
    });
    m_triageTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_triageTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_triageTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_triageTable->setAlternatingRowColors(true);
    m_triageTable->setShowGrid(true);
    MediAssistUi::enableSmoothTableScroll(m_triageTable);
    m_triageTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_triageTable->setTextElideMode(Qt::ElideRight);
    m_triageTable->verticalHeader()->setVisible(false);
    m_triageTable->verticalHeader()->setDefaultSectionSize(44);

    QHeaderView* tHeader = m_triageTable->horizontalHeader();
    tHeader->setSectionResizeMode(0, QHeaderView::Stretch);
    tHeader->setSectionResizeMode(1, QHeaderView::Stretch);
    tHeader->setSectionResizeMode(2, QHeaderView::Fixed);
    tHeader->setSectionResizeMode(3, QHeaderView::Fixed);
    tHeader->setSectionResizeMode(4, QHeaderView::Fixed);
    tHeader->setSectionResizeMode(5, QHeaderView::Fixed);
    m_triageTable->setColumnWidth(2, 76);
    m_triageTable->setColumnWidth(3, 54);
    m_triageTable->setColumnWidth(4, 64);
    m_triageTable->setColumnWidth(5, 96);

    connect(m_triageTable, &QTableWidget::cellDoubleClicked, this, [this](int, int) {
        emit navigateRequested(2);
    });

    triageLayout->addWidget(m_triageTable, 1);
    tablesLayout->addWidget(triageCard, 1);

    // Right Card: Active & Upcoming Appointments (Assigned + Scheduled)
    QFrame* activeCard = new QFrame(this);
    activeCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* activeLayout = new QVBoxLayout(activeCard);
    activeLayout->setContentsMargins(18, 16, 18, 16);
    activeLayout->setSpacing(10);

    QLabel* activeTitle = new QLabel(QStringLiteral("Active Consultations & Scheduled"), activeCard);
    activeTitle->setObjectName(QStringLiteral("cardTitle"));
    activeLayout->addWidget(activeTitle);

    m_activeTable = new QTableWidget(0, 5, activeCard);
    m_activeTable->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Patient"),
        QStringLiteral("Department"),
        QStringLiteral("Doctor"),
        QStringLiteral("Status")
    });
    m_activeTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_activeTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_activeTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_activeTable->setAlternatingRowColors(true);
    m_activeTable->setShowGrid(true);
    MediAssistUi::enableSmoothTableScroll(m_activeTable);
    m_activeTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_activeTable->setTextElideMode(Qt::ElideRight);
    m_activeTable->verticalHeader()->setVisible(false);
    m_activeTable->verticalHeader()->setDefaultSectionSize(36);

    QHeaderView* aHeader = m_activeTable->horizontalHeader();
    aHeader->setSectionResizeMode(0, QHeaderView::Fixed);
    aHeader->setSectionResizeMode(1, QHeaderView::Stretch);
    aHeader->setSectionResizeMode(2, QHeaderView::Stretch);
    aHeader->setSectionResizeMode(3, QHeaderView::Stretch);
    aHeader->setSectionResizeMode(4, QHeaderView::Fixed);
    m_activeTable->setColumnWidth(0, 48);
    m_activeTable->setColumnWidth(4, 92);

    connect(m_activeTable, &QTableWidget::cellDoubleClicked, this, [this](int, int) {
        emit navigateRequested(3);
    });

    activeLayout->addWidget(m_activeTable, 1);
    tablesLayout->addWidget(activeCard, 1);

    rootLayout->addLayout(tablesLayout, 1);
}

void OverviewPage::refresh()
{
    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

    const vector<Patient> patients = m_hospital.getAllPatients();
    const vector<Doctor> doctors = m_hospital.getAllDoctors();
    const vector<Appointment> appointments = m_hospital.getAllAppointments();
    vector<Department*> departments = m_hospital.getAllDepartments();

    std::sort(departments.begin(), departments.end(), [](const Department* a, const Department* b) {
        return a->getDepartmentId() < b->getDepartmentId();
    });

    int availableDoctors = 0;
    for (const Doctor& doc : doctors)
    {
        if (doc.isAvailable())
        {
            availableDoctors++;
        }
    }

    int scheduledCount = 0;
    int assignedCount = 0;
    int completedCount = 0;
    vector<Appointment> activeAppts;
    for (const Appointment& appt : appointments)
    {
        const string& st = appt.getStatus();
        if (st == "Scheduled")
        {
            scheduledCount++;
            activeAppts.push_back(appt);
        }
        else if (st == "Assigned")
        {
            assignedCount++;
            activeAppts.push_back(appt);
        }
        else if (st == "Completed")
        {
            completedCount++;
        }
    }

    // Sort Assigned first, then Scheduled, by ID
    std::sort(activeAppts.begin(), activeAppts.end(), [](const Appointment& a, const Appointment& b) {
        if (a.getStatus() != b.getStatus())
        {
            return a.getStatus() == "Assigned";
        }
        return a.getAppointmentID() < b.getAppointmentID();
    });

    int totalUrgent = 0;
    int totalRoutine = 0;

    m_triageTable->setRowCount(static_cast<int>(departments.size()));
    for (int row = 0; row < static_cast<int>(departments.size()); ++row)
    {
        const Department* dept = departments[row];
        const int deptId = dept->getDepartmentId();

        vector<WaitingAppointmentInfo> urgentList;
        vector<WaitingAppointmentInfo> routineList;
        m_hospital.getUrgentWaitingList(deptId, urgentList);
        m_hospital.getRoutineWaitingList(deptId, routineList);
        totalUrgent += static_cast<int>(urgentList.size());
        totalRoutine += static_cast<int>(routineList.size());
        const int deptWaiting = static_cast<int>(urgentList.size() + routineList.size());

        WaitingAppointmentInfo nextInfo{};
        bool hasWaiting = false;
        m_hospital.peekNextWaitingAppointment(deptId, nextInfo, hasWaiting);

        m_triageTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(dept->getName())));

        if (hasWaiting)
        {
            const bool isUrgent = (nextInfo.priority == Priority::Urgent);
            QTableWidgetItem* prioItem = new QTableWidgetItem(isUrgent ? QStringLiteral("Urgent") : QStringLiteral("Routine"));
            QFont pf = prioItem->font();
            pf.setBold(true);
            prioItem->setFont(pf);
            prioItem->setForeground(QColor(isUrgent
                ? (isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030"))
                : (isDark ? QStringLiteral("#63B3ED") : QStringLiteral("#2B6CB0"))));

            m_triageTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(nextInfo.patientName)));
            m_triageTable->setItem(row, 2, prioItem);
            m_triageTable->setItem(row, 3, new QTableWidgetItem(QString::number(nextInfo.triageScore)));
        }
        else
        {
            m_triageTable->setItem(row, 1, new QTableWidgetItem(QStringLiteral("No patients waiting")));
            m_triageTable->setItem(row, 2, new QTableWidgetItem(QStringLiteral("—")));
            m_triageTable->setItem(row, 3, new QTableWidgetItem(QStringLiteral("—")));
        }

        m_triageTable->setItem(row, 4, new QTableWidgetItem(QString::number(deptWaiting)));

        m_triageTable->removeCellWidget(row, 5);
        if (hasWaiting)
        {
            QWidget* actionContainer = new QWidget(m_triageTable);
            actionContainer->setAutoFillBackground(false);
            QHBoxLayout* actionLayout = new QHBoxLayout(actionContainer);
            // QTableWidget::item QSS padding (6px vertical, 10px horizontal) already insets cell widgets
            actionLayout->setContentsMargins(0, 0, 0, 0);
            actionLayout->setAlignment(Qt::AlignCenter);

            QPushButton* assignBtn = new QPushButton(QStringLiteral("Assign"), actionContainer);
            assignBtn->setObjectName(QStringLiteral("compactTableButton"));
            assignBtn->setCursor(Qt::PointingHandCursor);
            assignBtn->setFixedSize(68, 28);
            assignBtn->setToolTip(QStringLiteral("Assign next eligible patient in %1")
                                      .arg(QString::fromStdString(dept->getName())));
            connect(assignBtn, &QPushButton::clicked, this, [this, deptId]() {
                assignNextForDepartment(deptId);
            });

            actionLayout->addWidget(assignBtn);
            m_triageTable->setCellWidget(row, 5, actionContainer);
        }
        else
        {
            QTableWidgetItem* emptyAction = new QTableWidgetItem(QStringLiteral("—"));
            emptyAction->setTextAlignment(Qt::AlignCenter);
            m_triageTable->setItem(row, 5, emptyAction);
        }
    }

    m_activeTable->setRowCount(static_cast<int>(activeAppts.size()));
    for (int row = 0; row < static_cast<int>(activeAppts.size()); ++row)
    {
        const Appointment& appt = activeAppts[row];

        QString patientName = QStringLiteral("Patient #%1").arg(appt.getPatientID());
        if (const Patient* p = m_hospital.findPatient(appt.getPatientID()))
        {
            patientName = QString::fromStdString(p->getName());
        }

        QString deptName = QStringLiteral("Dept #%1").arg(appt.getDepartmentID());
        if (Department* d = m_hospital.findDepartment(appt.getDepartmentID()))
        {
            deptName = QString::fromStdString(d->getName());
        }

        QString docName = QStringLiteral("Unassigned");
        if (appt.hasAssignedDoctor())
        {
            if (Doctor* doc = m_hospital.findDoctor(appt.getDoctorID()))
            {
                docName = QString::fromStdString(doc->getName());
            }
            else
            {
                docName = QStringLiteral("Doctor #%1").arg(appt.getDoctorID());
            }
        }

        const bool isAssigned = (appt.getStatus() == "Assigned");
        QTableWidgetItem* statusItem = new QTableWidgetItem(QString::fromStdString(appt.getStatus()));
        QFont sf = statusItem->font();
        sf.setBold(true);
        statusItem->setFont(sf);
        statusItem->setForeground(QColor(isAssigned
            ? (isDark ? QStringLiteral("#68D391") : QStringLiteral("#2F855A"))
            : (isDark ? QStringLiteral("#F6E05E") : QStringLiteral("#B7791F"))));

        m_activeTable->setItem(row, 0, new QTableWidgetItem(QString::number(appt.getAppointmentID())));
        m_activeTable->setItem(row, 1, new QTableWidgetItem(patientName));
        m_activeTable->setItem(row, 2, new QTableWidgetItem(deptName));
        m_activeTable->setItem(row, 3, new QTableWidgetItem(docName));
        m_activeTable->setItem(row, 4, statusItem);
    }

    m_patientsValue->setText(QString::number(patients.size()));
    m_patientsSub->setText(QStringLiteral("%1 completed visits").arg(completedCount));

    m_waitingValue->setText(QString::number(totalUrgent + totalRoutine));
    m_waitingSub->setText(QStringLiteral("%1 Urgent  ·  %2 Routine").arg(totalUrgent).arg(totalRoutine));

    m_consultationsValue->setText(QString::number(assignedCount));
    m_consultationsSub->setText(QStringLiteral("%1 Scheduled  ·  %2/%3 Docs Free").arg(scheduledCount).arg(availableDoctors).arg(doctors.size()));

    m_departmentsValue->setText(QString::number(departments.size()));
    m_departmentsSub->setText(QStringLiteral("%1 total doctors").arg(doctors.size()));
}

void OverviewPage::assignNextForDepartment(int deptId)
{
    DoctorAssignmentResult result{};
    if (!m_hospital.assignNextPatient(deptId, result))
    {
        QMessageBox::warning(
            this,
            QStringLiteral("Assignment Failed"),
            QString::fromStdString(result.message.empty() ? string("Could not assign next patient.") : result.message)
        );
        refresh();
        return;
    }

    const QString priorityText = (result.priority == Priority::Urgent)
        ? QStringLiteral("Urgent")
        : QStringLiteral("Routine");

    QMessageBox::information(
        this,
        QStringLiteral("Doctor Assigned"),
        QStringLiteral("Assigned %1 to %2.\nAppointment #%3 (%4, Score: %5)\nDepartment: %6")
            .arg(QString::fromStdString(result.doctorName))
            .arg(QString::fromStdString(result.patientName))
            .arg(result.appointmentID)
            .arg(priorityText)
            .arg(result.triageScore)
            .arg(QString::fromStdString(result.departmentName))
    );

    refresh();
}

