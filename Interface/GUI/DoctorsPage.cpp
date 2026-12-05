#include "DoctorsPage.h"
#include "FlowLayout.h"
#include "SearchableComboBox.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QModelIndex>
#include <QMouseEvent>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
class DoctorFormDialog : public QDialog
{
public:
    DoctorFormDialog(HospitalSystem& hospital, const Doctor* existing, bool hasActiveAssigned, QWidget* parent = nullptr)
        : QDialog(parent)
        , m_hasActiveAssigned(hasActiveAssigned)
    {
        setWindowTitle(existing ? QStringLiteral("Edit Doctor") : QStringLiteral("Register Doctor"));
        setMinimumWidth(460);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(
            existing ? QStringLiteral("Update Doctor Profile") : QStringLiteral("New Doctor Registration"),
            this
        );
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        QFormLayout* formLayout = new QFormLayout();
        formLayout->setSpacing(10);
        formLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

        m_nameEdit = new QLineEdit(this);
        m_nameEdit->setPlaceholderText(QStringLiteral("e.g. Dr. Ayesha Khan"));

        m_departmentCombo = new QComboBox(this);
        vector<Department*> departments = hospital.getAllDepartments();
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

        m_specializationEdit = new QLineEdit(this);
        m_specializationEdit->setPlaceholderText(QStringLiteral("e.g. Cardiologist"));

        m_phoneEdit = new QLineEdit(this);
        m_phoneEdit->setPlaceholderText(QStringLiteral("e.g. 0300-1234567"));

        m_availabilityCombo = new QComboBox(this);
        m_availabilityCombo->addItem(QStringLiteral("Available"), true);
        m_availabilityCombo->addItem(QStringLiteral("Unavailable"), false);

        if (existing)
        {
            m_nameEdit->setText(QString::fromStdString(existing->getName()));
            m_specializationEdit->setText(QString::fromStdString(existing->getSpecialization()));
            m_phoneEdit->setText(QString::fromStdString(existing->getPhone()));

            const int deptIndex = m_departmentCombo->findData(existing->getDepartmentId());
            if (deptIndex >= 0)
            {
                m_departmentCombo->setCurrentIndex(deptIndex);
            }

            m_availabilityCombo->setCurrentIndex(existing->isAvailable() ? 0 : 1);
            if (m_hasActiveAssigned)
            {
                m_availabilityCombo->setEnabled(false);
            }
        }

        formLayout->addRow(QStringLiteral("Name:"), m_nameEdit);
        formLayout->addRow(QStringLiteral("Department:"), m_departmentCombo);
        formLayout->addRow(QStringLiteral("Specialization:"), m_specializationEdit);
        formLayout->addRow(QStringLiteral("Phone:"), m_phoneEdit);
        formLayout->addRow(QStringLiteral("Availability:"), m_availabilityCombo);

        rootLayout->addLayout(formLayout);

        if (m_hasActiveAssigned)
        {
            QLabel* noteLabel = new QLabel(
                QStringLiteral("Availability is locked to Unavailable while the doctor has an active Assigned consultation."),
                this
            );
            noteLabel->setObjectName(QStringLiteral("cardNote"));
            noteLabel->setWordWrap(true);
            rootLayout->addWidget(noteLabel);
        }

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        buttonLayout->addStretch(1);

        QPushButton* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
        cancelButton->setProperty("variant", QStringLiteral("secondary"));
        cancelButton->setCursor(Qt::PointingHandCursor);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

        QPushButton* saveButton = new QPushButton(
            existing ? QStringLiteral("Save Changes") : QStringLiteral("Register"),
            this
        );
        saveButton->setCursor(Qt::PointingHandCursor);
        saveButton->setDefault(true);
        connect(saveButton, &QPushButton::clicked, this, &DoctorFormDialog::validateAndAccept);

        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(saveButton);
        rootLayout->addLayout(buttonLayout);
        adjustSize();
    }

