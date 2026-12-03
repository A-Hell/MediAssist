#include "MainWindow.h"
#include "AppointmentsPage.h"
#include "DataVisualizationPage.h"
#include "DepartmentsPage.h"
#include "DoctorsPage.h"
#include "OverviewPage.h"
#include "PatientsPage.h"
#include "ReportsPage.h"
#include "TriagePage.h"

#include <QApplication>
#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "../../Managers/HospitalSystem.h"

MainWindow::MainWindow(HospitalSystem& hospital, QWidget* parent)
    : QMainWindow(parent)
    , m_hospital(hospital)
    , m_navGroup(nullptr)
    , m_stackedWidget(nullptr)
    , m_overviewPage(nullptr)
    , m_patientsPage(nullptr)
    , m_appointmentsPage(nullptr)
    , m_doctorsPage(nullptr)
    , m_departmentsPage(nullptr)
    , m_reportsPage(nullptr)
    , m_dataVizPage(nullptr)
    , m_triagePage(nullptr)
    , m_pageTitleLabel(nullptr)
    , m_pageSubtitleLabel(nullptr)
    , m_themeToggleButton(nullptr)
{
    (void)m_hospital;

    m_navItems = {
        {
            QStringLiteral("Overview"),
            QStringLiteral("Hospital Operations Summary"),
            QStringLiteral("Central workspace for monitoring hospital activity, active patient flow, and key clinical metrics.")
        },
        {
            QStringLiteral("Patients"),
            QStringLiteral("Patient Registry & Records"),
            QStringLiteral("Workspace for patient registration, demographic lookup, profile updates, and appointment history.")
        },
        {
            QStringLiteral("Triage & Waiting"),
            QStringLiteral("Priority Queues & Check-In"),
            QStringLiteral("Workspace for patient check-in, routine FIFO queues, urgent triage heaps, and doctor assignment.")
        },
        {
            QStringLiteral("Appointments"),
            QStringLiteral("Scheduling & Consultations"),
            QStringLiteral("Workspace for scheduling appointments, editing symptoms or dates, cancellations, and consultations.")
        },
        {
            QStringLiteral("Doctors"),
            QStringLiteral("Medical Staff & Availability"),
            QStringLiteral("Workspace for doctor profiles, availability toggles, department transfers, and active workloads.")
        },
        {
            QStringLiteral("Departments"),
            QStringLiteral("Clinical Units & Referral Graph"),
            QStringLiteral("Workspace for clinical departments, assigned medical staff, and department referral connections.")
        },
        {
            QStringLiteral("Reports"),
            QStringLiteral("Operational Reports & Statistics"),
            QStringLiteral("Workspace for appointment breakdowns, waiting list statistics, and department workload summaries.")
        },
        {
            QStringLiteral("Data Visualization"),
            QStringLiteral("Core DSA Structures & Live Memory Topology"),
            QStringLiteral("Visual inspection of the Hash Table, Appointment BST, Urgent Max-Heap, Routine FIFO Queue, and Referral Graph.")
        }
    };

    setupUi();
    m_themeManager.applyTheme(qApp);
    m_themeToggleButton->setText(m_themeManager.toggleButtonLabel());
    selectPage(0);
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("MediAssist — Healthcare Management System"));
    setWindowIcon(QIcon(QStringLiteral(":/assets/mediassist-app-icon-navy-1024.png")));
    setMinimumSize(960, 620);
    resize(1240, 780);

    QWidget* central = new QWidget(this);
    QHBoxLayout* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    QWidget* sidebar = createSidebar(m_navItems);
    rootLayout->addWidget(sidebar);

    QWidget* mainContainer = new QWidget(central);
    mainContainer->setObjectName(QStringLiteral("mainContainer"));
    mainContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QVBoxLayout* mainLayout = new QVBoxLayout(mainContainer);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    QWidget* header = createHeader();
    mainLayout->addWidget(header);

    QWidget* contentArea = new QWidget(mainContainer);
    contentArea->setObjectName(QStringLiteral("contentArea"));
    contentArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QVBoxLayout* contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(28, 24, 28, 24);
    contentLayout->setSpacing(0);

    m_stackedWidget = new QStackedWidget(contentArea);
    m_stackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    for (int i = 0; i < m_navItems.size(); ++i)
    {
        if (i == 0)
        {
            m_overviewPage = new OverviewPage(m_hospital, m_stackedWidget);
            connect(m_overviewPage, &OverviewPage::navigateRequested, this, &MainWindow::selectPage);
            connect(m_overviewPage, &OverviewPage::bookAppointmentRequested, this, [this]() {
                if (m_appointmentsPage) m_appointmentsPage->onBookAppointment();
                if (m_overviewPage) m_overviewPage->refresh();
            });
            connect(m_overviewPage, &OverviewPage::registerPatientRequested, this, [this]() {
                if (m_patientsPage) m_patientsPage->onRegisterPatient();
                if (m_overviewPage) m_overviewPage->refresh();
            });
            connect(m_overviewPage, &OverviewPage::checkInPatientRequested, this, [this]() {
                if (m_triagePage) m_triagePage->onCheckInAppointment();
                if (m_overviewPage) m_overviewPage->refresh();
            });
            connect(m_overviewPage, &OverviewPage::registerDoctorRequested, this, [this]() {
                if (m_doctorsPage) m_doctorsPage->onRegisterDoctor();
                if (m_overviewPage) m_overviewPage->refresh();
            });
            m_stackedWidget->addWidget(m_overviewPage);
        }
        else if (i == 1)
        {
            m_patientsPage = new PatientsPage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_patientsPage);
        }
        else if (i == 2)
        {
            m_triagePage = new TriagePage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_triagePage);
        }
        else if (i == 3)
        {
            m_appointmentsPage = new AppointmentsPage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_appointmentsPage);
        }
        else if (i == 4)
        {
            m_doctorsPage = new DoctorsPage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_doctorsPage);
        }
        else if (i == 5)
        {
            m_departmentsPage = new DepartmentsPage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_departmentsPage);
        }
        else if (i == 6)
        {
            m_reportsPage = new ReportsPage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_reportsPage);
        }
        else if (i == 7)
        {
            m_dataVizPage = new DataVisualizationPage(m_hospital, m_stackedWidget);
            m_stackedWidget->addWidget(m_dataVizPage);
        }
        else
        {
            m_stackedWidget->addWidget(createPlaceholderPage(m_navItems[i]));
        }
    }

    contentLayout->addWidget(m_stackedWidget);
    mainLayout->addWidget(contentArea, 1);

    rootLayout->addWidget(mainContainer, 1);
    setCentralWidget(central);
}

