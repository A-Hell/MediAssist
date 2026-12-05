#include "TriagePage.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QButtonGroup>
#include <QDialog>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
class CheckInAppointmentDialog : public QDialog
{
public:
    explicit CheckInAppointmentDialog(HospitalSystem& hospital, QWidget* parent = nullptr)
        : QDialog(parent)
        , m_hospital(hospital)
        , m_checkedInDepartmentId(-1)
    {
        setWindowTitle(QStringLiteral("Check In Scheduled Appointment"));
        setMinimumSize(780, 440);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(QStringLiteral("Select a Scheduled Appointment to Check In"), this);
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        vector<Appointment> allAppointments = m_hospital.getAllAppointments();
        vector<Appointment> scheduled;
        for (const Appointment& appt : allAppointments)
        {
            if (appt.getStatus() == "Scheduled")
            {
                scheduled.push_back(appt);
            }
        }
        std::sort(scheduled.begin(), scheduled.end(), [](const Appointment& a, const Appointment& b) {
            return a.getAppointmentID() < b.getAppointmentID();
        });

        m_table = new QTableWidget(static_cast<int>(scheduled.size()), 6, this);
        m_table->setHorizontalHeaderLabels({
            QStringLiteral("Appt ID"),
            QStringLiteral("Patient"),
            QStringLiteral("Department"),
            QStringLiteral("Date"),
            QStringLiteral("Time"),
            QStringLiteral("Symptoms")
        });
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setSelectionMode(QAbstractItemView::SingleSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->setAlternatingRowColors(true);
        m_table->setShowGrid(true);
        m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_table->setTextElideMode(Qt::ElideRight);
        m_table->verticalHeader()->setVisible(false);
        m_table->verticalHeader()->setDefaultSectionSize(36);

        QHeaderView* header = m_table->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        header->setSectionResizeMode(2, QHeaderView::Stretch);
        header->setSectionResizeMode(3, QHeaderView::Fixed);
        header->setSectionResizeMode(4, QHeaderView::Fixed);
        header->setSectionResizeMode(5, QHeaderView::Stretch);
        m_table->setColumnWidth(0, 68);
        m_table->setColumnWidth(3, 100);
        m_table->setColumnWidth(4, 68);

        for (int row = 0; row < static_cast<int>(scheduled.size()); ++row)
        {
            const Appointment& appt = scheduled[row];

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

            QStringList syms;
            for (Symptom s : appt.getSymptoms())
            {
                syms << QString::fromStdString(m_hospital.symptomToString(s));
            }

            QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(appt.getAppointmentID()));
            idItem->setData(Qt::UserRole, appt.getAppointmentID());

            m_table->setItem(row, 0, idItem);
            m_table->setItem(row, 1, new QTableWidgetItem(patientName));
            m_table->setItem(row, 2, new QTableWidgetItem(deptName));
            m_table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(appt.getAppointmentDate())));
            m_table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(appt.getAppointmentTime())));
            m_table->setItem(row, 5, new QTableWidgetItem(syms.join(QStringLiteral(", "))));
        }

        rootLayout->addWidget(m_table, 1);

        if (scheduled.empty())
        {
            QLabel* emptyNote = new QLabel(QStringLiteral("No Scheduled appointments available to check in."), this);
            emptyNote->setObjectName(QStringLiteral("cardNote"));
            rootLayout->addWidget(emptyNote);
        }

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        buttonLayout->addStretch(1);

        QPushButton* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
        cancelButton->setProperty("variant", QStringLiteral("secondary"));
        cancelButton->setCursor(Qt::PointingHandCursor);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

        m_checkInButton = new QPushButton(QStringLiteral("Check In"), this);
        m_checkInButton->setCursor(Qt::PointingHandCursor);
        m_checkInButton->setEnabled(!scheduled.empty());
        m_checkInButton->setDefault(true);

        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(m_checkInButton);
        rootLayout->addLayout(buttonLayout);

        if (!scheduled.empty())
        {
            m_table->selectRow(0);
        }

        connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
            m_checkInButton->setEnabled(!m_table->selectedItems().isEmpty());
        });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) {
            performCheckIn();
        });
        connect(m_checkInButton, &QPushButton::clicked, this, &CheckInAppointmentDialog::performCheckIn);
    }

    int checkedInDepartmentId() const { return m_checkedInDepartmentId; }

