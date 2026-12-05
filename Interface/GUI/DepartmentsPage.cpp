#include "DepartmentsPage.h"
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
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
class DepartmentFormDialog : public QDialog
{
public:
    explicit DepartmentFormDialog(const Department* existing, QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(existing ? QStringLiteral("Edit Department") : QStringLiteral("Create Department"));
        setMinimumWidth(460);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(
            existing ? QStringLiteral("Update Department Details") : QStringLiteral("New Clinical Department"),
            this
        );
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        QFormLayout* formLayout = new QFormLayout();
        formLayout->setSpacing(10);
        formLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

        m_nameEdit = new QLineEdit(this);
        m_nameEdit->setPlaceholderText(QStringLiteral("e.g. Neurology"));

        m_locationEdit = new QLineEdit(this);
        m_locationEdit->setPlaceholderText(QStringLiteral("e.g. Building C, Floor 2"));

        m_descriptionEdit = new QLineEdit(this);
        m_descriptionEdit->setPlaceholderText(QStringLiteral("Brief summary of clinical services"));

        if (existing)
        {
            m_nameEdit->setText(QString::fromStdString(existing->getName()));
            m_locationEdit->setText(QString::fromStdString(existing->getLocation()));
            m_descriptionEdit->setText(QString::fromStdString(existing->getDescription()));
        }

        formLayout->addRow(QStringLiteral("Name:"), m_nameEdit);
        formLayout->addRow(QStringLiteral("Location:"), m_locationEdit);
        formLayout->addRow(QStringLiteral("Description:"), m_descriptionEdit);
        rootLayout->addLayout(formLayout);

        QHBoxLayout* buttonLayout = new QHBoxLayout();
        buttonLayout->addStretch(1);

        QPushButton* cancelButton = new QPushButton(QStringLiteral("Cancel"), this);
        cancelButton->setProperty("variant", QStringLiteral("secondary"));
        cancelButton->setCursor(Qt::PointingHandCursor);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

        QPushButton* saveButton = new QPushButton(
            existing ? QStringLiteral("Save Changes") : QStringLiteral("Create"),
            this
        );
        saveButton->setCursor(Qt::PointingHandCursor);
        saveButton->setDefault(true);
        connect(saveButton, &QPushButton::clicked, this, &DepartmentFormDialog::validateAndAccept);

        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(saveButton);
        rootLayout->addLayout(buttonLayout);
        adjustSize();
    }

    QString nameValue() const { return m_nameEdit->text().trimmed(); }
    QString locationValue() const { return m_locationEdit->text().trimmed(); }
    QString descriptionValue() const { return m_descriptionEdit->text().trimmed(); }

private:
    void validateAndAccept()
    {
        if (nameValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Department name cannot be empty."));
            m_nameEdit->setFocus();
            return;
        }
        if (locationValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Location cannot be empty."));
            m_locationEdit->setFocus();
            return;
        }
        if (descriptionValue().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("Validation Error"), QStringLiteral("Description cannot be empty."));
            m_descriptionEdit->setFocus();
            return;
        }

        accept();
    }

    QLineEdit* m_nameEdit;
    QLineEdit* m_locationEdit;
    QLineEdit* m_descriptionEdit;
};

class DepartmentNetworkDialog : public QDialog
{
public:
    DepartmentNetworkDialog(HospitalSystem& hospital, const Department& department, QWidget* parent = nullptr)
        : QDialog(parent)
        , m_hospital(hospital)
        , m_departmentId(department.getDepartmentId())
        , m_changed(false)
    {
        setWindowTitle(QStringLiteral("Department Staff & Referral Network — %1").arg(QString::fromStdString(department.getName())));
        setMinimumSize(820, 580);
        setModal(true);

        QVBoxLayout* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 22, 24, 20);
        rootLayout->setSpacing(14);