    QString nameValue() const { return m_nameEdit->text().trimmed(); }
    int departmentIdValue() const { return m_departmentCombo->currentData().toInt(); }
    QString specializationValue() const { return m_specializationEdit->text().trimmed(); }
    QString phoneValue() const { return m_phoneEdit->text().trimmed(); }
    bool availabilityValue() const { return m_availabilityCombo->currentData().toBool(); }

private:
    void validateAndAccept()
    {
        if (nameValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Doctor name cannot be empty."));
            m_nameEdit->setFocus();
            return;
        }
        if (m_departmentCombo->count() == 0)
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Please create a department first."));
            return;
        }
        if (resolveSearchableComboIndex(m_departmentCombo) < 0)
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Please select an existing department from the list."));
            m_departmentCombo->setFocus();
            return;
        }
        if (specializationValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Specialization cannot be empty."));
            m_specializationEdit->setFocus();
            return;
        }
        if (phoneValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Phone number cannot be empty."));
            m_phoneEdit->setFocus();
            return;
        }

        accept();
    }

    bool m_hasActiveAssigned;
    QLineEdit* m_nameEdit;
    QComboBox* m_departmentCombo;
    QLineEdit* m_specializationEdit;
    QLineEdit* m_phoneEdit;
    QComboBox* m_availabilityCombo;
};

class DoctorConsultationsDialog : public QDialog
{
public:
    DoctorConsultationsDialog(HospitalSystem& hospital, const Doctor& doctor, QWidget* parent = nullptr)
        : QDialog(parent)
        , m_hospital(hospital)
        , m_doctorId(doctor.getDoctorId())
        , m_changed(false)
    {
        setWindowTitle(QStringLiteral("Consultations — %1").arg(QString::fromStdString(doctor.getName())));
        setMinimumSize(780, 520);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(
            QStringLiteral("%1 (ID: %2) — Active Consultations")
                .arg(QString::fromStdString(doctor.getName()))
                .arg(m_doctorId),
            this
        );
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        m_table = new QTableWidget(0, 6, this);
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

        rootLayout->addWidget(m_table, 1);

        QFrame* verdictCard = new QFrame(this);
        verdictCard->setObjectName(QStringLiteral("sectionCard"));
        QVBoxLayout* verdictLayout = new QVBoxLayout(verdictCard);
        verdictLayout->setContentsMargins(18, 16, 18, 16);
        verdictLayout->setSpacing(10);

        QLabel* verdictTitle = new QLabel(QStringLiteral("Complete Selected Consultation"), verdictCard);
        verdictTitle->setObjectName(QStringLiteral("cardTitle"));
        verdictLayout->addWidget(verdictTitle);

        m_verdictEdit = new QTextEdit(verdictCard);
        m_verdictEdit->setPlaceholderText(QStringLiteral("Enter diagnosis, prescription, or consultation verdict..."));
        m_verdictEdit->setMaximumHeight(110);
        verdictLayout->addWidget(m_verdictEdit);

        QHBoxLayout* actionLayout = new QHBoxLayout();
        actionLayout->addStretch(1);

        m_completeButton = new QPushButton(QStringLiteral("Complete Consultation"), verdictCard);
        m_completeButton->setCursor(Qt::PointingHandCursor);
        m_completeButton->setEnabled(false);
        actionLayout->addWidget(m_completeButton);
        verdictLayout->addLayout(actionLayout);

        rootLayout->addWidget(verdictCard);

        QHBoxLayout* closeLayout = new QHBoxLayout();
        closeLayout->addStretch(1);
        QPushButton* closeButton = new QPushButton(QStringLiteral("Close"), this);
        closeButton->setProperty("variant", QStringLiteral("secondary"));
        closeButton->setCursor(Qt::PointingHandCursor);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
        closeLayout->addWidget(closeButton);
        rootLayout->addLayout(closeLayout);

        connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
            const bool hasRow = !m_table->selectedItems().isEmpty();
            m_completeButton->setEnabled(hasRow);
        });

        connect(m_completeButton, &QPushButton::clicked, this, &DoctorConsultationsDialog::onCompleteSelected);

        reloadAssigned();
    }

    bool hasChanges() const { return m_changed; }

