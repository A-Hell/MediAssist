#include "PatientsPage.h"
#include "FlowLayout.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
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
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
class PatientFormDialog : public QDialog
{
public:
    explicit PatientFormDialog(const Patient* existing, QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(existing ? QStringLiteral("Edit Patient") : QStringLiteral("Register Patient"));
        setMinimumWidth(440);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(16);

        QLabel* heading = new QLabel(
            existing ? QStringLiteral("Update Patient Information") : QStringLiteral("New Patient Registration"),
            this
        );
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        QFormLayout* formLayout = new QFormLayout();
        formLayout->setSpacing(10);
        formLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

        m_nameEdit = new QLineEdit(this);
        m_nameEdit->setPlaceholderText(QStringLiteral("Full name"));

        m_ageSpin = new QSpinBox(this);
        m_ageSpin->setRange(1, 150);
        m_ageSpin->setValue(30);

        m_genderCombo = new QComboBox(this);
        m_genderCombo->setEditable(true);
        m_genderCombo->addItems({
            QStringLiteral("Male"),
            QStringLiteral("Female"),
            QStringLiteral("Other")
        });

        m_phoneEdit = new QLineEdit(this);
        m_phoneEdit->setPlaceholderText(QStringLiteral("e.g. 0300-1234567"));

        m_addressEdit = new QLineEdit(this);
        m_addressEdit->setPlaceholderText(QStringLiteral("Residential address"));

        m_heightSpin = new QDoubleSpinBox(this);
        m_heightSpin->setRange(1.0, 300.0);
        m_heightSpin->setDecimals(1);
        m_heightSpin->setSuffix(QStringLiteral(" cm"));
        m_heightSpin->setValue(170.0);

        m_weightSpin = new QDoubleSpinBox(this);
        m_weightSpin->setRange(1.0, 500.0);
        m_weightSpin->setDecimals(1);
        m_weightSpin->setSuffix(QStringLiteral(" kg"));
        m_weightSpin->setValue(70.0);

        if (existing)
        {
            m_nameEdit->setText(QString::fromStdString(existing->getName()));
            m_ageSpin->setValue(existing->getAge() > 0 ? existing->getAge() : 1);
            m_genderCombo->setCurrentText(QString::fromStdString(existing->getGender()));
            m_phoneEdit->setText(QString::fromStdString(existing->getPhone()));
            m_addressEdit->setText(QString::fromStdString(existing->getAddress()));
            m_heightSpin->setValue(existing->getHeight() > 0.0 ? existing->getHeight() : 1.0);
            m_weightSpin->setValue(existing->getWeight() > 0.0 ? existing->getWeight() : 1.0);
        }

        formLayout->addRow(QStringLiteral("Name:"), m_nameEdit);
        formLayout->addRow(QStringLiteral("Age:"), m_ageSpin);
        formLayout->addRow(QStringLiteral("Gender:"), m_genderCombo);
        formLayout->addRow(QStringLiteral("Phone:"), m_phoneEdit);
        formLayout->addRow(QStringLiteral("Address:"), m_addressEdit);
        formLayout->addRow(QStringLiteral("Height:"), m_heightSpin);
        formLayout->addRow(QStringLiteral("Weight:"), m_weightSpin);

        rootLayout->addLayout(formLayout);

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
        connect(saveButton, &QPushButton::clicked, this, &PatientFormDialog::validateAndAccept);

        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(saveButton);
        rootLayout->addLayout(buttonLayout);
        adjustSize();
    }

    QString nameValue() const { return m_nameEdit->text().trimmed(); }
    int ageValue() const { return m_ageSpin->value(); }
    QString genderValue() const { return m_genderCombo->currentText().trimmed(); }
    QString phoneValue() const { return m_phoneEdit->text().trimmed(); }
    QString addressValue() const { return m_addressEdit->text().trimmed(); }
    double heightValue() const { return m_heightSpin->value(); }
    double weightValue() const { return m_weightSpin->value(); }

private:
    void validateAndAccept()
    {
        if (nameValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Patient name cannot be empty."));
            m_nameEdit->setFocus();
            return;
        }
        if (genderValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Gender cannot be empty."));
            m_genderCombo->setFocus();
            return;
        }
        if (phoneValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Phone number cannot be empty."));
            m_phoneEdit->setFocus();
            return;
        }
        if (addressValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Address cannot be empty."));
            m_addressEdit->setFocus();
            return;
        }

        accept();
    }

