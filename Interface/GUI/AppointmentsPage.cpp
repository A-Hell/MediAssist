#include "AppointmentsPage.h"
#include "AppointmentsCalendarWidget.h"
#include "FlowLayout.h"
#include "SearchableComboBox.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QButtonGroup>
#include <QCalendarWidget>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDialog>
#include <QEvent>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QModelIndex>
#include <QMouseEvent>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
QColor appointmentStatusColor(const QString& statusText, bool isDark)
{
    if (statusText == QStringLiteral("Scheduled"))
        return QColor(isDark ? QStringLiteral("#F6C945") : QStringLiteral("#B7791F"));
    if (statusText == QStringLiteral("Waiting"))
        return QColor(isDark ? QStringLiteral("#63B3ED") : QStringLiteral("#2B6CB0"));
    if (statusText == QStringLiteral("Assigned"))
        return QColor(isDark ? QStringLiteral("#4FD1C5") : QStringLiteral("#0F8A8C"));
    if (statusText == QStringLiteral("Completed"))
        return QColor(isDark ? QStringLiteral("#68D391") : QStringLiteral("#2F855A"));
    if (statusText == QStringLiteral("Cancelled"))
        return QColor(isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030"));
    return QColor(isDark ? QStringLiteral("#EDF2F7") : QStringLiteral("#17324D"));
}

QDateEdit* createDatePicker(const QDate& initialDate, bool enforceMinToday, QWidget* parent)
{
    QDateEdit* edit = new QDateEdit(initialDate.isValid() ? initialDate : QDate::currentDate(), parent);
    edit->setCalendarPopup(true);
    edit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    if (enforceMinToday)
    {
        edit->setMinimumDate(QDate::currentDate());
    }
    if (QCalendarWidget* cal = edit->calendarWidget())
    {
        cal->setMinimumSize(320, 250);
        cal->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        cal->setHorizontalHeaderFormat(QCalendarWidget::SingleLetterDayNames);
    }
    return edit;
}

QTimeEdit* createTimePicker(const QTime& initialTime, QWidget* parent)
{
    QTimeEdit* edit = new QTimeEdit(initialTime.isValid() ? initialTime : QTime(9, 0), parent);
    edit->setDisplayFormat(QStringLiteral("hh:mm AP"));
    edit->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    edit->setWrapping(true);
    if (QLineEdit* inner = edit->findChild<QLineEdit*>())
    {
        // Match QDateEdit / QComboBox inner text offset (1px border + 10px left padding)
        inner->setTextMargins(11, 0, 0, 0);
    }
    return edit;
}

bool validateDateTimeNotInPast(QWidget* parent, QDateEdit* dateEdit, QTimeEdit* timeEdit)
{
    const QDate date = dateEdit->date();
    const QTime time = timeEdit->time();
    if (!date.isValid() || !isValidDate(date.toString(QStringLiteral("yyyy-MM-dd")).toStdString()))
    {
        QMessageBox::warning(parent, QStringLiteral("Invalid Date"), QStringLiteral("Please select a valid date."));
        dateEdit->setFocus();
        return false;
    }
    if (!time.isValid() || !isValidTime(time.toString(QStringLiteral("HH:mm")).toStdString()))
    {
        QMessageBox::warning(parent, QStringLiteral("Invalid Time"), QStringLiteral("Please select a valid 24-hour time."));
        timeEdit->setFocus();
        return false;
    }

    const QDateTime selected(date, QTime(time.hour(), time.minute()));
    const QDateTime now(QDate::currentDate(), QTime(QTime::currentTime().hour(), QTime::currentTime().minute()));
    if (selected < now)
    {
        QMessageBox::warning(
            parent,
            QStringLiteral("Invalid Schedule Time"),
            QStringLiteral("Appointments cannot be scheduled in the past. Please choose a current or future date and time.")
        );
        if (date < QDate::currentDate())
            dateEdit->setFocus();
        else
            timeEdit->setFocus();
        return false;
    }
    return true;
}

class BookAppointmentDialog : public QDialog
{
public:
    explicit BookAppointmentDialog(HospitalSystem& hospital, QWidget* parent = nullptr)
        : QDialog(parent)
        , m_hospital(hospital)
    {
        setWindowTitle(QStringLiteral("Book Appointment"));
        setMinimumWidth(480);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(QStringLiteral("Schedule New Appointment"), this);
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        QFormLayout* formLayout = new QFormLayout();
        formLayout->setSpacing(10);
        formLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

        m_patientCombo = new QComboBox(this);
        vector<Patient> patients = m_hospital.getAllPatients();
        std::sort(patients.begin(), patients.end(), [](const Patient& a, const Patient& b) {
            return a.getPatientID() < b.getPatientID();
        });
        for (const Patient& p : patients)
        {
            m_patientCombo->addItem(
                QStringLiteral("%1 — %2").arg(p.getPatientID()).arg(QString::fromStdString(p.getName())),
                p.getPatientID()
            );
        }
        makeSearchableComboBox(m_patientCombo, QStringLiteral("Select or type patient ID / name..."));

        m_departmentCombo = new QComboBox(this);
        vector<Department*> departments = m_hospital.getAllDepartments();
        std::sort(departments.begin(), departments.end(), [](const Department* a, const Department* b) {
            return a->getDepartmentId() < b->getDepartmentId();
        });
        for (const Department* d : departments)
        {
            m_departmentCombo->addItem(
                QStringLiteral("%1 — %2").arg(d->getDepartmentId()).arg(QString::fromStdString(d->getName())),
                d->getDepartmentId()
            );
        }
        makeSearchableComboBox(m_departmentCombo, QStringLiteral("Select or type department..."));

        m_dateEdit = createDatePicker(QDate::currentDate(), true, this);
        m_timeEdit = createTimePicker(QTime(9, 0), this);

        m_symptomsList = new QListWidget(this);
        m_symptomsList->setMinimumHeight(160);
        m_symptomsList->setSelectionMode(QAbstractItemView::NoSelection);
        m_symptomsList->setFocusPolicy(Qt::NoFocus);

        formLayout->addRow(QStringLiteral("Patient:"), m_patientCombo);
        formLayout->addRow(QStringLiteral("Department:"), m_departmentCombo);
        formLayout->addRow(QStringLiteral("Date:"), m_dateEdit);
        formLayout->addRow(QStringLiteral("Time:"), m_timeEdit);
        formLayout->addRow(QStringLiteral("Symptoms:"), m_symptomsList);

        rootLayout->addLayout(formLayout);

        connect(m_departmentCombo, &QComboBox::currentIndexChanged, this, [this](int) {
            populateSymptoms();
        });
        populateSymptoms();

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        buttonLayout->addStretch(1);

        QPushButton* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
        cancelButton->setProperty("variant", QStringLiteral("secondary"));
        cancelButton->setCursor(Qt::PointingHandCursor);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

        QPushButton* saveButton = new QPushButton(QStringLiteral("Book Appointment"), this);
        saveButton->setCursor(Qt::PointingHandCursor);
        saveButton->setDefault(true);
        connect(saveButton, &QPushButton::clicked, this, &BookAppointmentDialog::validateAndAccept);

        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(saveButton);
        rootLayout->addLayout(buttonLayout);
        adjustSize();
    }

    int patientId() const { return m_patientCombo->currentData().toInt(); }
    int departmentId() const { return m_departmentCombo->currentData().toInt(); }
    QString dateText() const { return m_dateEdit->date().toString(QStringLiteral("yyyy-MM-dd")); }
    QString timeText() const { return m_timeEdit->time().toString(QStringLiteral("HH:mm")); }

    vector<Symptom> selectedSymptoms() const
    {
        vector<Symptom> result;
        for (int i = 0; i < m_symptomsList->count(); ++i)
        {
            QListWidgetItem* item = m_symptomsList->item(i);
            if (item->checkState() == Qt::Checked)
            {
                result.push_back(static_cast<Symptom>(item->data(Qt::UserRole).toInt()));
            }
        }
        return result;
    }

private:
    void populateSymptoms()
    {
        m_symptomsList->clear();
        int deptId = departmentId();
        Department* dept = m_hospital.findDepartment(deptId);
        if (!dept)
        {
            QListWidgetItem* promptItem = new QListWidgetItem(
                QStringLiteral("Select a department to view symptoms."),
                m_symptomsList
            );
            promptItem->setFlags(Qt::NoItemFlags);
            return;
        }

        vector<Symptom> available = m_hospital.getAvailableSymptoms(dept->getName());
        if (available.empty())
        {
            QListWidgetItem* emptyItem = new QListWidgetItem(
                QStringLiteral("No symptoms configured for this department."),
                m_symptomsList
            );
            emptyItem->setFlags(Qt::NoItemFlags);
            return;
        }

        for (Symptom sym : available)
        {
            QListWidgetItem* item = new QListWidgetItem(
                QString::fromStdString(m_hospital.symptomToString(sym)),
                m_symptomsList
            );
            item->setData(Qt::UserRole, static_cast<int>(sym));
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(Qt::Unchecked);
        }
    }

    void validateAndAccept()
    {
        if (m_patientCombo->count() == 0)
        {
            QMessageBox::warning(this, QStringLiteral("No Patients"), QStringLiteral("Please register a patient first."));
            return;
        }
        if (resolveSearchableComboIndex(m_patientCombo) < 0)
        {
            QMessageBox::warning(this, QStringLiteral("Invalid Patient"), QStringLiteral("Please select an existing patient from the list."));
            m_patientCombo->setFocus();
            return;
        }
        if (m_departmentCombo->count() == 0)
        {
            QMessageBox::warning(this, QStringLiteral("No Departments"), QStringLiteral("No departments available."));
            return;
        }
        if (resolveSearchableComboIndex(m_departmentCombo) < 0)
        {
            QMessageBox::warning(this, QStringLiteral("Invalid Department"), QStringLiteral("Please select an existing department from the list."));
            m_departmentCombo->setFocus();
            return;
        }
        if (!validateDateTimeNotInPast(this, m_dateEdit, m_timeEdit))
        {
            return;
        }
        if (selectedSymptoms().empty())
        {
            QMessageBox::warning(this, QStringLiteral("Symptoms Required"), QStringLiteral("Please select at least one symptom."));
            return;
        }

        accept();
    }

    HospitalSystem& m_hospital;
    QComboBox* m_patientCombo;
    QComboBox* m_departmentCombo;
    QDateEdit* m_dateEdit;
    QTimeEdit* m_timeEdit;
    QListWidget* m_symptomsList;
};

class EditAppointmentDialog : public QDialog
{
public:
    EditAppointmentDialog(HospitalSystem& hospital, const Appointment& appt, QWidget* parent = nullptr)
        : QDialog(parent)
        , m_originalDate(QDate::fromString(QString::fromStdString(appt.getAppointmentDate()), QStringLiteral("yyyy-MM-dd")))
        , m_originalTime(QTime::fromString(QString::fromStdString(appt.getAppointmentTime()), QStringLiteral("HH:mm")))
    {
        setWindowTitle(QStringLiteral("Edit Appointment #%1").arg(appt.getAppointmentID()));
        setMinimumWidth(460);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(QStringLiteral("Edit Scheduled Appointment #%1").arg(appt.getAppointmentID()), this);
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        QString patientName = QStringLiteral("Patient #%1").arg(appt.getPatientID());
        if (const Patient* p = hospital.findPatient(appt.getPatientID()))
        {
            patientName = QString::fromStdString(p->getName());
        }

        QString deptName = QStringLiteral("Department #%1").arg(appt.getDepartmentID());
        string rawDeptName;
        if (Department* d = hospital.findDepartment(appt.getDepartmentID()))
        {
            rawDeptName = d->getName();
            deptName = QString::fromStdString(rawDeptName);
        }

        QLabel* infoLabel = new QLabel(
            QStringLiteral("Patient: %1  |  Department: %2").arg(patientName, deptName),
            this
        );
        infoLabel->setObjectName(QStringLiteral("cardDescription"));
        rootLayout->addWidget(infoLabel);

        QFormLayout* formLayout = new QFormLayout();
        formLayout->setSpacing(10);
        formLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

        m_dateEdit = createDatePicker(m_originalDate, false, this);
        m_timeEdit = createTimePicker(m_originalTime, this);

        m_symptomsList = new QListWidget(this);
        m_symptomsList->setMinimumHeight(160);
        m_symptomsList->setSelectionMode(QAbstractItemView::NoSelection);
        m_symptomsList->setFocusPolicy(Qt::NoFocus);

        const vector<Symptom>& currentSymptoms = appt.getSymptoms();
        vector<Symptom> available = rawDeptName.empty() ? vector<Symptom>() : hospital.getAvailableSymptoms(rawDeptName);
        for (Symptom sym : available)
        {
            bool isSelected = std::find(currentSymptoms.begin(), currentSymptoms.end(), sym) != currentSymptoms.end();
            QListWidgetItem* item = new QListWidgetItem(
                QString::fromStdString(hospital.symptomToString(sym)),
                m_symptomsList
            );
            item->setData(Qt::UserRole, static_cast<int>(sym));
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(isSelected ? Qt::Checked : Qt::Unchecked);
        }

        formLayout->addRow(QStringLiteral("Date:"), m_dateEdit);
        formLayout->addRow(QStringLiteral("Time:"), m_timeEdit);
        formLayout->addRow(QStringLiteral("Symptoms:"), m_symptomsList);
        rootLayout->addLayout(formLayout);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        buttonLayout->addStretch(1);

        QPushButton* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
        cancelButton->setProperty("variant", QStringLiteral("secondary"));
        cancelButton->setCursor(Qt::PointingHandCursor);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

        QPushButton* saveButton = new QPushButton(QStringLiteral("Save Changes"), this);
        saveButton->setCursor(Qt::PointingHandCursor);
        saveButton->setDefault(true);
        connect(saveButton, &QPushButton::clicked, this, &EditAppointmentDialog::validateAndAccept);

        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(saveButton);
        rootLayout->addLayout(buttonLayout);
        adjustSize();
    }

    QString dateText() const { return m_dateEdit->date().toString(QStringLiteral("yyyy-MM-dd")); }
    QString timeText() const { return m_timeEdit->time().toString(QStringLiteral("HH:mm")); }

    vector<Symptom> selectedSymptoms() const
    {
        vector<Symptom> result;
        for (int i = 0; i < m_symptomsList->count(); ++i)
        {
            QListWidgetItem* item = m_symptomsList->item(i);
            if (item->checkState() == Qt::Checked)
            {
                result.push_back(static_cast<Symptom>(item->data(Qt::UserRole).toInt()));
            }
        }
        return result;
    }

private:
    void validateAndAccept()
    {
        const bool dateOrTimeChanged = (m_dateEdit->date() != m_originalDate) ||
            (QTime(m_timeEdit->time().hour(), m_timeEdit->time().minute()) != QTime(m_originalTime.hour(), m_originalTime.minute()));

        if (dateOrTimeChanged)
        {
            if (!validateDateTimeNotInPast(this, m_dateEdit, m_timeEdit))
            {
                return;
            }
        }
        else if (!isValidDate(dateText().toStdString()) || !isValidTime(timeText().toStdString()))
        {
            QMessageBox::warning(this, QStringLiteral("Invalid Date/Time"), QStringLiteral("Please select a valid date and time."));
            return;
        }

        if (selectedSymptoms().empty())
        {
            QMessageBox::warning(this, QStringLiteral("Symptoms Required"), QStringLiteral("At least one symptom is required."));
            return;
        }

        accept();
    }

    QDate m_originalDate;
    QTime m_originalTime;
    QDateEdit* m_dateEdit;
    QTimeEdit* m_timeEdit;
    QListWidget* m_symptomsList;
};

class AppointmentDetailDialog : public QDialog
{
public:
    AppointmentDetailDialog(HospitalSystem& hospital, const Appointment& appt, QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("Appointment #%1").arg(appt.getAppointmentID()));
        setMinimumSize(540, 420);
        setModal(true);

        const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QHBoxLayout* topLayout = new QHBoxLayout();
        QLabel* heading = new QLabel(QStringLiteral("Appointment #%1").arg(appt.getAppointmentID()), this);
        heading->setObjectName(QStringLiteral("cardTitle"));
        topLayout->addWidget(heading);
        topLayout->addStretch(1);

        const QString statusText = QString::fromStdString(appt.getStatus());
        QLabel* statusLabel = new QLabel(statusText, this);
        statusLabel->setStyleSheet(
            QStringLiteral("color: %1; font-size: 13px; font-weight: 700;")
                .arg(appointmentStatusColor(statusText, isDark).name())
        );
        topLayout->addWidget(statusLabel);
        rootLayout->addLayout(topLayout);

        QString patientName = QStringLiteral("Patient #%1").arg(appt.getPatientID());
        if (const Patient* p = hospital.findPatient(appt.getPatientID()))
        {
            patientName = QStringLiteral("%1 (ID: %2)").arg(QString::fromStdString(p->getName())).arg(p->getPatientID());
        }

        QString deptName = QStringLiteral("Department #%1").arg(appt.getDepartmentID());
        if (Department* d = hospital.findDepartment(appt.getDepartmentID()))
        {
            deptName = QString::fromStdString(d->getName());
        }

        QString docName = QStringLiteral("Unassigned");
        if (appt.hasAssignedDoctor())
        {
            if (Doctor* doc = hospital.findDoctor(appt.getDoctorID()))
            {
                docName = QStringLiteral("%1 (ID: %2)").arg(QString::fromStdString(doc->getName())).arg(doc->getDoctorId());
            }
            else
            {
                docName = QStringLiteral("Doctor #%1").arg(appt.getDoctorID());
            }
        }

        QStringList symptomNames;
        const vector<Symptom>& syms = appt.getSymptoms();
        for (size_t i = 0; i < syms.size(); ++i)
        {
            symptomNames << QString::fromStdString(hospital.symptomToString(syms[i]));
        }

        QFrame* card = new QFrame(this);
        card->setObjectName(QStringLiteral("sectionCard"));
        QVBoxLayout* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(20, 18, 20, 18);
        cardLayout->setSpacing(12);

        QFormLayout* infoLayout = new QFormLayout();
        infoLayout->setSpacing(8);
        infoLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        QLabel* symptomsLabel = new QLabel(
            symptomNames.isEmpty() ? QStringLiteral("None recorded") : symptomNames.join(QStringLiteral(", ")),
            card
        );
        symptomsLabel->setWordWrap(true);

        infoLayout->addRow(QStringLiteral("Patient:"), new QLabel(patientName, card));
        infoLayout->addRow(QStringLiteral("Department:"), new QLabel(deptName, card));
        infoLayout->addRow(QStringLiteral("Doctor:"), new QLabel(docName, card));
        infoLayout->addRow(QStringLiteral("Date & Time:"), new QLabel(
            QStringLiteral("%1 at %2").arg(QString::fromStdString(appt.getAppointmentDate()), QString::fromStdString(appt.getAppointmentTime())),
            card
        ));
        infoLayout->addRow(QStringLiteral("Symptoms:"), symptomsLabel);
        cardLayout->addLayout(infoLayout);

        QFrame* divider = new QFrame(card);
        divider->setObjectName(QStringLiteral("cardDivider"));
        divider->setFrameShape(QFrame::HLine);
        cardLayout->addWidget(divider);

        QLabel* verdictHeading = new QLabel(QStringLiteral("Consultation Verdict"), card);
        verdictHeading->setObjectName(QStringLiteral("cardTitle"));
        cardLayout->addWidget(verdictHeading);

        QTextEdit* verdictBox = new QTextEdit(card);
        verdictBox->setReadOnly(true);
        verdictBox->setPlainText(QString::fromStdString(appt.getVerdict()));
        verdictBox->setMinimumHeight(110);
        cardLayout->addWidget(verdictBox, 1);

        rootLayout->addWidget(card, 1);

        QHBoxLayout* closeLayout = new QHBoxLayout();
        closeLayout->addStretch(1);
        QPushButton* closeButton = new QPushButton(QStringLiteral("Close"), this);
        closeButton->setProperty("variant", QStringLiteral("secondary"));
        closeButton->setCursor(Qt::PointingHandCursor);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
        closeLayout->addWidget(closeButton);
        rootLayout->addLayout(closeLayout);
    }
};
} // namespace