private:
    void reloadAssigned()
    {
        vector<AssignedAppointmentInfo> assigned;
        m_hospital.getAssignedAppointmentsForDoctor(m_doctorId, assigned);

        m_table->setRowCount(static_cast<int>(assigned.size()));
        for (int row = 0; row < static_cast<int>(assigned.size()); ++row)
        {
            const AssignedAppointmentInfo& info = assigned[row];
            const Appointment& appt = info.appointment;

            QStringList symptomNames;
            const vector<Symptom>& syms = appt.getSymptoms();
            for (Symptom s : syms)
            {
                symptomNames << QString::fromStdString(m_hospital.symptomToString(s));
            }

            QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(appt.getAppointmentID()));
            idItem->setData(Qt::UserRole, appt.getAppointmentID());

            m_table->setItem(row, 0, idItem);
            m_table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(info.patientName)));
            m_table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(info.departmentName)));
            m_table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(appt.getAppointmentDate())));
            m_table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(appt.getAppointmentTime())));
            m_table->setItem(row, 5, new QTableWidgetItem(symptomNames.join(QStringLiteral(", "))));
        }

        if (!assigned.empty())
        {
            m_table->selectRow(0);
        }
        else
        {
            m_table->clearSelection();
            m_completeButton->setEnabled(false);
        }
    }

    void onCompleteSelected()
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
        const QString verdict = m_verdictEdit->toPlainText().trimmed();

        if (!Appointment::isValidVerdict(verdict.toStdString()))
        {
            QMessageBox::warning(
                this,
                QStringLiteral("Invalid Verdict"),
                QStringLiteral("Consultation verdict cannot be empty or 'No Verdict'.")
            );
            m_verdictEdit->setFocus();
            return;
        }

        ConsultationResult result{};
        if (!m_hospital.completeConsultation(m_doctorId, apptId, verdict.toStdString(), result))
        {
            QMessageBox::warning(
                this,
                QStringLiteral("Completion Failed"),
                QString::fromStdString(result.message.empty() ? string("Could not complete consultation.") : result.message)
            );
            return;
        }

        m_changed = true;
        m_verdictEdit->clear();
        QMessageBox::information(
            this,
            QStringLiteral("Consultation Completed"),
            QString::fromStdString(result.message)
        );
        reloadAssigned();
    }

    HospitalSystem& m_hospital;
    int m_doctorId;
    bool m_changed;
    QTableWidget* m_table;
    QTextEdit* m_verdictEdit;
    QPushButton* m_completeButton;
};
} // namespace

DoctorsPage::DoctorsPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_searchInput(nullptr)
    , m_departmentFilter(nullptr)
    , m_availabilityFilter(nullptr)
    , m_countLabel(nullptr)
    , m_table(nullptr)
    , m_registerButton(nullptr)
    , m_editButton(nullptr)
    , m_consultationsButton(nullptr)
    , m_removeButton(nullptr)
{
    setupUi();
    refresh();
}