    QLineEdit* m_nameEdit;
    QSpinBox* m_ageSpin;
    QComboBox* m_genderCombo;
    QLineEdit* m_phoneEdit;
    QLineEdit* m_addressEdit;
    QDoubleSpinBox* m_heightSpin;
    QDoubleSpinBox* m_weightSpin;
};

class PatientHistoryDialog : public QDialog
{
public:
    PatientHistoryDialog(HospitalSystem& hospital, const Patient& patient, QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("Appointment History — %1").arg(QString::fromStdString(patient.getName())));
        setMinimumSize(880, 480);
        resize(980, 540);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* titleLabel = new QLabel(
            QStringLiteral("%1 (ID: %2)").arg(QString::fromStdString(patient.getName())).arg(patient.getPatientID()),
            this
        );
        titleLabel->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(titleLabel);

        QLabel* metaLabel = new QLabel(
            QStringLiteral("Age: %1  |  Gender: %2  |  Phone: %3")
                .arg(patient.getAge())
                .arg(QString::fromStdString(patient.getGender()))
                .arg(QString::fromStdString(patient.getPhone())),
            this
        );
        metaLabel->setObjectName(QStringLiteral("cardDescription"));
        rootLayout->addWidget(metaLabel);

        vector<Appointment> history = hospital.getPatientAppointmentHistory(patient.getPatientID());