AppointmentsPage::AppointmentsPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_viewModeGroup(nullptr)
    , m_viewStack(nullptr)
    , m_calendarWidget(nullptr)
    , m_searchInput(nullptr)
    , m_statusFilter(nullptr)
    , m_countLabel(nullptr)
    , m_table(nullptr)
    , m_bookButton(nullptr)
    , m_editButton(nullptr)
    , m_checkInButton(nullptr)
    , m_detailsButton(nullptr)
    , m_cancelButton(nullptr)
{
    setupUi();
    refresh();
}

void AppointmentsPage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    QFrame* toolbarCard = new QFrame(this);
    toolbarCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* toolbarOuter = new QVBoxLayout(toolbarCard);
    toolbarOuter->setContentsMargins(20, 14, 20, 14);
    toolbarOuter->setSpacing(10);

    // Row 1: List | Calendar toggle + Book Appointment
    QHBoxLayout* topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    m_viewModeGroup = new QButtonGroup(this);
    m_viewModeGroup->setExclusive(true);

    QPushButton* listTab = new QPushButton(QStringLiteral("List"), toolbarCard);
    listTab->setObjectName(QStringLiteral("deptTabButton"));
    listTab->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    listTab->setCheckable(true);
    listTab->setChecked(true);
    listTab->setCursor(Qt::PointingHandCursor);
    m_viewModeGroup->addButton(listTab, 0);
    topRow->addWidget(listTab);

    QPushButton* calTab = new QPushButton(QStringLiteral("Calendar"), toolbarCard);
    calTab->setObjectName(QStringLiteral("deptTabButton"));
    calTab->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    calTab->setCheckable(true);
    calTab->setCursor(Qt::PointingHandCursor);
    m_viewModeGroup->addButton(calTab, 1);
    topRow->addWidget(calTab);

    connect(m_viewModeGroup, &QButtonGroup::idClicked, this, &AppointmentsPage::onViewModeChanged);

    topRow->addStretch(1);

    m_bookButton = new QPushButton(QStringLiteral("Book Appointment"), toolbarCard);
    m_bookButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_bookButton->setCursor(Qt::PointingHandCursor);
    connect(m_bookButton, &QPushButton::clicked, this, &AppointmentsPage::onBookAppointment);
    topRow->addWidget(m_bookButton);

    toolbarOuter->addLayout(topRow);

    // Row 2: List search, filter, and count
    QHBoxLayout* toolbarLayout = new QHBoxLayout();
    toolbarLayout->setSpacing(10);

    m_searchInput = new QLineEdit(toolbarCard);
    m_searchInput->setPlaceholderText(QStringLiteral("Search by Appt ID, patient, or department..."));
    m_searchInput->setMinimumWidth(240);
    m_searchInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_searchInput, &QLineEdit::textChanged, this, &AppointmentsPage::onFilterChanged);
    toolbarLayout->addWidget(m_searchInput, 1);

    m_statusFilter = new QComboBox(toolbarCard);
    m_statusFilter->addItems({
        QStringLiteral("All Statuses"),
        QStringLiteral("Scheduled"),
        QStringLiteral("Waiting"),
        QStringLiteral("Assigned"),
        QStringLiteral("Completed"),
        QStringLiteral("Cancelled")
    });
    m_statusFilter->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_statusFilter->setMinimumWidth(140);
    m_statusFilter->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    connect(m_statusFilter, &QComboBox::currentIndexChanged, this, &AppointmentsPage::onFilterChanged);
    toolbarLayout->addWidget(m_statusFilter);

    m_countLabel = new QLabel(toolbarCard);
    m_countLabel->setObjectName(QStringLiteral("cardDescription"));
    m_countLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_countLabel);

    toolbarOuter->addLayout(toolbarLayout);

    // Row 3: Row actions (wraps cleanly at narrow widths; hidden in Calendar view)
    FlowWidget* actionsFlow = new FlowWidget(toolbarCard, 10, 8);

    m_editButton = new QPushButton(QStringLiteral("Edit"), actionsFlow);
    m_editButton->setProperty("variant", QStringLiteral("secondary"));
    m_editButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_editButton->setCursor(Qt::PointingHandCursor);
    m_editButton->setEnabled(false);
    connect(m_editButton, &QPushButton::clicked, this, &AppointmentsPage::onEditAppointment);
    actionsFlow->flowLayout()->addWidget(m_editButton);

    m_checkInButton = new QPushButton(QStringLiteral("Check In"), actionsFlow);
    m_checkInButton->setProperty("variant", QStringLiteral("secondary"));
    m_checkInButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_checkInButton->setCursor(Qt::PointingHandCursor);
    m_checkInButton->setEnabled(false);
    connect(m_checkInButton, &QPushButton::clicked, this, &AppointmentsPage::onCheckInAppointment);
    actionsFlow->flowLayout()->addWidget(m_checkInButton);

    m_detailsButton = new QPushButton(QStringLiteral("Details"), actionsFlow);
    m_detailsButton->setProperty("variant", QStringLiteral("secondary"));
    m_detailsButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_detailsButton->setCursor(Qt::PointingHandCursor);
    m_detailsButton->setEnabled(false);
    connect(m_detailsButton, &QPushButton::clicked, this, &AppointmentsPage::onViewDetails);
    actionsFlow->flowLayout()->addWidget(m_detailsButton);

    m_cancelButton = new QPushButton(QStringLiteral("Cancel"), actionsFlow);
    m_cancelButton->setProperty("variant", QStringLiteral("destructive"));
    m_cancelButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_cancelButton->setCursor(Qt::PointingHandCursor);
    m_cancelButton->setEnabled(false);
    connect(m_cancelButton, &QPushButton::clicked, this, &AppointmentsPage::onCancelAppointment);
    actionsFlow->flowLayout()->addWidget(m_cancelButton);

    toolbarOuter->addWidget(actionsFlow);
    rootLayout->addWidget(toolbarCard);

    QFrame* tableCard = new QFrame(this);
    tableCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(20, 18, 20, 18);
    tableLayout->setSpacing(12);

    m_table = new QTableWidget(0, 8, tableCard);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Patient"),
        QStringLiteral("Department"),
        QStringLiteral("Doctor"),
        QStringLiteral("Date"),
        QStringLiteral("Time"),
        QStringLiteral("Symptoms"),
        QStringLiteral("Status")
    });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(true);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setTextElideMode(Qt::ElideRight);
    m_table->setWordWrap(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->viewport()->installEventFilter(this);

    QHeaderView* header = m_table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    header->setSectionResizeMode(4, QHeaderView::Fixed);
    header->setSectionResizeMode(5, QHeaderView::Fixed);
    header->setSectionResizeMode(6, QHeaderView::Fixed);
    header->setSectionResizeMode(7, QHeaderView::Fixed);

    m_table->setColumnWidth(0, 58);
    m_table->setColumnWidth(4, 100);
    m_table->setColumnWidth(5, 68);
    m_table->setColumnWidth(6, 180);
    m_table->setColumnWidth(7, 98);

    connect(m_table, &QTableWidget::itemSelectionChanged, this, &AppointmentsPage::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onViewDetails(); });

    tableLayout->addWidget(m_table);

    QFrame* calendarCard = new QFrame(this);
    calendarCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* calendarLayout = new QVBoxLayout(calendarCard);
    calendarLayout->setContentsMargins(20, 16, 20, 16);

    m_calendarWidget = new AppointmentsCalendarWidget(m_hospital, calendarCard);
    connect(m_calendarWidget, &AppointmentsCalendarWidget::appointmentClicked, this, &AppointmentsPage::openAppointmentDetails);
    calendarLayout->addWidget(m_calendarWidget, 1);

    m_viewStack = new QStackedWidget(this);
    m_viewStack->addWidget(tableCard);
    m_viewStack->addWidget(calendarCard);
    rootLayout->addWidget(m_viewStack, 1);
}