void DoctorsPage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    QFrame* toolbarCard = new QFrame(this);
    toolbarCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* toolbarOuter = new QVBoxLayout(toolbarCard);
    toolbarOuter->setContentsMargins(20, 14, 20, 14);
    toolbarOuter->setSpacing(10);

    QHBoxLayout* filterRow = new QHBoxLayout();
    filterRow->setSpacing(10);

    m_searchInput = new QLineEdit(toolbarCard);
    m_searchInput->setPlaceholderText(QStringLiteral("Search by Doctor ID, name, or specialization..."));
    m_searchInput->setMinimumWidth(295);
    m_searchInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_searchInput, &QLineEdit::textChanged, this, &DoctorsPage::onFilterChanged);
    filterRow->addWidget(m_searchInput, 1);

    m_countLabel = new QLabel(toolbarCard);
    m_countLabel->setObjectName(QStringLiteral("cardDescription"));
    m_countLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    filterRow->addWidget(m_countLabel);

    toolbarOuter->addLayout(filterRow);

    FlowWidget* actionsFlow = new FlowWidget(toolbarCard, 10, 8);

    m_departmentFilter = new QComboBox(actionsFlow);
    m_departmentFilter->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_departmentFilter->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    connect(m_departmentFilter, &QComboBox::currentIndexChanged, this, &DoctorsPage::onFilterChanged);
    actionsFlow->flowLayout()->addWidget(m_departmentFilter);

    m_availabilityFilter = new QComboBox(actionsFlow);
    m_availabilityFilter->addItems({
        QStringLiteral("All Availability"),
        QStringLiteral("Available"),
        QStringLiteral("Unavailable")
    });
    m_availabilityFilter->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_availabilityFilter->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    connect(m_availabilityFilter, &QComboBox::currentIndexChanged, this, &DoctorsPage::onFilterChanged);
    actionsFlow->flowLayout()->addWidget(m_availabilityFilter);

    m_registerButton = new QPushButton(QStringLiteral("Register Doctor"), actionsFlow);
    m_registerButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_registerButton->setCursor(Qt::PointingHandCursor);
    connect(m_registerButton, &QPushButton::clicked, this, &DoctorsPage::onRegisterDoctor);
    actionsFlow->flowLayout()->addWidget(m_registerButton);

    m_editButton = new QPushButton(QStringLiteral("Edit"), actionsFlow);
    m_editButton->setProperty("variant", QStringLiteral("secondary"));
    m_editButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_editButton->setCursor(Qt::PointingHandCursor);
    m_editButton->setEnabled(false);
    connect(m_editButton, &QPushButton::clicked, this, &DoctorsPage::onEditDoctor);
    actionsFlow->flowLayout()->addWidget(m_editButton);

    m_consultationsButton = new QPushButton(QStringLiteral("Consultations"), actionsFlow);
    m_consultationsButton->setProperty("variant", QStringLiteral("secondary"));
    m_consultationsButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_consultationsButton->setCursor(Qt::PointingHandCursor);
    m_consultationsButton->setEnabled(false);
    connect(m_consultationsButton, &QPushButton::clicked, this, &DoctorsPage::onManageConsultations);
    actionsFlow->flowLayout()->addWidget(m_consultationsButton);

    m_removeButton = new QPushButton(QStringLiteral("Remove"), actionsFlow);
    m_removeButton->setProperty("variant", QStringLiteral("destructive"));
    m_removeButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_removeButton->setCursor(Qt::PointingHandCursor);
    m_removeButton->setEnabled(false);
    connect(m_removeButton, &QPushButton::clicked, this, &DoctorsPage::onRemoveDoctor);
    actionsFlow->flowLayout()->addWidget(m_removeButton);

    toolbarOuter->addWidget(actionsFlow);

    rootLayout->addWidget(toolbarCard);

    QFrame* tableCard = new QFrame(this);
    tableCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(20, 18, 20, 18);
    tableLayout->setSpacing(12);

    m_table = new QTableWidget(0, 7, tableCard);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Name"),
        QStringLiteral("Department"),
        QStringLiteral("Specialization"),
        QStringLiteral("Phone"),
        QStringLiteral("Availability"),
        QStringLiteral("Assigned")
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

    m_table->setColumnWidth(0, 58);
    m_table->setColumnWidth(4, 130);
    m_table->setColumnWidth(5, 110);
    m_table->setColumnWidth(6, 82);

    connect(m_table, &QTableWidget::itemSelectionChanged, this, &DoctorsPage::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onManageConsultations(); });

    tableLayout->addWidget(m_table);
    rootLayout->addWidget(tableCard, 1);
}

bool DoctorsPage::eventFilter(QObject* watched, QEvent* event)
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