        if (history.empty())
        {
            QLabel* emptyLabel = new QLabel(QStringLiteral("No appointments recorded for this patient."), this);
            emptyLabel->setObjectName(QStringLiteral("cardDescription"));
            emptyLabel->setAlignment(Qt::AlignCenter);
            emptyLabel->setMinimumHeight(180);
            rootLayout->addWidget(emptyLabel, 1);
        }
        else
        {
            const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();

            struct HistoryRowData
            {
                int id;
                QString date;
                QString time;
                QString department;
                QString doctor;
                QString symptoms;
                QString status;
                QString verdict;
            };

            QVector<HistoryRowData> rowsData;
            rowsData.reserve(static_cast<int>(history.size()));

            auto statusColorFor = [isDark](const QString& statusText) -> QColor {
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
            };

            QStackedWidget* stack = new QStackedWidget(this);

            // Page 0: History table
            QWidget* tablePage = new QWidget(stack);
            QVBoxLayout* tablePageLayout = new QVBoxLayout(tablePage);
            tablePageLayout->setContentsMargins(0, 0, 0, 0);
            tablePageLayout->setSpacing(10);

            QLabel* hintLabel = new QLabel(
                QStringLiteral("Double-click an appointment row to view full details and verdict."),
                tablePage
            );
            hintLabel->setObjectName(QStringLiteral("cardNote"));
            tablePageLayout->addWidget(hintLabel);

            QTableWidget* historyTable = new QTableWidget(static_cast<int>(history.size()), 8, tablePage);
            historyTable->setHorizontalHeaderLabels({
                QStringLiteral("Appt ID"),
                QStringLiteral("Date"),
                QStringLiteral("Time"),
                QStringLiteral("Department"),
                QStringLiteral("Doctor"),
                QStringLiteral("Symptoms"),
                QStringLiteral("Status"),
                QStringLiteral("Verdict")
            });
            historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
            historyTable->setSelectionMode(QAbstractItemView::SingleSelection);
            historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
            historyTable->setAlternatingRowColors(true);
            historyTable->setShowGrid(true);
            historyTable->verticalHeader()->setVisible(false);
            historyTable->horizontalHeader()->setStretchLastSection(true);

            for (int row = 0; row < static_cast<int>(history.size()); ++row)
            {
                const Appointment& appt = history[row];

                QString deptName = QStringLiteral("Dept #%1").arg(appt.getDepartmentID());
                if (Department* dept = hospital.findDepartment(appt.getDepartmentID()))
                {
                    deptName = QString::fromStdString(dept->getName());
                }

                QString docName = QStringLiteral("Unassigned");
                if (appt.hasAssignedDoctor())
                {
                    if (Doctor* doc = hospital.findDoctor(appt.getDoctorID()))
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
                    symptomNames << QString::fromStdString(hospital.symptomToString(syms[i]));
                }

                const QString statusText = QString::fromStdString(appt.getStatus());
                const QString symptomsText = symptomNames.join(QStringLiteral(", "));
                const QString verdictText = QString::fromStdString(appt.getVerdict());

                rowsData.push_back({
                    appt.getAppointmentID(),
                    QString::fromStdString(appt.getAppointmentDate()),
                    QString::fromStdString(appt.getAppointmentTime()),
                    deptName,
                    docName,
                    symptomsText,
                    statusText,
                    verdictText
                });

                QTableWidgetItem* statusItem = new QTableWidgetItem(statusText);
                QFont statusFont = statusItem->font();
                statusFont.setBold(true);
                statusItem->setFont(statusFont);
                statusItem->setForeground(statusColorFor(statusText));

                historyTable->setItem(row, 0, new QTableWidgetItem(QString::number(appt.getAppointmentID())));
                historyTable->setItem(row, 1, new QTableWidgetItem(rowsData[row].date));
                historyTable->setItem(row, 2, new QTableWidgetItem(rowsData[row].time));
                historyTable->setItem(row, 3, new QTableWidgetItem(deptName));
                historyTable->setItem(row, 4, new QTableWidgetItem(docName));
                historyTable->setItem(row, 5, new QTableWidgetItem(symptomsText));
                historyTable->setItem(row, 6, statusItem);
                historyTable->setItem(row, 7, new QTableWidgetItem(verdictText));
            }

            historyTable->resizeColumnsToContents();
            tablePageLayout->addWidget(historyTable, 1);

            // Page 1: Appointment detail panel with back arrow
            QWidget* detailPage = new QWidget(stack);
            QVBoxLayout* detailPageLayout = new QVBoxLayout(detailPage);
            detailPageLayout->setContentsMargins(0, 0, 0, 0);
            detailPageLayout->setSpacing(12);

            QHBoxLayout* detailTopBar = new QHBoxLayout();
            detailTopBar->setContentsMargins(0, 0, 0, 0);
            detailTopBar->setSpacing(12);

            QPushButton* backButton = new QPushButton(QStringLiteral("← Back to History"), detailPage);
            backButton->setProperty("variant", QStringLiteral("secondary"));
            backButton->setCursor(Qt::PointingHandCursor);
            detailTopBar->addWidget(backButton);

            QLabel* detailHeading = new QLabel(detailPage);
            detailHeading->setObjectName(QStringLiteral("cardTitle"));
            detailTopBar->addWidget(detailHeading);
            detailTopBar->addStretch(1);

            QLabel* detailStatusBadge = new QLabel(detailPage);
            QFont badgeFont = detailStatusBadge->font();
            badgeFont.setBold(true);
            detailStatusBadge->setFont(badgeFont);
            detailTopBar->addWidget(detailStatusBadge);

            detailPageLayout->addLayout(detailTopBar);

            QFrame* detailCard = new QFrame(detailPage);
            detailCard->setObjectName(QStringLiteral("sectionCard"));
            QVBoxLayout* detailCardLayout = new QVBoxLayout(detailCard);
            detailCardLayout->setContentsMargins(22, 20, 22, 20);
            detailCardLayout->setSpacing(12);

            QFormLayout* infoLayout = new QFormLayout();
            infoLayout->setSpacing(8);
            infoLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

            QLabel* detailDateTime = new QLabel(detailCard);
            QLabel* detailDepartment = new QLabel(detailCard);
            QLabel* detailDoctor = new QLabel(detailCard);
            QLabel* detailSymptoms = new QLabel(detailCard);
            detailSymptoms->setWordWrap(true);

            infoLayout->addRow(QStringLiteral("Date & Time:"), detailDateTime);
            infoLayout->addRow(QStringLiteral("Department:"), detailDepartment);
            infoLayout->addRow(QStringLiteral("Doctor:"), detailDoctor);
            infoLayout->addRow(QStringLiteral("Symptoms:"), detailSymptoms);
            detailCardLayout->addLayout(infoLayout);

            QFrame* divider = new QFrame(detailCard);
            divider->setObjectName(QStringLiteral("cardDivider"));
            divider->setFrameShape(QFrame::HLine);
            detailCardLayout->addWidget(divider);

            QLabel* verdictLabel = new QLabel(QStringLiteral("Consultation Verdict"), detailCard);
            verdictLabel->setObjectName(QStringLiteral("cardTitle"));
            detailCardLayout->addWidget(verdictLabel);

            QTextEdit* verdictBox = new QTextEdit(detailCard);
            verdictBox->setReadOnly(true);
            verdictBox->setMinimumHeight(140);
            verdictBox->setFrameShape(QFrame::NoFrame);
            detailCardLayout->addWidget(verdictBox, 1);

            detailPageLayout->addWidget(detailCard, 1);

            stack->addWidget(tablePage);
            stack->addWidget(detailPage);

            auto openDetail = [stack, rowsData, statusColorFor, detailHeading, detailStatusBadge,
                               detailDateTime, detailDepartment, detailDoctor, detailSymptoms, verdictBox](int row) {
                if (row < 0 || row >= rowsData.size())
                {
                    return;
                }

                const HistoryRowData& data = rowsData[row];
                detailHeading->setText(QStringLiteral("Appointment #%1").arg(data.id));
                detailStatusBadge->setText(data.status);
                detailStatusBadge->setStyleSheet(
                    QStringLiteral("color: %1; font-size: 13px; font-weight: 700;")
                        .arg(statusColorFor(data.status).name())
                );
                detailDateTime->setText(QStringLiteral("%1 at %2").arg(data.date, data.time));
                detailDepartment->setText(data.department);
                detailDoctor->setText(data.doctor);
                detailSymptoms->setText(data.symptoms.isEmpty() ? QStringLiteral("None recorded") : data.symptoms);
                verdictBox->setPlainText(data.verdict);
                stack->setCurrentIndex(1);
            };

            connect(historyTable, &QTableWidget::cellDoubleClicked, this, [openDetail](int row, int) {
                openDetail(row);
            });

            connect(backButton, &QPushButton::clicked, this, [stack]() {
                stack->setCurrentIndex(0);
            });

            rootLayout->addWidget(stack, 1);
        }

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

PatientsPage::PatientsPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_searchInput(nullptr)
    , m_countLabel(nullptr)
    , m_table(nullptr)
    , m_registerButton(nullptr)
    , m_editButton(nullptr)
    , m_historyButton(nullptr)
    , m_deleteButton(nullptr)
{
    setupUi();
    refresh();
}

void PatientsPage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    QFrame* toolbarCard = new QFrame(this);
    toolbarCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* toolbarOuter = new QVBoxLayout(toolbarCard);
    toolbarOuter->setContentsMargins(20, 14, 20, 14);
    toolbarOuter->setSpacing(10);