private:
    void performCheckIn()
    {
        const QList<QTableWidgetItem*> selected = m_table->selectedItems();
        if (selected.isEmpty())
        {
            return;
        }

        const int row = selected.first()->row();
        QTableWidgetItem* idItem = m_table->item(row, 0);
        if (!idItem)
        {
            return;
        }
        const int apptId = idItem->data(Qt::UserRole).toInt();

        CheckInResult result{};
        if (!m_hospital.checkInAppointment(apptId, result))
        {
            QMessageBox::warning(
                this,
                QStringLiteral("Check-In Failed"),
                QString::fromStdString(result.message.empty() ? string("Could not check in appointment.") : result.message)
            );
            return;
        }

        m_checkedInDepartmentId = result.departmentID;

        const QString priorityText = (result.priority == Priority::Urgent)
            ? QStringLiteral("Urgent (MaxHeap)")
            : QStringLiteral("Routine (FIFO Queue)");

        QMessageBox::information(
            this,
            QStringLiteral("Check-In Complete"),
            QStringLiteral("Appointment #%1 checked into %2.\nPriority: %3 (Score: %4)")
                .arg(result.appointmentID)
                .arg(QString::fromStdString(result.departmentName))
                .arg(priorityText)
                .arg(result.triageScore)
        );
        accept();
    }

    HospitalSystem& m_hospital;
    QTableWidget* m_table;
    QPushButton* m_checkInButton;
    int m_checkedInDepartmentId;
};
} // namespace

TriagePage::TriagePage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_selectedDepartmentId(-1)
    , m_deptScrollArea(nullptr)
    , m_deptBarContainer(nullptr)
    , m_deptBarLayout(nullptr)
    , m_deptGroup(nullptr)
    , m_summaryLabel(nullptr)
    , m_checkInButton(nullptr)
    , m_assignButton(nullptr)
    , m_nextUpTitle(nullptr)
    , m_nextUpBadge(nullptr)
    , m_nextUpDetails(nullptr)
    , m_urgentTable(nullptr)
    , m_routineTable(nullptr)
{
    setupUi();
    refresh();
}