void DoctorsPage::populateDepartmentFilter()
{
    const int previousDeptId = m_departmentFilter->currentData().toInt();
    m_departmentFilter->blockSignals(true);
    m_departmentFilter->clear();
    m_departmentFilter->addItem(QStringLiteral("All Departments"), 0);

    vector<Department*> departments = m_hospital.getAllDepartments();
    std::sort(departments.begin(), departments.end(), [](const Department* a, const Department* b) {
        return a->getDepartmentId() < b->getDepartmentId();
    });

    for (const Department* d : departments)
    {
        m_departmentFilter->addItem(QString::fromStdString(d->getName()), d->getDepartmentId());
    }

    const int restoreIdx = m_departmentFilter->findData(previousDeptId);
    m_departmentFilter->setCurrentIndex(restoreIdx >= 0 ? restoreIdx : 0);
    m_departmentFilter->blockSignals(false);
}

void DoctorsPage::refresh()
{
    const int previousId = selectedDoctorId();
    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

    populateDepartmentFilter();

    vector<Doctor> doctors = m_hospital.getAllDoctors();
    std::sort(doctors.begin(), doctors.end(), [](const Doctor& a, const Doctor& b) {
        return a.getDoctorId() < b.getDoctorId();
    });

    m_table->setRowCount(static_cast<int>(doctors.size()));

    int rowToSelect = -1;
    for (int row = 0; row < static_cast<int>(doctors.size()); ++row)
    {
        const Doctor& doc = doctors[row];

        QString deptName = QStringLiteral("Dept #%1").arg(doc.getDepartmentId());
        if (Department* dept = m_hospital.findDepartment(doc.getDepartmentId()))
        {
            deptName = QString::fromStdString(dept->getName());
        }

        vector<AssignedAppointmentInfo> assigned;
        m_hospital.getAssignedAppointmentsForDoctor(doc.getDoctorId(), assigned);

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(doc.getDoctorId()));
        idItem->setData(Qt::UserRole, doc.getDoctorId());
        idItem->setData(Qt::UserRole + 1, doc.getDepartmentId());

        const QString availText = doc.isAvailable() ? QStringLiteral("Available") : QStringLiteral("Unavailable");
        QTableWidgetItem* availItem = new QTableWidgetItem(availText);
        QFont availFont = availItem->font();
        availFont.setBold(true);
        availItem->setFont(availFont);
        availItem->setForeground(QColor(doc.isAvailable()
            ? (isDark ? QStringLiteral("#68D391") : QStringLiteral("#2F855A"))
            : (isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030"))));

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(doc.getName())));
        m_table->setItem(row, 2, new QTableWidgetItem(deptName));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(doc.getSpecialization())));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(doc.getPhone())));
        m_table->setItem(row, 5, availItem);
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(assigned.size())));

        if (doc.getDoctorId() == previousId)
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
}