bool AppointmentsPage::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_table->viewport() && event->type() == QEvent::MouseButtonPress)
    {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        if (!m_table->indexAt(mouseEvent->pos()).isValid())
        {
            m_table->clearSelection();
            m_table->setCurrentIndex(QModelIndex());
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

void AppointmentsPage::refresh()
{
    const int previousId = selectedAppointmentId();
    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

    vector<Appointment> appointments = m_hospital.getAllAppointments();
    std::sort(appointments.begin(), appointments.end(), [](const Appointment& a, const Appointment& b) {
        return a.getAppointmentID() < b.getAppointmentID();
    });

    m_table->setRowCount(static_cast<int>(appointments.size()));

    int rowToSelect = -1;
    for (int row = 0; row < static_cast<int>(appointments.size()); ++row)
    {
        const Appointment& appt = appointments[row];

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

        QStringList symptomNames;
        const vector<Symptom>& syms = appt.getSymptoms();
        for (size_t i = 0; i < syms.size(); ++i)
        {
            symptomNames << QString::fromStdString(m_hospital.symptomToString(syms[i]));
        }

        const QString statusText = QString::fromStdString(appt.getStatus());

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(appt.getAppointmentID()));
        idItem->setData(Qt::UserRole, appt.getAppointmentID());

        QTableWidgetItem* statusItem = new QTableWidgetItem(statusText);
        QFont statusFont = statusItem->font();
        statusFont.setBold(true);
        statusItem->setFont(statusFont);
        statusItem->setForeground(appointmentStatusColor(statusText, isDark));

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, new QTableWidgetItem(patientName));
        m_table->setItem(row, 2, new QTableWidgetItem(deptName));
        m_table->setItem(row, 3, new QTableWidgetItem(docName));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(appt.getAppointmentDate())));
        m_table->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(appt.getAppointmentTime())));
        m_table->setItem(row, 6, new QTableWidgetItem(symptomNames.join(QStringLiteral(", "))));
        m_table->setItem(row, 7, statusItem);

        if (appt.getAppointmentID() == previousId)
        {
            rowToSelect = row;
        }
    }

    if (rowToSelect >= 0)
    {
        m_table->selectRow(rowToSelect);
    }
    else
    {
        m_table->clearSelection();
    }

    applyFilter();
    onSelectionChanged();

    if (m_calendarWidget)
    {
        m_calendarWidget->refresh();
    }
}