void TriagePage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    // Top scrollable department switcher + actions
    QFrame* toolbarCard = new QFrame(this);
    toolbarCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* toolbarOuterLayout = new QVBoxLayout(toolbarCard);
    toolbarOuterLayout->setContentsMargins(20, 14, 20, 14);
    toolbarOuterLayout->setSpacing(12);

    QHBoxLayout* topRowLayout = new QHBoxLayout();
    topRowLayout->setContentsMargins(0, 0, 0, 0);
    topRowLayout->setSpacing(12);

    m_deptScrollArea = new QScrollArea(toolbarCard);
    m_deptScrollArea->setObjectName(QStringLiteral("deptScrollArea"));
    m_deptScrollArea->setWidgetResizable(true);
    m_deptScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_deptScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_deptScrollArea->setFixedHeight(44);

    m_deptBarContainer = new QWidget(m_deptScrollArea);
    m_deptBarContainer->setObjectName(QStringLiteral("deptBarContainer"));
    m_deptBarLayout = new QHBoxLayout(m_deptBarContainer);
    m_deptBarLayout->setContentsMargins(0, 0, 0, 0);
    m_deptBarLayout->setSpacing(8);
    m_deptBarLayout->addStretch(1);

    m_deptScrollArea->setWidget(m_deptBarContainer);
    topRowLayout->addWidget(m_deptScrollArea, 1);

    m_deptGroup = new QButtonGroup(this);
    m_deptGroup->setExclusive(true);
    connect(m_deptGroup, &QButtonGroup::idClicked, this, &TriagePage::onDepartmentSelected);

    m_checkInButton = new QPushButton(QStringLiteral("Check In Appointment"), toolbarCard);
    m_checkInButton->setProperty("variant", QStringLiteral("secondary"));
    m_checkInButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_checkInButton->setCursor(Qt::PointingHandCursor);
    connect(m_checkInButton, &QPushButton::clicked, this, &TriagePage::onCheckInAppointment);
    topRowLayout->addWidget(m_checkInButton);

    m_assignButton = new QPushButton(QStringLiteral("Assign Next Patient"), toolbarCard);
    m_assignButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_assignButton->setCursor(Qt::PointingHandCursor);
    m_assignButton->setEnabled(false);
    connect(m_assignButton, &QPushButton::clicked, this, &TriagePage::onAssignNextPatient);
    topRowLayout->addWidget(m_assignButton);

    toolbarOuterLayout->addLayout(topRowLayout);

    m_summaryLabel = new QLabel(toolbarCard);
    m_summaryLabel->setObjectName(QStringLiteral("cardDescription"));
    m_summaryLabel->setWordWrap(true);
    toolbarOuterLayout->addWidget(m_summaryLabel);

    rootLayout->addWidget(toolbarCard);

    // Next eligible patient banner
    QFrame* nextUpCard = new QFrame(this);
    nextUpCard->setObjectName(QStringLiteral("sectionCard"));
    QHBoxLayout* nextUpLayout = new QHBoxLayout(nextUpCard);
    nextUpLayout->setContentsMargins(20, 14, 20, 14);
    nextUpLayout->setSpacing(12);

    m_nextUpTitle = new QLabel(QStringLiteral("Next Eligible Patient:"), nextUpCard);
    m_nextUpTitle->setObjectName(QStringLiteral("cardTitle"));
    m_nextUpTitle->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    nextUpLayout->addWidget(m_nextUpTitle);

    m_nextUpBadge = new QLabel(nextUpCard);
    m_nextUpBadge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    nextUpLayout->addWidget(m_nextUpBadge);

    m_nextUpDetails = new QLabel(nextUpCard);
    m_nextUpDetails->setObjectName(QStringLiteral("cardDescription"));
    m_nextUpDetails->setWordWrap(true);
    nextUpLayout->addWidget(m_nextUpDetails, 1);

    rootLayout->addWidget(nextUpCard);

    // Side-by-side Urgent (MaxHeap) & Routine (FIFO Queue) waiting lists
    QHBoxLayout* listsLayout = new QHBoxLayout();
    listsLayout->setContentsMargins(0, 0, 0, 0);
    listsLayout->setSpacing(16);

    // Urgent card
    QFrame* urgentCard = new QFrame(this);
    urgentCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* urgentLayout = new QVBoxLayout(urgentCard);
    urgentLayout->setContentsMargins(18, 16, 18, 16);
    urgentLayout->setSpacing(10);

    QLabel* urgentHeading = new QLabel(QStringLiteral("Urgent Waiting List (MaxHeap)"), urgentCard);
    urgentHeading->setObjectName(QStringLiteral("cardTitle"));
    urgentLayout->addWidget(urgentHeading);

    m_urgentTable = new QTableWidget(0, 7, urgentCard);
    m_urgentTable->setHorizontalHeaderLabels({
        QStringLiteral("#"),
        QStringLiteral("Appt"),
        QStringLiteral("Patient"),
        QStringLiteral("Score"),
        QStringLiteral("Arrival"),
        QStringLiteral("Date"),
        QStringLiteral("Time")
    });
    m_urgentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_urgentTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_urgentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_urgentTable->setAlternatingRowColors(true);
    m_urgentTable->setShowGrid(true);
    m_urgentTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_urgentTable->setTextElideMode(Qt::ElideRight);
    m_urgentTable->verticalHeader()->setVisible(false);
    m_urgentTable->verticalHeader()->setDefaultSectionSize(36);

    QHeaderView* uHeader = m_urgentTable->horizontalHeader();
    uHeader->setSectionResizeMode(0, QHeaderView::Fixed);
    uHeader->setSectionResizeMode(1, QHeaderView::Fixed);
    uHeader->setSectionResizeMode(2, QHeaderView::Stretch);
    uHeader->setSectionResizeMode(3, QHeaderView::Fixed);
    uHeader->setSectionResizeMode(4, QHeaderView::Fixed);
    uHeader->setSectionResizeMode(5, QHeaderView::Fixed);
    uHeader->setSectionResizeMode(6, QHeaderView::Fixed);
    m_urgentTable->setColumnWidth(0, 38);
    m_urgentTable->setColumnWidth(1, 52);
    m_urgentTable->setColumnWidth(3, 56);
    m_urgentTable->setColumnWidth(4, 62);
    m_urgentTable->setColumnWidth(5, 95);
    m_urgentTable->setColumnWidth(6, 62);

    urgentLayout->addWidget(m_urgentTable, 1);
    listsLayout->addWidget(urgentCard, 1);

    // Routine card
    QFrame* routineCard = new QFrame(this);
    routineCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* routineLayout = new QVBoxLayout(routineCard);
    routineLayout->setContentsMargins(18, 16, 18, 16);
    routineLayout->setSpacing(10);

    QLabel* routineHeading = new QLabel(QStringLiteral("Routine Waiting List (FIFO Queue)"), routineCard);
    routineHeading->setObjectName(QStringLiteral("cardTitle"));
    routineLayout->addWidget(routineHeading);

    m_routineTable = new QTableWidget(0, 5, routineCard);
    m_routineTable->setHorizontalHeaderLabels({
        QStringLiteral("#"),
        QStringLiteral("Appt"),
        QStringLiteral("Patient"),
        QStringLiteral("Date"),
        QStringLiteral("Time")
    });
    m_routineTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_routineTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_routineTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_routineTable->setAlternatingRowColors(true);
    m_routineTable->setShowGrid(true);
    m_routineTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_routineTable->setTextElideMode(Qt::ElideRight);
    m_routineTable->verticalHeader()->setVisible(false);
    m_routineTable->verticalHeader()->setDefaultSectionSize(36);

    QHeaderView* rHeader = m_routineTable->horizontalHeader();
    rHeader->setSectionResizeMode(0, QHeaderView::Fixed);
    rHeader->setSectionResizeMode(1, QHeaderView::Fixed);
    rHeader->setSectionResizeMode(2, QHeaderView::Stretch);
    rHeader->setSectionResizeMode(3, QHeaderView::Fixed);
    rHeader->setSectionResizeMode(4, QHeaderView::Fixed);
    m_routineTable->setColumnWidth(0, 38);
    m_routineTable->setColumnWidth(1, 52);
    m_routineTable->setColumnWidth(3, 95);
    m_routineTable->setColumnWidth(4, 62);

    routineLayout->addWidget(m_routineTable, 1);
    listsLayout->addWidget(routineCard, 1);

    rootLayout->addLayout(listsLayout, 1);
}