QWidget* MainWindow::createSidebar(const QVector<NavItem>& items)
{
    QFrame* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(240);
    sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 22, 18, 18);
    sidebarLayout->setSpacing(6);

    QLabel* brandTitle = new QLabel(sidebar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));
    QPixmap lockupPixmap(QStringLiteral(":/assets/mediassist-lockup-white.png"));
    if (!lockupPixmap.isNull())
    {
        QPixmap scaledLockup = lockupPixmap.scaledToWidth(344, Qt::SmoothTransformation);
        scaledLockup.setDevicePixelRatio(2.0);
        brandTitle->setPixmap(scaledLockup);
        brandTitle->setAccessibleName(QStringLiteral("MediAssist"));
    }
    else
    {
        brandTitle->setText(QStringLiteral("MediAssist"));
    }
    sidebarLayout->addWidget(brandTitle);

    QLabel* brandSubtitle = new QLabel(QStringLiteral("Healthcare Management"), sidebar);
    brandSubtitle->setObjectName(QStringLiteral("brandSubtitle"));
    sidebarLayout->addWidget(brandSubtitle);

    sidebarLayout->addSpacing(12);

    QFrame* divider = new QFrame(sidebar);
    divider->setObjectName(QStringLiteral("sidebarDivider"));
    divider->setFrameShape(QFrame::HLine);
    sidebarLayout->addWidget(divider);

    sidebarLayout->addSpacing(12);

    QLabel* sectionLabel = new QLabel(QStringLiteral("NAVIGATION"), sidebar);
    sectionLabel->setObjectName(QStringLiteral("sidebarSectionLabel"));
    sidebarLayout->addWidget(sectionLabel);

    sidebarLayout->addSpacing(4);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    const int coreNavCount = std::min(7, static_cast<int>(items.size()));
    for (int i = 0; i < coreNavCount; ++i)
    {
        // Escape '&' so QPushButton displays a literal ampersand rather than a mnemonic shortcut
        QString buttonLabel = items[i].title;
        buttonLabel.replace(QStringLiteral("&"), QStringLiteral("&&"));

        QPushButton* button = new QPushButton(buttonLabel, sidebar);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(40);
        m_navGroup->addButton(button, i);
        sidebarLayout->addWidget(button);
    }

    sidebarLayout->addStretch(1);

    if (items.size() > 7)
    {
        QFrame* vizDivider = new QFrame(sidebar);
        vizDivider->setObjectName(QStringLiteral("sidebarDivider"));
        vizDivider->setFrameShape(QFrame::HLine);
        sidebarLayout->addWidget(vizDivider);

        sidebarLayout->addSpacing(8);

        QLabel* vizSectionLabel = new QLabel(QStringLiteral("DATA VISUALIZATION"), sidebar);
        vizSectionLabel->setObjectName(QStringLiteral("sidebarSectionLabel"));
        sidebarLayout->addWidget(vizSectionLabel);

        sidebarLayout->addSpacing(4);

        QPushButton* vizButton = new QPushButton(QStringLiteral("Core DSA Models"), sidebar);
        vizButton->setObjectName(QStringLiteral("navButton"));
        vizButton->setCheckable(true);
        vizButton->setCursor(Qt::PointingHandCursor);
        vizButton->setMinimumHeight(40);
        m_navGroup->addButton(vizButton, 7);
        sidebarLayout->addWidget(vizButton);

        sidebarLayout->addSpacing(10);
    }

    connect(m_navGroup, &QButtonGroup::idClicked, this, &MainWindow::onNavigationClicked);

    QLabel* footerLabel = new QLabel(QStringLiteral("Clinical Desktop Shell"), sidebar);
    footerLabel->setObjectName(QStringLiteral("sidebarFooter"));
    sidebarLayout->addWidget(footerLabel);

    return sidebar;
}