void AppointmentsPage::onViewModeChanged(int mode)
{
    if (m_viewStack)
    {
        m_viewStack->setCurrentIndex(mode);
    }

    const bool isList = (mode == 0);
    m_searchInput->setVisible(isList);
    m_statusFilter->setVisible(isList);
    m_countLabel->setVisible(isList);
    m_editButton->setVisible(isList);
    m_checkInButton->setVisible(isList);
    m_detailsButton->setVisible(isList);
    m_cancelButton->setVisible(isList);
    if (QWidget* actionsContainer = m_editButton->parentWidget())
    {
        actionsContainer->setVisible(isList);
    }

    if (!isList && m_calendarWidget)
    {
        m_calendarWidget->refresh();
    }
}

void AppointmentsPage::applyFilter()
{
    const QString query = m_searchInput->text().trimmed().toLower();
    const QString statusChoice = m_statusFilter->currentText();
    const bool filterByStatus = (m_statusFilter->currentIndex() > 0);

    const int totalRows = m_table->rowCount();
    int visibleRows = 0;

    for (int row = 0; row < totalRows; ++row)
    {
        const QString idText = m_table->item(row, 0)->text().toLower();
        const QString patientText = m_table->item(row, 1)->text().toLower();
        const QString deptText = m_table->item(row, 2)->text().toLower();
        const QString statusText = m_table->item(row, 7)->text();

        const bool matchesQuery = query.isEmpty() || idText.contains(query) || patientText.contains(query) || deptText.contains(query);
        const bool matchesStatus = !filterByStatus || (statusText == statusChoice);
        const bool match = matchesQuery && matchesStatus;

        m_table->setRowHidden(row, !match);
        if (match)
        {
            visibleRows++;
        }
        else if (m_table->item(row, 0) && m_table->item(row, 0)->isSelected())
        {
            m_table->clearSelection();
        }
    }

    m_countLabel->setText(QStringLiteral("%1 of %2 appointments").arg(visibleRows).arg(totalRows));
}