        QLabel* heading = new QLabel(
            QStringLiteral("%1 (ID: %2) — %3")
                .arg(QString::fromStdString(department.getName()))
                .arg(m_departmentId)
                .arg(QString::fromStdString(department.getLocation())),
            this
        );
        heading->setObjectName(QStringLiteral("cardTitle"));
        rootLayout->addWidget(heading);

        // Middle split: Assigned Doctors (left) + Referral Connections (right)
        QHBoxLayout* splitLayout = new QHBoxLayout();
        splitLayout->setSpacing(14);

        // Doctors Card
        QFrame* doctorsCard = new QFrame(this);
        doctorsCard->setObjectName(QStringLiteral("sectionCard"));
        QVBoxLayout* doctorsLayout = new QVBoxLayout(doctorsCard);
        doctorsLayout->setContentsMargins(16, 14, 16, 14);
        doctorsLayout->setSpacing(10);

        QLabel* doctorsTitle = new QLabel(QStringLiteral("Assigned Doctors"), doctorsCard);
        doctorsTitle->setObjectName(QStringLiteral("cardTitle"));
        doctorsLayout->addWidget(doctorsTitle);

        m_doctorsTable = new QTableWidget(0, 4, doctorsCard);
        m_doctorsTable->setHorizontalHeaderLabels({
            QStringLiteral("ID"),
            QStringLiteral("Name"),
            QStringLiteral("Specialization"),
            QStringLiteral("Status")
        });
        m_doctorsTable->setSelectionMode(QAbstractItemView::NoSelection);
        m_doctorsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_doctorsTable->setAlternatingRowColors(true);
        m_doctorsTable->setShowGrid(true);
        m_doctorsTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_doctorsTable->setTextElideMode(Qt::ElideRight);
        m_doctorsTable->verticalHeader()->setVisible(false);
        m_doctorsTable->verticalHeader()->setDefaultSectionSize(34);

        QHeaderView* dHeader = m_doctorsTable->horizontalHeader();
        dHeader->setSectionResizeMode(0, QHeaderView::Fixed);
        dHeader->setSectionResizeMode(1, QHeaderView::Stretch);
        dHeader->setSectionResizeMode(2, QHeaderView::Stretch);
        dHeader->setSectionResizeMode(3, QHeaderView::Fixed);
        m_doctorsTable->setColumnWidth(0, 44);
        m_doctorsTable->setColumnWidth(3, 92);

        doctorsLayout->addWidget(m_doctorsTable, 1);
        splitLayout->addWidget(doctorsCard, 1);

        // Referral Connections Card
        QFrame* connCard = new QFrame(this);
        connCard->setObjectName(QStringLiteral("sectionCard"));
        QVBoxLayout* connLayout = new QVBoxLayout(connCard);
        connLayout->setContentsMargins(16, 14, 16, 14);
        connLayout->setSpacing(10);

        QLabel* connTitle = new QLabel(QStringLiteral("Outgoing Referral Connections"), connCard);
        connTitle->setObjectName(QStringLiteral("cardTitle"));
        connLayout->addWidget(connTitle);

        m_connectionsTable = new QTableWidget(0, 3, connCard);
        m_connectionsTable->setHorizontalHeaderLabels({
            QStringLiteral("ID"),
            QStringLiteral("Department"),
            QStringLiteral("Location")
        });
        m_connectionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_connectionsTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_connectionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_connectionsTable->setAlternatingRowColors(true);
        m_connectionsTable->setShowGrid(true);
        m_connectionsTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_connectionsTable->setTextElideMode(Qt::ElideRight);
        m_connectionsTable->verticalHeader()->setVisible(false);
        m_connectionsTable->verticalHeader()->setDefaultSectionSize(34);

        QHeaderView* cHeader = m_connectionsTable->horizontalHeader();
        cHeader->setSectionResizeMode(0, QHeaderView::Fixed);
        cHeader->setSectionResizeMode(1, QHeaderView::Stretch);
        cHeader->setSectionResizeMode(2, QHeaderView::Stretch);
        m_connectionsTable->setColumnWidth(0, 44);