QWidget* MainWindow::createHeader()
{
    QFrame* headerBar = new QFrame(this);
    headerBar->setObjectName(QStringLiteral("headerBar"));
    headerBar->setFixedHeight(72);
    headerBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QHBoxLayout* headerLayout = new QHBoxLayout(headerBar);
    headerLayout->setContentsMargins(28, 12, 28, 12);
    headerLayout->setSpacing(16);

    QVBoxLayout* titleLayout = new QVBoxLayout();
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(2);

    m_pageTitleLabel = new QLabel(QStringLiteral("Overview"), headerBar);
    m_pageTitleLabel->setObjectName(QStringLiteral("pageTitleLabel"));
    titleLayout->addWidget(m_pageTitleLabel);

    m_pageSubtitleLabel = new QLabel(QStringLiteral("Hospital Operations Summary"), headerBar);
    m_pageSubtitleLabel->setObjectName(QStringLiteral("pageSubtitleLabel"));
    titleLayout->addWidget(m_pageSubtitleLabel);

    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch(1);

    m_themeToggleButton = new QPushButton(m_themeManager.toggleButtonLabel(), headerBar);
    m_themeToggleButton->setObjectName(QStringLiteral("themeToggleButton"));
    m_themeToggleButton->setCursor(Qt::PointingHandCursor);
    m_themeToggleButton->setMinimumWidth(168);
    connect(m_themeToggleButton, &QPushButton::clicked, this, &MainWindow::onThemeToggled);
    headerLayout->addWidget(m_themeToggleButton);

    return headerBar;
}