    QHBoxLayout* searchRow = new QHBoxLayout();
    searchRow->setSpacing(10);

    m_searchInput = new QLineEdit(toolbarCard);
    m_searchInput->setPlaceholderText(QStringLiteral("Search by Patient ID, name, or phone..."));
    m_searchInput->setMinimumWidth(260);
    m_searchInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_searchInput, &QLineEdit::textChanged, this, &PatientsPage::onSearchTextChanged);
    searchRow->addWidget(m_searchInput, 1);

    m_countLabel = new QLabel(toolbarCard);
    m_countLabel->setObjectName(QStringLiteral("cardDescription"));
    m_countLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    searchRow->addWidget(m_countLabel);

    toolbarOuter->addLayout(searchRow);

    FlowWidget* actionsFlow = new FlowWidget(toolbarCard, 10, 8);

    m_registerButton = new QPushButton(QStringLiteral("Register Patient"), actionsFlow);
    m_registerButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_registerButton->setCursor(Qt::PointingHandCursor);
    connect(m_registerButton, &QPushButton::clicked, this, &PatientsPage::onRegisterPatient);
    actionsFlow->flowLayout()->addWidget(m_registerButton);

    m_editButton = new QPushButton(QStringLiteral("Edit"), actionsFlow);
    m_editButton->setProperty("variant", QStringLiteral("secondary"));
    m_editButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_editButton->setCursor(Qt::PointingHandCursor);
    m_editButton->setEnabled(false);
    connect(m_editButton, &QPushButton::clicked, this, &PatientsPage::onEditPatient);
    actionsFlow->flowLayout()->addWidget(m_editButton);

    m_historyButton = new QPushButton(QStringLiteral("View History"), actionsFlow);
    m_historyButton->setProperty("variant", QStringLiteral("secondary"));
    m_historyButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_historyButton->setCursor(Qt::PointingHandCursor);
    m_historyButton->setEnabled(false);
    connect(m_historyButton, &QPushButton::clicked, this, &PatientsPage::onViewHistory);
    actionsFlow->flowLayout()->addWidget(m_historyButton);

    m_deleteButton = new QPushButton(QStringLiteral("Delete"), actionsFlow);
    m_deleteButton->setProperty("variant", QStringLiteral("destructive"));
    m_deleteButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_deleteButton->setCursor(Qt::PointingHandCursor);
    m_deleteButton->setEnabled(false);
    connect(m_deleteButton, &QPushButton::clicked, this, &PatientsPage::onDeletePatient);
    actionsFlow->flowLayout()->addWidget(m_deleteButton);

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
        QStringLiteral("Name"),
        QStringLiteral("Age"),
        QStringLiteral("Gender"),
        QStringLiteral("Phone"),
        QStringLiteral("Address"),
        QStringLiteral("Height (cm)"),
        QStringLiteral("Weight (kg)")
    });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->viewport()->installEventFilter(this);
    m_table->setColumnWidth(0, 70);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 65);
    m_table->setColumnWidth(3, 95);
    m_table->setColumnWidth(4, 140);
    m_table->setColumnWidth(5, 220);
    m_table->setColumnWidth(6, 110);

    connect(m_table, &QTableWidget::itemSelectionChanged, this, &PatientsPage::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onEditPatient(); });

    tableLayout->addWidget(m_table);
    rootLayout->addWidget(tableCard, 1);
}