        connLayout->addWidget(m_connectionsTable, 1);

        QHBoxLayout* addConnRow = new QHBoxLayout();
        addConnRow->setSpacing(8);

        m_targetCombo = new QComboBox(connCard);
        makeSearchableComboBox(m_targetCombo, QStringLiteral("Select or type target department..."));
        addConnRow->addWidget(m_targetCombo, 1);

        m_addConnButton = new QPushButton(QStringLiteral("Add"), connCard);
        m_addConnButton->setCursor(Qt::PointingHandCursor);
        connect(m_addConnButton, &QPushButton::clicked, this, &DepartmentNetworkDialog::onAddConnection);
        addConnRow->addWidget(m_addConnButton);

        m_removeConnButton = new QPushButton(QStringLiteral("Remove"), connCard);
        m_removeConnButton->setProperty("variant", QStringLiteral("destructive"));
        m_removeConnButton->setCursor(Qt::PointingHandCursor);
        m_removeConnButton->setEnabled(false);
        connect(m_removeConnButton, &QPushButton::clicked, this, &DepartmentNetworkDialog::onRemoveConnection);
        addConnRow->addWidget(m_removeConnButton);

        connLayout->addLayout(addConnRow);
        splitLayout->addWidget(connCard, 1);
        rootLayout->addLayout(splitLayout, 1);

        // Graph Traversal Card
        QFrame* graphCard = new QFrame(this);
        graphCard->setObjectName(QStringLiteral("sectionCard"));
        QVBoxLayout* graphLayout = new QVBoxLayout(graphCard);
        graphLayout->setContentsMargins(16, 14, 16, 14);
        graphLayout->setSpacing(10);

        QHBoxLayout* graphHeaderRow = new QHBoxLayout();
        QLabel* graphTitle = new QLabel(QStringLiteral("Referral Network Traversal"), graphCard);
        graphTitle->setObjectName(QStringLiteral("cardTitle"));
        graphHeaderRow->addWidget(graphTitle);
        graphHeaderRow->addStretch(1);

        QPushButton* bfsButton = new QPushButton(QStringLiteral("Run BFS"), graphCard);
        bfsButton->setProperty("variant", QStringLiteral("secondary"));
        bfsButton->setCursor(Qt::PointingHandCursor);
        connect(bfsButton, &QPushButton::clicked, this, [this]() { runTraversal(true); });
        graphHeaderRow->addWidget(bfsButton);

        QPushButton* dfsButton = new QPushButton(QStringLiteral("Run DFS"), graphCard);
        dfsButton->setProperty("variant", QStringLiteral("secondary"));
        dfsButton->setCursor(Qt::PointingHandCursor);
        connect(dfsButton, &QPushButton::clicked, this, [this]() { runTraversal(false); });
        graphHeaderRow->addWidget(dfsButton);

        graphLayout->addLayout(graphHeaderRow);

        m_traversalResultLabel = new QLabel(
            QStringLiteral("Click Run BFS or Run DFS to inspect reachable departments from this node."),
            graphCard
        );
        m_traversalResultLabel->setObjectName(QStringLiteral("cardDescription"));
        m_traversalResultLabel->setWordWrap(true);
        graphLayout->addWidget(m_traversalResultLabel);

        rootLayout->addWidget(graphCard);

        QHBoxLayout* closeRow = new QHBoxLayout();
        closeRow->addStretch(1);
        QPushButton* closeButton = new QPushButton(QStringLiteral("Close"), this);
        closeButton->setProperty("variant", QStringLiteral("secondary"));
        closeButton->setCursor(Qt::PointingHandCursor);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
        closeRow->addWidget(closeButton);
        rootLayout->addLayout(closeRow);

        connect(m_connectionsTable, &QTableWidget::itemSelectionChanged, this, [this]() {
            m_removeConnButton->setEnabled(!m_connectionsTable->selectedItems().isEmpty());
        });