int AppointmentsPage::selectedAppointmentId() const
{
    const QList<QTableWidgetItem*> selected = m_table->selectedItems();
    if (selected.isEmpty())
    {
        return -1;
    }

    int row = selected.first()->row();
    QTableWidgetItem* idItem = m_table->item(row, 0);
    return idItem ? idItem->data(Qt::UserRole).toInt() : -1;
}

QString AppointmentsPage::selectedAppointmentStatus() const
{
    const QList<QTableWidgetItem*> selected = m_table->selectedItems();
    if (selected.isEmpty())
    {
        return QString();
    }

    int row = selected.first()->row();
    QTableWidgetItem* statusItem = m_table->item(row, 7);
    return statusItem ? statusItem->text() : QString();
}

void AppointmentsPage::onFilterChanged()
{
    applyFilter();
}

void AppointmentsPage::onSelectionChanged()
{
    const bool hasSelection = (selectedAppointmentId() > 0);
    const QString status = selectedAppointmentStatus();
    const bool isScheduled = (status == QStringLiteral("Scheduled"));
    const bool isCancellable = isScheduled ||
                               (status == QStringLiteral("Waiting")) ||
                               (status == QStringLiteral("Assigned"));

    m_editButton->setEnabled(hasSelection && isScheduled);
    m_checkInButton->setEnabled(hasSelection && isScheduled);
    m_detailsButton->setEnabled(hasSelection);
    m_cancelButton->setEnabled(hasSelection && isCancellable);
}