QWidget* MainWindow::createPlaceholderPage(const NavItem& item)
{
    QWidget* page = new QWidget(m_stackedWidget);
    page->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QVBoxLayout* pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(16);

    QFrame* card = new QFrame(page);
    card->setObjectName(QStringLiteral("placeholderCard"));
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 24, 28, 24);
    cardLayout->setSpacing(12);

    QHBoxLayout* cardHeaderLayout = new QHBoxLayout();
    cardHeaderLayout->setContentsMargins(0, 0, 0, 0);
    cardHeaderLayout->setSpacing(12);

    // Use the section subtitle as the card heading so the top header page title is not repeated
    QLabel* cardTitle = new QLabel(item.subtitle, card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    cardHeaderLayout->addWidget(cardTitle);
    cardHeaderLayout->addStretch(1);

    QLabel* badge = new QLabel(QStringLiteral("Module Ready"), card);
    badge->setObjectName(QStringLiteral("statusBadge"));
    cardHeaderLayout->addWidget(badge);

    cardLayout->addLayout(cardHeaderLayout);

    QFrame* cardDivider = new QFrame(card);
    cardDivider->setObjectName(QStringLiteral("cardDivider"));
    cardDivider->setFrameShape(QFrame::HLine);
    cardLayout->addWidget(cardDivider);

    QLabel* cardDescription = new QLabel(item.description, card);
    cardDescription->setObjectName(QStringLiteral("cardDescription"));
    cardDescription->setWordWrap(true);
    cardLayout->addWidget(cardDescription);

    QLabel* cardNote = new QLabel(
        QStringLiteral("This view is a layout placeholder for upcoming module controls."),
        card
    );
    cardNote->setObjectName(QStringLiteral("cardNote"));
    cardNote->setWordWrap(true);
    cardLayout->addWidget(cardNote);

    pageLayout->addWidget(card);
    pageLayout->addStretch(1);

    return page;
}

void MainWindow::selectPage(int index)
{
    if (index < 0 || index >= m_navItems.size())
    {
        return;
    }

    if (QAbstractButton* button = m_navGroup->button(index))
    {
        button->setChecked(true);
    }

    m_stackedWidget->setCurrentIndex(index);
    m_pageTitleLabel->setText(m_navItems[index].title);
    m_pageSubtitleLabel->setText(m_navItems[index].subtitle);

    if (index == 0 && m_overviewPage)
    {
        m_overviewPage->refresh();
    }
    else if (index == 1 && m_patientsPage)
    {
        m_patientsPage->refresh();
    }
    else if (index == 2 && m_triagePage)
    {
        m_triagePage->refresh();
    }
    else if (index == 3 && m_appointmentsPage)
    {
        m_appointmentsPage->refresh();
    }
    else if (index == 4 && m_doctorsPage)
    {
        m_doctorsPage->refresh();
    }
    else if (index == 5 && m_departmentsPage)
    {
        m_departmentsPage->refresh();
    }
    else if (index == 6 && m_reportsPage)
    {
        m_reportsPage->refresh();
    }
    else if (index == 7 && m_dataVizPage)
    {
        m_dataVizPage->refresh();
    }
}

void MainWindow::onNavigationClicked(int index)
{
    selectPage(index);
}

void MainWindow::onThemeToggled()
{
    m_themeManager.toggleTheme();
    m_themeManager.applyTheme(qApp);
    m_themeToggleButton->setText(m_themeManager.toggleButtonLabel());

    if (m_stackedWidget && m_stackedWidget->currentIndex() == 0 && m_overviewPage)
    {
        m_overviewPage->refresh();
    }
    else if (m_stackedWidget && m_stackedWidget->currentIndex() == 2 && m_triagePage)
    {
        m_triagePage->refresh();
    }
    else if (m_stackedWidget && m_stackedWidget->currentIndex() == 3 && m_appointmentsPage)
    {
        m_appointmentsPage->refresh();
    }
    else if (m_stackedWidget && m_stackedWidget->currentIndex() == 4 && m_doctorsPage)
    {
        m_doctorsPage->refresh();
    }
    else if (m_stackedWidget && m_stackedWidget->currentIndex() == 5 && m_departmentsPage)
    {
        m_departmentsPage->refresh();
    }
    else if (m_stackedWidget && m_stackedWidget->currentIndex() == 6 && m_reportsPage)
    {
        m_reportsPage->refresh();
    }
    else if (m_stackedWidget && m_stackedWidget->currentIndex() == 7 && m_dataVizPage)
    {
        m_dataVizPage->refresh();
    }
}