        reloadDoctors();
        reloadConnections();
        runTraversal(true);
    }

    bool hasChanges() const { return m_changed; }

private:
    void reloadDoctors()
    {
        const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();
        vector<Doctor> allDoctors = m_hospital.getAllDoctors();
        vector<Doctor> deptDoctors;
        for (const Doctor& doc : allDoctors)
        {
            if (doc.getDepartmentId() == m_departmentId)
            {
                deptDoctors.push_back(doc);
            }
        }
        std::sort(deptDoctors.begin(), deptDoctors.end(), [](const Doctor& a, const Doctor& b) {
            return a.getDoctorId() < b.getDoctorId();
        });

        m_doctorsTable->setRowCount(static_cast<int>(deptDoctors.size()));
        for (int row = 0; row < static_cast<int>(deptDoctors.size()); ++row)
        {
            const Doctor& doc = deptDoctors[row];
            const QString statusText = doc.isAvailable() ? QStringLiteral("Available") : QStringLiteral("Unavailable");
            QTableWidgetItem* statusItem = new QTableWidgetItem(statusText);
            QFont f = statusItem->font();
            f.setBold(true);
            statusItem->setFont(f);
            statusItem->setForeground(QColor(doc.isAvailable()
                ? (isDark ? QStringLiteral("#68D391") : QStringLiteral("#2F855A"))
                : (isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030"))));

            m_doctorsTable->setItem(row, 0, new QTableWidgetItem(QString::number(doc.getDoctorId())));
            m_doctorsTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(doc.getName())));
            m_doctorsTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(doc.getSpecialization())));
            m_doctorsTable->setItem(row, 3, statusItem);
        }
    }

    void reloadConnections()
    {
        vector<int> neighborIds = m_hospital.getConnectedDepartments(m_departmentId);
        std::sort(neighborIds.begin(), neighborIds.end());

        m_connectionsTable->setRowCount(static_cast<int>(neighborIds.size()));
        for (int row = 0; row < static_cast<int>(neighborIds.size()); ++row)
        {
            const int targetId = neighborIds[row];
            QString targetName = QStringLiteral("Department #%1").arg(targetId);
            QString targetLoc = QStringLiteral("—");
            if (Department* target = m_hospital.findDepartment(targetId))
            {
                targetName = QString::fromStdString(target->getName());
                targetLoc = QString::fromStdString(target->getLocation());
            }

            QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(targetId));
            idItem->setData(Qt::UserRole, targetId);

            m_connectionsTable->setItem(row, 0, idItem);
            m_connectionsTable->setItem(row, 1, new QTableWidgetItem(targetName));
            m_connectionsTable->setItem(row, 2, new QTableWidgetItem(targetLoc));
        }

        m_connectionsTable->clearSelection();
        m_removeConnButton->setEnabled(false);

        // Populate add-connection dropdown with unconnected other departments
        m_targetCombo->clear();
        vector<Department*> allDepts = m_hospital.getAllDepartments();
        std::sort(allDepts.begin(), allDepts.end(), [](const Department* a, const Department* b) {
            return a->getDepartmentId() < b->getDepartmentId();
        });

        for (const Department* dept : allDepts)
        {
            const int candidateId = dept->getDepartmentId();
            if (candidateId == m_departmentId)
            {
                continue;
            }
            if (std::find(neighborIds.begin(), neighborIds.end(), candidateId) != neighborIds.end())
            {
                continue;
            }
            m_targetCombo->addItem(
                QStringLiteral("%1 — %2").arg(candidateId).arg(QString::fromStdString(dept->getName())),
                candidateId
            );
        }

        m_targetCombo->setCurrentIndex(-1);
        m_targetCombo->clearEditText();
        m_addConnButton->setEnabled(m_targetCombo->count() > 0);
    }

    void onAddConnection()
    {
        if (m_targetCombo->count() == 0)
        {
            return;
        }
        if (resolveSearchableComboIndex(m_targetCombo) < 0)
        {
            QMessageBox::warning(this, QStringLiteral("Invalid Department"), QStringLiteral("Please select an existing target department from the list."));
            m_targetCombo->setFocus();
            return;
        }

        const int targetId = m_targetCombo->currentData().toInt();
        if (!m_hospital.addDepartmentConnection(m_departmentId, targetId))
        {
            QMessageBox::warning(this, QStringLiteral("Connection Failed"), QStringLiteral("Could not add referral connection."));
            return;
        }

        m_changed = true;
        reloadConnections();
        runTraversal(true);
    }

    void onRemoveConnection()
    {
        const QList<QTableWidgetItem*> selected = m_connectionsTable->selectedItems();
        if (selected.isEmpty())
        {
            return;
        }

        const int row = selected.first()->row();
        QTableWidgetItem* idItem = m_connectionsTable->item(row, 0);
        if (!idItem)
        {
            return;
        }

        const int targetId = idItem->data(Qt::UserRole).toInt();
        if (!m_hospital.removeDepartmentConnection(m_departmentId, targetId))
        {
            QMessageBox::warning(this, QStringLiteral("Removal Failed"), QStringLiteral("Could not remove referral connection."));
            return;
        }

        m_changed = true;
        reloadConnections();
        runTraversal(true);
    }

    void runTraversal(bool useBfs)
    {
        vector<int> order = useBfs
            ? m_hospital.getDepartmentBFS(m_departmentId)
            : m_hospital.getDepartmentDFS(m_departmentId);

        if (order.empty())
        {
            m_traversalResultLabel->setText(QStringLiteral("No reachable departments."));
            return;
        }

        QStringList steps;
        for (int deptId : order)
        {
            QString name = QStringLiteral("#%1").arg(deptId);
            if (Department* dept = m_hospital.findDepartment(deptId))
            {
                name = QStringLiteral("%1 (%2)").arg(QString::fromStdString(dept->getName())).arg(deptId);
            }
            steps << name;
        }

        const QString prefix = useBfs ? QStringLiteral("BFS Order:  ") : QStringLiteral("DFS Order:  ");
        m_traversalResultLabel->setText(prefix + steps.join(QStringLiteral("  →  ")));
    }

    HospitalSystem& m_hospital;
    int m_departmentId;
    bool m_changed;
    QTableWidget* m_doctorsTable;
    QTableWidget* m_connectionsTable;
    QComboBox* m_targetCombo;
    QPushButton* m_addConnButton;
    QPushButton* m_removeConnButton;
    QLabel* m_traversalResultLabel;
};
} // namespace