void TriagePage::populateDepartments()
{
    for (QAbstractButton* btn : m_deptGroup->buttons())
    {
        m_deptGroup->removeButton(btn);
        m_deptBarLayout->removeWidget(btn);
        btn->hide();
        btn->deleteLater();
    }

    vector<Department*> departments = m_hospital.getAllDepartments();
    std::sort(departments.begin(), departments.end(), [](const Department* a, const Department* b) {
        return a->getDepartmentId() < b->getDepartmentId();
    });

    if (departments.empty())
    {
        m_selectedDepartmentId = -1;
        return;
    }

    bool selectionFound = false;
    for (const Department* d : departments)
    {
        if (d->getDepartmentId() == m_selectedDepartmentId)
        {
            selectionFound = true;
            break;
        }
    }
    if (!selectionFound)
    {
        m_selectedDepartmentId = departments.front()->getDepartmentId();
    }

    // Insert department buttons before the trailing stretch item
    int insertPos = 0;
    for (const Department* d : departments)
    {
        const int deptId = d->getDepartmentId();
        vector<WaitingAppointmentInfo> urgentList;
        vector<WaitingAppointmentInfo> routineList;
        m_hospital.getUrgentWaitingList(deptId, urgentList);
        m_hospital.getRoutineWaitingList(deptId, routineList);
        const int totalWaiting = static_cast<int>(urgentList.size() + routineList.size());

        QPushButton* button = new QPushButton(
            QStringLiteral("%1 (%2)").arg(QString::fromStdString(d->getName())).arg(totalWaiting),
            m_deptBarContainer
        );
        button->setObjectName(QStringLiteral("deptTabButton"));
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setChecked(deptId == m_selectedDepartmentId);

        m_deptGroup->addButton(button, deptId);
        m_deptBarLayout->insertWidget(insertPos++, button);
    }
}

void TriagePage::refresh()
{
    populateDepartments();
    loadDepartmentWaitingLists();
}