bool PatientsPage::eventFilter(QObject* watched, QEvent* event)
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

void PatientsPage::refresh()
{
    int previousId = selectedPatientId();
    vector<Patient> patients = m_hospital.getAllPatients();

    std::sort(patients.begin(), patients.end(), [](const Patient& a, const Patient& b) {
        return a.getPatientID() < b.getPatientID();
    });

    m_table->setRowCount(static_cast<int>(patients.size()));

    int rowToSelect = -1;
    for (int row = 0; row < static_cast<int>(patients.size()); ++row)
    {
        const Patient& p = patients[row];

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(p.getPatientID()));
        idItem->setData(Qt::UserRole, p.getPatientID());

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(p.getName())));
        m_table->setItem(row, 2, new QTableWidgetItem(QString::number(p.getAge())));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(p.getGender())));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(p.getPhone())));
        m_table->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(p.getAddress())));
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(p.getHeight(), 'f', 1)));
        m_table->setItem(row, 7, new QTableWidgetItem(QString::number(p.getWeight(), 'f', 1)));

        if (p.getPatientID() == previousId)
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

void PatientsPage::applyFilter()
{
    const QString query = m_searchInput->text().trimmed().toLower();
    const int totalRows = m_table->rowCount();
    int visibleRows = 0;

    for (int row = 0; row < totalRows; ++row)
    {
        bool match = query.isEmpty();
        if (!match)
        {
            const QString idText = m_table->item(row, 0)->text().toLower();
            const QString nameText = m_table->item(row, 1)->text().toLower();
            const QString phoneText = m_table->item(row, 4)->text().toLower();
            match = idText.contains(query) || nameText.contains(query) || phoneText.contains(query);
        }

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

    m_countLabel->setText(QStringLiteral("%1 of %2 patients").arg(visibleRows).arg(totalRows));
}

int PatientsPage::selectedPatientId() const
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

void PatientsPage::onSearchTextChanged(const QString&)
{
    applyFilter();
}

void PatientsPage::onSelectionChanged()
{
    const bool hasSelection = (selectedPatientId() > 0);
    m_editButton->setEnabled(hasSelection);
    m_historyButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(hasSelection);
}

void PatientsPage::onRegisterPatient()
{
    PatientFormDialog dialog(nullptr, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    int newId = m_hospital.registerPatient(
        dialog.nameValue().toStdString(),
        dialog.ageValue(),
        dialog.genderValue().toStdString(),
        dialog.phoneValue().toStdString(),
        dialog.addressValue().toStdString(),
        dialog.heightValue(),
        dialog.weightValue()
    );

    if (newId <= 0)
    {
        QMessageBox::warning(this, QStringLiteral("Registration Failed"), QStringLiteral("Could not register patient."));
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

void PatientsPage::onEditPatient()
{
    int patientId = selectedPatientId();
    if (patientId <= 0)
    {
        return;
    }

    const Patient* patient = m_hospital.findPatient(patientId);
    if (!patient)
    {
        QMessageBox::warning(this, QStringLiteral("Not Found"), QStringLiteral("Selected patient record no longer exists."));
        refresh();
        return;
    }

    PatientFormDialog dialog(patient, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    bool ok = true;
    if (!m_hospital.updatePatientName(patientId, dialog.nameValue().toStdString())) ok = false;
    if (!m_hospital.updatePatientAge(patientId, dialog.ageValue())) ok = false;
    if (!m_hospital.updatePatientGender(patientId, dialog.genderValue().toStdString())) ok = false;
    if (!m_hospital.updatePatientPhone(patientId, dialog.phoneValue().toStdString())) ok = false;
    if (!m_hospital.updatePatientAddress(patientId, dialog.addressValue().toStdString())) ok = false;
    if (!m_hospital.updatePatientHeight(patientId, dialog.heightValue())) ok = false;
    if (!m_hospital.updatePatientWeight(patientId, dialog.weightValue())) ok = false;

    if (!ok)
    {
        QMessageBox::warning(this, QStringLiteral("Update Failed"), QStringLiteral("One or more patient fields could not be updated."));
    }

    refresh();
}

void PatientsPage::onViewHistory()
{
    int patientId = selectedPatientId();
    if (patientId <= 0)
    {
        return;
    }

    const Patient* patient = m_hospital.findPatient(patientId);
    if (!patient)
    {
        QMessageBox::warning(this, QStringLiteral("Not Found"), QStringLiteral("Selected patient record no longer exists."));
        refresh();
        return;
    }

    PatientHistoryDialog dialog(m_hospital, *patient, this);
    dialog.exec();
}

void PatientsPage::onDeletePatient()
{
    int patientId = selectedPatientId();
    if (patientId <= 0)
    {
        return;
    }

    const Patient* patient = m_hospital.findPatient(patientId);
    if (!patient)
    {
        refresh();
        return;
    }

    QMessageBox::StandardButton confirm = QMessageBox::question(
        this,
        QStringLiteral("Confirm Patient Deletion"),
        QStringLiteral("Delete patient %1 (ID: %2)? This action cannot be undone.")
            .arg(QString::fromStdString(patient->getName()))
            .arg(patientId),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (confirm != QMessageBox::Yes)
    {
        return;
    }

    if (!m_hospital.removePatient(patientId))
    {
        QMessageBox::warning(
            this,
            QStringLiteral("Deletion Blocked"),
            QStringLiteral("Cannot delete patient ID %1 because they are referenced by existing appointments (including Completed or Cancelled).").arg(patientId)
        );
        return;
    }

    refresh();
}