DepartmentsPage::DepartmentsPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_searchInput(nullptr)
    , m_countLabel(nullptr)
    , m_table(nullptr)
    , m_createButton(nullptr)
    , m_editButton(nullptr)
    , m_networkButton(nullptr)
    , m_removeButton(nullptr)
{
    setupUi();
    refresh();
}

void DepartmentsPage::setupUi()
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
    m_searchInput->setPlaceholderText(QStringLiteral("Search by Department ID, name, or location..."));
    m_searchInput->setMinimumWidth(260);
    m_searchInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_searchInput, &QLineEdit::textChanged, this, &DepartmentsPage::onSearchChanged);
    searchRow->addWidget(m_searchInput, 1);

    m_countLabel = new QLabel(toolbarCard);
    m_countLabel->setObjectName(QStringLiteral("cardDescription"));
    m_countLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    searchRow->addWidget(m_countLabel);

    toolbarOuter->addLayout(searchRow);

    FlowWidget* actionsFlow = new FlowWidget(toolbarCard, 10, 8);

    m_createButton = new QPushButton(QStringLiteral("Create Department"), actionsFlow);
    m_createButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_createButton->setCursor(Qt::PointingHandCursor);
    connect(m_createButton, &QPushButton::clicked, this, &DepartmentsPage::onCreateDepartment);
    actionsFlow->flowLayout()->addWidget(m_createButton);

    m_editButton = new QPushButton(QStringLiteral("Edit"), actionsFlow);
    m_editButton->setProperty("variant", QStringLiteral("secondary"));
    m_editButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_editButton->setCursor(Qt::PointingHandCursor);
    m_editButton->setEnabled(false);
    connect(m_editButton, &QPushButton::clicked, this, &DepartmentsPage::onEditDepartment);
    actionsFlow->flowLayout()->addWidget(m_editButton);

    m_networkButton = new QPushButton(QStringLiteral("Staff && Network"), actionsFlow);
    m_networkButton->setProperty("variant", QStringLiteral("secondary"));
    m_networkButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_networkButton->setCursor(Qt::PointingHandCursor);
    m_networkButton->setEnabled(false);
    connect(m_networkButton, &QPushButton::clicked, this, &DepartmentsPage::onManageNetwork);
    actionsFlow->flowLayout()->addWidget(m_networkButton);

    m_removeButton = new QPushButton(QStringLiteral("Remove"), actionsFlow);
    m_removeButton->setProperty("variant", QStringLiteral("destructive"));
    m_removeButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_removeButton->setCursor(Qt::PointingHandCursor);
    m_removeButton->setEnabled(false);
    connect(m_removeButton, &QPushButton::clicked, this, &DepartmentsPage::onRemoveDepartment);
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
        QStringLiteral("Location"),
        QStringLiteral("Description"),
        QStringLiteral("Doctors"),
        QStringLiteral("Waiting"),
        QStringLiteral("Referrals")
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
    m_table->setColumnWidth(4, 76);
    m_table->setColumnWidth(5, 76);
    m_table->setColumnWidth(6, 82);

    connect(m_table, &QTableWidget::itemSelectionChanged, this, &DepartmentsPage::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onManageNetwork(); });

    tableLayout->addWidget(m_table);
    rootLayout->addWidget(tableCard, 1);
}