void AppointmentsPage::onBookAppointment()
{
    if (m_hospital.getAllPatients().empty())
    {
        QMessageBox::information(this, QStringLiteral("No Patients"), QStringLiteral("Please register a patient before booking an appointment."));
        return;
    }
    if (m_hospital.getAllDepartments().empty())
    {
        QMessageBox::information(this, QStringLiteral("No Departments"), QStringLiteral("Please create a department before booking an appointment."));
        return;
    }

    BookAppointmentDialog dialog(m_hospital, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    int newId = m_hospital.createAppointment(
        dialog.patientId(),
        dialog.departmentId(),
        dialog.selectedSymptoms(),
        dialog.dateText().toStdString(),
        dialog.timeText().toStdString()
    );

    if (newId <= 0)
    {
        QMessageBox::warning(this, QStringLiteral("Booking Failed"), QStringLiteral("Could not create appointment. Verify all fields."));
        return;
    }

    refresh();

    for (int row = 0; row < m_table->rowCount(); ++row)
    {
        if (m_table->item(row, 0)->data(Qt::UserRole).toInt() == newId)
        {
            m_table->selectRow(row);
            break;
        }
    }
}

void AppointmentsPage::onEditAppointment()
{
    int apptId = selectedAppointmentId();
    if (apptId <= 0)
    {
        return;
    }

    const Appointment* appt = m_hospital.findAppointment(apptId);
    if (!appt || appt->getStatus() != "Scheduled")
    {
        QMessageBox::warning(this, QStringLiteral("Edit Unavailable"), QStringLiteral("Only Scheduled appointments can be edited."));
        refresh();
        return;
    }

    EditAppointmentDialog dialog(m_hospital, *appt, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    bool ok = true;
    if (!m_hospital.updateAppointmentDate(apptId, dialog.dateText().toStdString())) ok = false;
    if (!m_hospital.updateAppointmentTime(apptId, dialog.timeText().toStdString())) ok = false;

    const vector<Symptom> oldSymptoms = appt->getSymptoms();
    const vector<Symptom> newSymptoms = dialog.selectedSymptoms();

    // Add newly checked symptoms before removing unchecked ones so >= 1 symptom invariant holds
    for (Symptom sym : newSymptoms)
    {
        if (std::find(oldSymptoms.begin(), oldSymptoms.end(), sym) == oldSymptoms.end())
        {
            if (!m_hospital.addSymptomToAppointment(apptId, sym)) ok = false;
        }
    }
    for (Symptom sym : oldSymptoms)
    {
        if (std::find(newSymptoms.begin(), newSymptoms.end(), sym) == newSymptoms.end())
        {
            if (!m_hospital.removeSymptomFromAppointment(apptId, sym)) ok = false;
        }
    }

    if (!ok)
    {
        QMessageBox::warning(this, QStringLiteral("Update Warning"), QStringLiteral("Some appointment changes could not be applied."));
    }

    refresh();
}

void AppointmentsPage::onCheckInAppointment()
{
    int apptId = selectedAppointmentId();
    if (apptId <= 0)
    {
        return;
    }

    CheckInResult result{};
    if (!m_hospital.checkInAppointment(apptId, result))
    {
        QMessageBox::warning(
            this,
            QStringLiteral("Check-In Failed"),
            QString::fromStdString(result.message.empty() ? string("Could not check in appointment.") : result.message)
        );
        refresh();
        return;
    }

    QString priorityName = (result.priority == Priority::Urgent)
        ? QStringLiteral("Urgent (MaxHeap)")
        : QStringLiteral("Routine (FIFO Queue)");

    QMessageBox::information(
        this,
        QStringLiteral("Check-In Complete"),
        QStringLiteral("Appointment #%1 checked into %2.\nPriority: %3 (Score: %4)")
            .arg(result.appointmentID)
            .arg(QString::fromStdString(result.departmentName))
            .arg(priorityName)
            .arg(result.triageScore)
    );

    refresh();
}

void AppointmentsPage::onViewDetails()
{
    openAppointmentDetails(selectedAppointmentId());
}

void AppointmentsPage::openAppointmentDetails(int appointmentId)
{
    if (appointmentId <= 0)
    {
        return;
    }

    const Appointment* appt = m_hospital.findAppointment(appointmentId);
    if (!appt)
    {
        refresh();
        return;
    }

    AppointmentDetailDialog dialog(m_hospital, *appt, this);
    dialog.exec();
}

void AppointmentsPage::onCancelAppointment()
{
    int apptId = selectedAppointmentId();
    if (apptId <= 0)
    {
        return;
    }

    QMessageBox::StandardButton confirm = QMessageBox::question(
        this,
        QStringLiteral("Confirm Cancellation"),
        QStringLiteral("Cancel appointment #%1? This cannot be undone.").arg(apptId),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (confirm != QMessageBox::Yes)
    {
        return;
    }

    if (!m_hospital.cancelAppointment(apptId))
    {
        QMessageBox::warning(
            this,
            QStringLiteral("Cancellation Failed"),
            QStringLiteral("Could not cancel appointment #%1.").arg(apptId)
        );
        return;
    }

    refresh();
}