void TriagePage::loadDepartmentWaitingLists()
{
    const int deptId = m_selectedDepartmentId;
    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

    if (deptId <= 0)
    {
        m_summaryLabel->setText(QStringLiteral("No departments available"));
        m_assignButton->setEnabled(false);
        m_nextUpBadge->setText(QString());
        m_nextUpDetails->setText(QStringLiteral("Select or create a department."));
        m_urgentTable->setRowCount(0);
        m_routineTable->setRowCount(0);
        return;
    }

    QString deptName = QStringLiteral("Department #%1").arg(deptId);
    if (Department* dept = m_hospital.findDepartment(deptId))
    {
        deptName = QString::fromStdString(dept->getName());
    }

    vector<WaitingAppointmentInfo> urgentList;
    vector<WaitingAppointmentInfo> routineList;
    m_hospital.getUrgentWaitingList(deptId, urgentList);
    m_hospital.getRoutineWaitingList(deptId, routineList);

    m_summaryLabel->setText(
        QStringLiteral("%1  —  Urgent: %2  |  Routine: %3  |  Total Waiting: %4")
            .arg(deptName)
            .arg(urgentList.size())
            .arg(routineList.size())
            .arg(urgentList.size() + routineList.size())
    );

    // Populate Urgent table
    m_urgentTable->setRowCount(static_cast<int>(urgentList.size()));
    for (int row = 0; row < static_cast<int>(urgentList.size()); ++row)
    {
        const WaitingAppointmentInfo& entry = urgentList[row];
        m_urgentTable->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        m_urgentTable->setItem(row, 1, new QTableWidgetItem(QString::number(entry.appointmentID)));
        m_urgentTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(entry.patientName)));
        m_urgentTable->setItem(row, 3, new QTableWidgetItem(QString::number(entry.triageScore)));
        m_urgentTable->setItem(row, 4, new QTableWidgetItem(QString::number(entry.arrivalOrder)));
        m_urgentTable->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(entry.appointmentDate)));
        m_urgentTable->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(entry.appointmentTime)));
    }

    // Populate Routine table
    m_routineTable->setRowCount(static_cast<int>(routineList.size()));
    for (int row = 0; row < static_cast<int>(routineList.size()); ++row)
    {
        const WaitingAppointmentInfo& entry = routineList[row];
        m_routineTable->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        m_routineTable->setItem(row, 1, new QTableWidgetItem(QString::number(entry.appointmentID)));
        m_routineTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(entry.patientName)));
        m_routineTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(entry.appointmentDate)));
        m_routineTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(entry.appointmentTime)));
    }

    // Next eligible patient banner
    WaitingAppointmentInfo nextInfo{};
    bool hasWaiting = false;
    m_hospital.peekNextWaitingAppointment(deptId, nextInfo, hasWaiting);
    m_assignButton->setEnabled(hasWaiting);

    if (hasWaiting)
    {
        const bool isUrgent = (nextInfo.priority == Priority::Urgent);
        const QString badgeColor = isUrgent
            ? (isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030"))
            : (isDark ? QStringLiteral("#63B3ED") : QStringLiteral("#2B6CB0"));

        m_nextUpBadge->setText(isUrgent ? QStringLiteral("URGENT") : QStringLiteral("ROUTINE"));
        m_nextUpBadge->setStyleSheet(
            QStringLiteral("color: %1; font-size: 12px; font-weight: 700;").arg(badgeColor)
        );
        m_nextUpDetails->setText(
            QStringLiteral("Appointment #%1 — %2  (Score: %3, Scheduled: %4 %5)")
                .arg(nextInfo.appointmentID)
                .arg(QString::fromStdString(nextInfo.patientName))
                .arg(nextInfo.triageScore)
                .arg(QString::fromStdString(nextInfo.appointmentDate))
                .arg(QString::fromStdString(nextInfo.appointmentTime))
        );
    }
    else
    {
        m_nextUpBadge->setText(QString());
        m_nextUpDetails->setText(QStringLiteral("No patients currently waiting in this department."));
    }
}

void TriagePage::onDepartmentSelected(int departmentId)
{
    m_selectedDepartmentId = departmentId;
    loadDepartmentWaitingLists();
}

void TriagePage::onCheckInAppointment()
{
    CheckInAppointmentDialog dialog(m_hospital, this);
    if (dialog.exec() == QDialog::Accepted)
    {
        const int checkedInDept = dialog.checkedInDepartmentId();
        if (checkedInDept > 0)
        {
            m_selectedDepartmentId = checkedInDept;
        }
        refresh();
    }
}

void TriagePage::onAssignNextPatient()
{
    const int deptId = m_selectedDepartmentId;
    if (deptId <= 0)
    {
        return;
    }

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