bool DepartmentsPage::eventFilter(QObject* watched, QEvent* event)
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

void DepartmentsPage::refresh()
{
    const int previousId = selectedDepartmentId();

    vector<Department*> departments = m_hospital.getAllDepartments();
    std::sort(departments.begin(), departments.end(), [](const Department* a, const Department* b) {
        return a->getDepartmentId() < b->getDepartmentId();
    });

    m_table->setRowCount(static_cast<int>(departments.size()));

    int rowToSelect = -1;
    for (int row = 0; row < static_cast<int>(departments.size()); ++row)
    {
        const Department* dept = departments[row];
        const int deptId = dept->getDepartmentId();

        vector<WaitingAppointmentInfo> urgentList;
        vector<WaitingAppointmentInfo> routineList;
        m_hospital.getUrgentWaitingList(deptId, urgentList);
        m_hospital.getRoutineWaitingList(deptId, routineList);
        const int waitingCount = static_cast<int>(urgentList.size() + routineList.size());

        const int referralCount = static_cast<int>(m_hospital.getConnectedDepartments(deptId).size());

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(deptId));
        idItem->setData(Qt::UserRole, deptId);

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(dept->getName())));
        m_table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(dept->getLocation())));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(dept->getDescription())));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(dept->getDoctorIds().size())));
        m_table->setItem(row, 5, new QTableWidgetItem(QString::number(waitingCount)));
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(referralCount)));

        if (deptId == previousId)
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