void DoctorsPage::applyFilter()
{
    const QString query = m_searchInput->text().trimmed().toLower();
    const int filterDeptId = m_departmentFilter->currentData().toInt();
    const int availChoice = m_availabilityFilter->currentIndex();

    const int totalRows = m_table->rowCount();
    int visibleRows = 0;

    for (int row = 0; row < totalRows; ++row)
    {
        const QString idText = m_table->item(row, 0)->text().toLower();
        const int rowDeptId = m_table->item(row, 0)->data(Qt::UserRole + 1).toInt();
        const QString nameText = m_table->item(row, 1)->text().toLower();
        const QString specText = m_table->item(row, 3)->text().toLower();
        const QString availText = m_table->item(row, 5)->text();

        const bool matchesQuery = query.isEmpty() || idText.contains(query) || nameText.contains(query) || specText.contains(query);
        const bool matchesDept = (filterDeptId <= 0) || (rowDeptId == filterDeptId);
        const bool matchesAvail = (availChoice == 0) ||
                                  (availChoice == 1 && availText == QStringLiteral("Available")) ||
                                  (availChoice == 2 && availText == QStringLiteral("Unavailable"));

        const bool match = matchesQuery && matchesDept && matchesAvail;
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

    m_countLabel->setText(QStringLiteral("%1 of %2 doctors").arg(visibleRows).arg(totalRows));
}

int DoctorsPage::selectedDoctorId() const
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

void DoctorsPage::onFilterChanged()
{
    applyFilter();
}

void DoctorsPage::onSelectionChanged()
{
    const bool hasSelection = (selectedDoctorId() > 0);
    m_editButton->setEnabled(hasSelection);
    m_consultationsButton->setEnabled(hasSelection);
    m_removeButton->setEnabled(hasSelection);
}

void DoctorsPage::onRegisterDoctor()
{
    if (m_hospital.getAllDepartments().empty())
    {
        QMessageBox::information(this, QStringLiteral("No Departments"), QStringLiteral("Please create a department before registering a doctor."));
        return;
    }

    DoctorFormDialog dialog(m_hospital, nullptr, false, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    int newId = m_hospital.registerDoctor(
        dialog.departmentIdValue(),
        dialog.nameValue().toStdString(),
        dialog.phoneValue().toStdString(),
        dialog.specializationValue().toStdString(),
        dialog.availabilityValue()
    );

    if (newId <= 0)
    {
        QMessageBox::warning(this, QStringLiteral("Registration Failed"), QStringLiteral("Could not register doctor."));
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

void DoctorsPage::onEditDoctor()
{
    int doctorId = selectedDoctorId();
    if (doctorId <= 0)
    {
        return;
    }

    Doctor* doctor = m_hospital.findDoctor(doctorId);
    if (!doctor)
    {
        QMessageBox::warning(this, QStringLiteral("Not Found"), QStringLiteral("Selected doctor no longer exists."));
        refresh();
        return;
    }

    vector<AssignedAppointmentInfo> assigned;
    m_hospital.getAssignedAppointmentsForDoctor(doctorId, assigned);
    const bool hasActiveAssigned = !assigned.empty();

    DoctorFormDialog dialog(m_hospital, doctor, hasActiveAssigned, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    bool ok = true;
    if (!m_hospital.updateDoctorName(doctorId, dialog.nameValue().toStdString())) ok = false;
    if (!m_hospital.updateDoctorSpecialization(doctorId, dialog.specializationValue().toStdString())) ok = false;
    if (!m_hospital.updateDoctorPhone(doctorId, dialog.phoneValue().toStdString())) ok = false;

    if (dialog.departmentIdValue() != doctor->getDepartmentId())
    {
        if (!m_hospital.updateDoctorDepartment(doctorId, dialog.departmentIdValue())) ok = false;
    }

    if (!hasActiveAssigned && dialog.availabilityValue() != doctor->isAvailable())
    {
        if (!m_hospital.updateDoctorAvailability(doctorId, dialog.availabilityValue())) ok = false;
    }

    if (!ok)
    {
        QMessageBox::warning(this, QStringLiteral("Update Warning"), QStringLiteral("One or more doctor updates could not be applied."));
    }

    refresh();
}

void DoctorsPage::onManageConsultations()
{
    int doctorId = selectedDoctorId();
    if (doctorId <= 0)
    {
        return;
    }

    Doctor* doctor = m_hospital.findDoctor(doctorId);
    if (!doctor)
    {
        refresh();
        return;
    }

    DoctorConsultationsDialog dialog(m_hospital, *doctor, this);
    dialog.exec();
    if (dialog.hasChanges())
    {
        refresh();
    }
}

void DoctorsPage::onRemoveDoctor()
{
    int doctorId = selectedDoctorId();
    if (doctorId <= 0)
    {
        return;
    }

    Doctor* doctor = m_hospital.findDoctor(doctorId);
    if (!doctor)
    {
        refresh();
        return;
    }

    QMessageBox::StandardButton confirm = QMessageBox::question(
        this,
        QStringLiteral("Confirm Doctor Removal"),
        QStringLiteral("Remove doctor %1 (ID: %2)?").arg(QString::fromStdString(doctor->getName())).arg(doctorId),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (confirm != QMessageBox::Yes)
    {
        return;
    }

    if (!m_hospital.removeDoctor(doctorId))
    {
        QMessageBox::warning(
            this,
            QStringLiteral("Removal Blocked"),
            QStringLiteral("Cannot remove doctor ID %1 because they still have active Assigned appointments.").arg(doctorId)
        );
        return;
    }

    refresh();
}