void DepartmentsPage::applyFilter()
{
    const QString query = m_searchInput->text().trimmed().toLower();
    const int totalRows = m_table->rowCount();
    int visibleRows = 0;

    for (int row = 0; row < totalRows; ++row)
    {
        const QString idText = m_table->item(row, 0)->text().toLower();
        const QString nameText = m_table->item(row, 1)->text().toLower();
        const QString locText = m_table->item(row, 2)->text().toLower();

        const bool match = query.isEmpty() || idText.contains(query) || nameText.contains(query) || locText.contains(query);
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

    m_countLabel->setText(QStringLiteral("%1 of %2 departments").arg(visibleRows).arg(totalRows));
}

int DepartmentsPage::selectedDepartmentId() const
{
    const QList<QTableWidgetItem*> selected = m_table->selectedItems();
    if (selected.isEmpty())
    {
        return -1;
    }

    const int row = selected.first()->row();
    QTableWidgetItem* idItem = m_table->item(row, 0);
    return idItem ? idItem->data(Qt::UserRole).toInt() : -1;
}

void DepartmentsPage::onSearchChanged()
{
    applyFilter();
}

void DepartmentsPage::onSelectionChanged()
{
    const bool hasSelection = (selectedDepartmentId() > 0);
    m_editButton->setEnabled(hasSelection);
    m_networkButton->setEnabled(hasSelection);
    m_removeButton->setEnabled(hasSelection);
}

void DepartmentsPage::onCreateDepartment()
{
    DepartmentFormDialog dialog(nullptr, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    const int newId = m_hospital.createDepartment(
        dialog.nameValue().toStdString(),
        dialog.descriptionValue().toStdString(),
        dialog.locationValue().toStdString()
    );

    if (newId <= 0)
    {
        QMessageBox::warning(this, QStringLiteral("Creation Failed"), QStringLiteral("Could not create department."));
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

void DepartmentsPage::onEditDepartment()
{
    const int deptId = selectedDepartmentId();
    if (deptId <= 0)
    {
        return;
    }

    Department* dept = m_hospital.findDepartment(deptId);
    if (!dept)
    {
        QMessageBox::warning(this, QStringLiteral("Not Found"), QStringLiteral("Selected department no longer exists."));
        refresh();
        return;
    }

    DepartmentFormDialog dialog(dept, this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    bool ok = true;
    if (!m_hospital.updateDepartmentName(deptId, dialog.nameValue().toStdString())) ok = false;
    if (!m_hospital.updateDepartmentLocation(deptId, dialog.locationValue().toStdString())) ok = false;
    if (!m_hospital.updateDepartmentDescription(deptId, dialog.descriptionValue().toStdString())) ok = false;

    if (!ok)
    {
        QMessageBox::warning(this, QStringLiteral("Update Warning"), QStringLiteral("One or more department updates could not be applied."));
    }

    refresh();
}

void DepartmentsPage::onManageNetwork()
{
    const int deptId = selectedDepartmentId();
    if (deptId <= 0)
    {
        return;
    }

    Department* dept = m_hospital.findDepartment(deptId);
    if (!dept)
    {
        refresh();
        return;
    }

    DepartmentNetworkDialog dialog(m_hospital, *dept, this);
    dialog.exec();
    if (dialog.hasChanges())
    {
        refresh();
    }
}

void DepartmentsPage::onRemoveDepartment()
{
    const int deptId = selectedDepartmentId();
    if (deptId <= 0)
    {
        return;
    }

    Department* dept = m_hospital.findDepartment(deptId);
    if (!dept)
    {
        refresh();
        return;
    }

    const QMessageBox::StandardButton confirm = QMessageBox::question(
        this,
        QStringLiteral("Confirm Department Removal"),
        QStringLiteral("Remove department %1 (ID: %2)?").arg(QString::fromStdString(dept->getName())).arg(deptId),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (confirm != QMessageBox::Yes)
    {
        return;
    }

    if (!m_hospital.removeDepartment(deptId))
    {
        QMessageBox::warning(
            this,
            QStringLiteral("Removal Blocked"),
            QStringLiteral("Cannot remove department ID %1 because it still has registered doctors, existing appointments, or waiting-list entries.").arg(deptId)
        );
        return;
    }

    refresh();
}

