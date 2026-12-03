#include "AppointmentsCalendarWidget.h"

#include <algorithm>
#include <map>
#include <vector>

#include <QApplication>
#include <QButtonGroup>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "../../Managers/HospitalSystem.h"

namespace
{
void clearLayout(QLayout* layout)
{
    if (!layout)
    {
        return;
    }

    while (QLayoutItem* item = layout->takeAt(0))
    {
        if (QLayout* childLayout = item->layout())
        {
            clearLayout(childLayout);
            delete childLayout;
        }
        if (QWidget* w = item->widget())
        {
            w->hide();
            w->deleteLater();
        }
        delete item;
    }
}

QString statusAccentHex(const std::string& status, bool isDark)
{
    if (status == "Completed") return isDark ? QStringLiteral("#68D391") : QStringLiteral("#2F855A");
    if (status == "Assigned") return isDark ? QStringLiteral("#63B3ED") : QStringLiteral("#2B6CB0");
    if (status == "Waiting") return isDark ? QStringLiteral("#F6AD55") : QStringLiteral("#C05621");
    if (status == "Cancelled") return isDark ? QStringLiteral("#FC8181") : QStringLiteral("#C53030");
    return isDark ? QStringLiteral("#F6E05E") : QStringLiteral("#B7791F"); // Scheduled
}
} // namespace

AppointmentsCalendarWidget::AppointmentsCalendarWidget(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_mode(MonthMode)
    , m_anchorDate(QDate::currentDate())
    , m_modeGroup(nullptr)
    , m_periodLabel(nullptr)
    , m_viewStack(nullptr)
    , m_monthContainer(nullptr)
    , m_monthGrid(nullptr)
    , m_weekScroll(nullptr)
    , m_weekContainer(nullptr)
    , m_dayScroll(nullptr)
    , m_dayContainer(nullptr)
    , m_dayLayout(nullptr)
{
    setupUi();
    refresh();
}

void AppointmentsCalendarWidget::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(12);

    // Calendar navigation & Month/Week/Day header
    QHBoxLayout* navRow = new QHBoxLayout();
    navRow->setSpacing(8);

    QPushButton* prevBtn = new QPushButton(QStringLiteral("<"), this);
    prevBtn->setProperty("variant", QStringLiteral("secondary"));
    prevBtn->setCursor(Qt::PointingHandCursor);
    connect(prevBtn, &QPushButton::clicked, this, &AppointmentsCalendarWidget::onPrevClicked);
    navRow->addWidget(prevBtn);

    QPushButton* todayBtn = new QPushButton(QStringLiteral("Today"), this);
    todayBtn->setProperty("variant", QStringLiteral("secondary"));
    todayBtn->setCursor(Qt::PointingHandCursor);
    connect(todayBtn, &QPushButton::clicked, this, &AppointmentsCalendarWidget::onTodayClicked);
    navRow->addWidget(todayBtn);

    QPushButton* nextBtn = new QPushButton(QStringLiteral(">"), this);
    nextBtn->setProperty("variant", QStringLiteral("secondary"));
    nextBtn->setCursor(Qt::PointingHandCursor);
    connect(nextBtn, &QPushButton::clicked, this, &AppointmentsCalendarWidget::onNextClicked);
    navRow->addWidget(nextBtn);

    navRow->addSpacing(8);

    m_periodLabel = new QLabel(this);
    m_periodLabel->setObjectName(QStringLiteral("cardTitle"));
    navRow->addWidget(m_periodLabel, 1);

    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->setExclusive(true);

    const QStringList modeLabels = {
        QStringLiteral("Month"),
        QStringLiteral("Week"),
        QStringLiteral("Day")
    };
    for (int i = 0; i < modeLabels.size(); ++i)
    {
        QPushButton* btn = new QPushButton(modeLabels[i], this);
        btn->setObjectName(QStringLiteral("deptTabButton"));
        btn->setCheckable(true);
        btn->setChecked(i == 0);
        btn->setCursor(Qt::PointingHandCursor);
        m_modeGroup->addButton(btn, i);
        navRow->addWidget(btn);
    }
    connect(m_modeGroup, &QButtonGroup::idClicked, this, &AppointmentsCalendarWidget::onModeChanged);

    rootLayout->addLayout(navRow);

    // Stacked views: Month / Week / Day
    m_viewStack = new QStackedWidget(this);

    // 0: Month View
    m_monthContainer = new QWidget(m_viewStack);
    m_monthGrid = new QGridLayout(m_monthContainer);
    m_monthGrid->setContentsMargins(0, 0, 0, 0);
    m_monthGrid->setSpacing(6);
    m_viewStack->addWidget(m_monthContainer);

    // 1: Week View
    m_weekScroll = new QScrollArea(m_viewStack);
    m_weekScroll->setWidgetResizable(true);
    m_weekScroll->setFrameShape(QFrame::NoFrame);
    m_weekScroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
    m_weekScroll->viewport()->setAutoFillBackground(false);
    m_weekContainer = new QWidget(m_weekScroll);
    m_weekContainer->setStyleSheet(QStringLiteral("background: transparent;"));
    m_weekScroll->setWidget(m_weekContainer);
    m_viewStack->addWidget(m_weekScroll);

    // 2: Day View
    m_dayScroll = new QScrollArea(m_viewStack);
    m_dayScroll->setWidgetResizable(true);
    m_dayScroll->setFrameShape(QFrame::NoFrame);
    m_dayScroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
    m_dayScroll->viewport()->setAutoFillBackground(false);
    m_dayContainer = new QWidget(m_dayScroll);
    m_dayContainer->setStyleSheet(QStringLiteral("background: transparent;"));
    m_dayLayout = new QVBoxLayout(m_dayContainer);
    m_dayLayout->setContentsMargins(2, 2, 2, 2);
    m_dayLayout->setSpacing(8);
    m_dayScroll->setWidget(m_dayContainer);
    m_viewStack->addWidget(m_dayScroll);

    rootLayout->addWidget(m_viewStack, 1);
}

void AppointmentsCalendarWidget::refresh()
{
    renderCurrentView();
}

void AppointmentsCalendarWidget::onModeChanged(int mode)
{
    m_mode = static_cast<ViewMode>(mode);
    m_viewStack->setCurrentIndex(mode);
    renderCurrentView();
}

void AppointmentsCalendarWidget::onPrevClicked()
{
    if (m_mode == MonthMode) m_anchorDate = m_anchorDate.addMonths(-1);
    else if (m_mode == WeekMode) m_anchorDate = m_anchorDate.addDays(-7);
    else m_anchorDate = m_anchorDate.addDays(-1);
    renderCurrentView();
}

void AppointmentsCalendarWidget::onNextClicked()
{
    if (m_mode == MonthMode) m_anchorDate = m_anchorDate.addMonths(1);
    else if (m_mode == WeekMode) m_anchorDate = m_anchorDate.addDays(7);
    else m_anchorDate = m_anchorDate.addDays(1);
    renderCurrentView();
}

void AppointmentsCalendarWidget::onTodayClicked()
{
    m_anchorDate = QDate::currentDate();
    renderCurrentView();
}

QPushButton* AppointmentsCalendarWidget::createAppointmentChip(
    int appointmentId,
    const QString& timeText,
    const QString& patientName,
    const QString& statusText,
    const QString& extraLine,
    QWidget* parent)
{
    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();
    const QString accent = statusAccentHex(statusText.toStdString(), isDark);
    const QString cardBg = isDark ? QStringLiteral("#1E293B") : QStringLiteral("#F1F5F9");
    const QString hoverBg = isDark ? QStringLiteral("#293548") : QStringLiteral("#E2E8F0");
    const QString textCol = isDark ? QStringLiteral("#E2E8F0") : QStringLiteral("#0F172A");

    QString label = QStringLiteral("#%1  %2  %3 (%4)")
        .arg(appointmentId)
        .arg(timeText)
        .arg(patientName)
        .arg(statusText);
    if (!extraLine.isEmpty())
    {
        label += QStringLiteral("\n") + extraLine;
    }

    QPushButton* chip = new QPushButton(label, parent);
    chip->setCursor(Qt::PointingHandCursor);
    chip->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  text-align: left;"
        "  padding: 5px 8px;"
        "  border-radius: 6px;"
        "  border: 1px solid transparent;"
        "  border-left: 3px solid %1;"
        "  background-color: %2;"
        "  color: %3;"
        "  font-size: 11px;"
        "  font-weight: 500;"
        "}"
        "QPushButton:hover {"
        "  background-color: %4;"
        "}"
    ).arg(accent, cardBg, textCol, hoverBg));

    connect(chip, &QPushButton::clicked, this, [this, appointmentId]() {
        emit appointmentClicked(appointmentId);
    });
    return chip;
}

void AppointmentsCalendarWidget::renderCurrentView()
{
    if (m_mode == MonthMode) renderMonthView();
    else if (m_mode == WeekMode) renderWeekView();
    else renderDayView();
}

void AppointmentsCalendarWidget::renderMonthView()
{
    clearLayout(m_monthGrid);

    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();
    const QDate today = QDate::currentDate();
    const QDate firstOfMonth(m_anchorDate.year(), m_anchorDate.month(), 1);
    m_periodLabel->setText(firstOfMonth.toString(QStringLiteral("MMMM yyyy")));

    // Group appointments by YYYY-MM-DD
    std::map<QString, std::vector<Appointment>> byDate;
    for (const Appointment& appt : m_hospital.getAllAppointments())
    {
        byDate[QString::fromStdString(appt.getAppointmentDate())].push_back(appt);
    }
    for (auto& kv : byDate)
    {
        std::sort(kv.second.begin(), kv.second.end(), [](const Appointment& a, const Appointment& b) {
            if (a.getAppointmentTime() != b.getAppointmentTime())
                return a.getAppointmentTime() < b.getAppointmentTime();
            return a.getAppointmentID() < b.getAppointmentID();
        });
    }

    const QStringList dayNames = {
        QStringLiteral("Mon"), QStringLiteral("Tue"), QStringLiteral("Wed"),
        QStringLiteral("Thu"), QStringLiteral("Fri"), QStringLiteral("Sat"), QStringLiteral("Sun")
    };
    for (int col = 0; col < 7; ++col)
    {
        QLabel* hdr = new QLabel(dayNames[col], m_monthContainer);
        hdr->setObjectName(QStringLiteral("cardDescription"));
        hdr->setAlignment(Qt::AlignCenter);
        m_monthGrid->addWidget(hdr, 0, col);
        m_monthGrid->setColumnStretch(col, 1);
    }

    const int offsetDays = firstOfMonth.dayOfWeek() - 1; // Mon=1 -> 0
    QDate cellDate = firstOfMonth.addDays(-offsetDays);

    const QString cellBorder = isDark ? QStringLiteral("#2D3E52") : QStringLiteral("#E2E8F0");
    const QString todayBorder = isDark ? QStringLiteral("#2DD4BF") : QStringLiteral("#0D9488");
    const QString cellBg = isDark ? QStringLiteral("#131B26") : QStringLiteral("#FFFFFF");
    const QString mutedBg = isDark ? QStringLiteral("#0F172A") : QStringLiteral("#F8FAFC");

    for (int row = 1; row <= 6; ++row)
    {
        m_monthGrid->setRowStretch(row, 1);
        for (int col = 0; col < 7; ++col)
        {
            const bool inMonth = (cellDate.month() == m_anchorDate.month());
            const bool isToday = (cellDate == today);

            QFrame* cell = new QFrame(m_monthContainer);
            cell->setStyleSheet(QStringLiteral(
                "QFrame { background-color: %1; border: 1px solid %2; border-radius: 6px; }"
            ).arg(inMonth ? cellBg : mutedBg, isToday ? todayBorder : cellBorder));

            QVBoxLayout* cellLayout = new QVBoxLayout(cell);
            cellLayout->setContentsMargins(6, 5, 6, 5);
            cellLayout->setSpacing(4);

            QPushButton* dayBtn = new QPushButton(QString::number(cellDate.day()), cell);
            dayBtn->setCursor(Qt::PointingHandCursor);
            dayBtn->setStyleSheet(QStringLiteral(
                "QPushButton { border: none; background: transparent; text-align: left; font-weight: %1; color: %2; padding: 0; font-size: 12px; }"
            ).arg(isToday ? QStringLiteral("700") : QStringLiteral("600"),
                  isToday ? todayBorder : (inMonth ? (isDark ? QStringLiteral("#E2E8F0") : QStringLiteral("#0F172A"))
                                                   : (isDark ? QStringLiteral("#64748B") : QStringLiteral("#94A3B8")))));
            const QDate targetDate = cellDate;
            connect(dayBtn, &QPushButton::clicked, this, [this, targetDate]() {
                m_anchorDate = targetDate;
                if (QAbstractButton* dayTab = m_modeGroup->button(DayMode))
                {
                    dayTab->setChecked(true);
                }
                onModeChanged(DayMode);
            });
            cellLayout->addWidget(dayBtn);

            const QString key = cellDate.toString(QStringLiteral("yyyy-MM-dd"));
            const auto it = byDate.find(key);
            if (it != byDate.end())
            {
                const int total = static_cast<int>(it->second.size());
                const int visibleCount = (total > 3) ? 2 : total;
                for (int i = 0; i < visibleCount; ++i)
                {
                    const Appointment& appt = it->second[i];
                    QString patientName = QStringLiteral("Patient #%1").arg(appt.getPatientID());
                    if (const Patient* p = m_hospital.findPatient(appt.getPatientID()))
                    {
                        patientName = QString::fromStdString(p->getName());
                    }
                    cellLayout->addWidget(createAppointmentChip(
                        appt.getAppointmentID(),
                        QString::fromStdString(appt.getAppointmentTime()),
                        patientName,
                        QString::fromStdString(appt.getStatus()),
                        QString(),
                        cell
                    ));
                }
                if (total > 3)
                {
                    QLabel* moreLbl = new QLabel(QStringLiteral("+%1 more").arg(total - visibleCount), cell);
                    moreLbl->setObjectName(QStringLiteral("cardNote"));
                    moreLbl->setStyleSheet(QStringLiteral("border: none;"));
                    cellLayout->addWidget(moreLbl);
                }
            }

            cellLayout->addStretch(1);
            m_monthGrid->addWidget(cell, row, col);
            cellDate = cellDate.addDays(1);
        }
    }
}

void AppointmentsCalendarWidget::renderWeekView()
{
    if (m_weekContainer->layout())
    {
        clearLayout(m_weekContainer->layout());
        delete m_weekContainer->layout();
    }

    const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();
    const QDate today = QDate::currentDate();
    const QDate weekStart = m_anchorDate.addDays(-(m_anchorDate.dayOfWeek() - 1));
    const QDate weekEnd = weekStart.addDays(6);
    m_periodLabel->setText(QStringLiteral("%1 – %2")
        .arg(weekStart.toString(QStringLiteral("MMM d")))
        .arg(weekEnd.toString(QStringLiteral("MMM d, yyyy"))));

    std::map<QString, std::vector<Appointment>> byDate;
    for (const Appointment& appt : m_hospital.getAllAppointments())
    {
        byDate[QString::fromStdString(appt.getAppointmentDate())].push_back(appt);
    }
    for (auto& kv : byDate)
    {
        std::sort(kv.second.begin(), kv.second.end(), [](const Appointment& a, const Appointment& b) {
            if (a.getAppointmentTime() != b.getAppointmentTime())
                return a.getAppointmentTime() < b.getAppointmentTime();
            return a.getAppointmentID() < b.getAppointmentID();
        });
    }

    QHBoxLayout* colsLayout = new QHBoxLayout(m_weekContainer);
    colsLayout->setContentsMargins(2, 2, 2, 2);
    colsLayout->setSpacing(8);

    const QString cellBorder = isDark ? QStringLiteral("#2D3E52") : QStringLiteral("#E2E8F0");
    const QString todayBorder = isDark ? QStringLiteral("#2DD4BF") : QStringLiteral("#0D9488");
    const QString cellBg = isDark ? QStringLiteral("#131B26") : QStringLiteral("#FFFFFF");

    for (int i = 0; i < 7; ++i)
    {
        const QDate d = weekStart.addDays(i);
        const bool isToday = (d == today);

        QFrame* colCard = new QFrame(m_weekContainer);
        colCard->setStyleSheet(QStringLiteral(
            "QFrame { background-color: %1; border: 1px solid %2; border-radius: 8px; }"
        ).arg(cellBg, isToday ? todayBorder : cellBorder));

        QVBoxLayout* colLayout = new QVBoxLayout(colCard);
        colLayout->setContentsMargins(8, 8, 8, 8);
        colLayout->setSpacing(6);

        QLabel* dayHeader = new QLabel(d.toString(QStringLiteral("ddd, MMM d")), colCard);
        dayHeader->setObjectName(QStringLiteral("cardTitle"));
        dayHeader->setStyleSheet(QStringLiteral("border: none; font-size: 12px;"));
        colLayout->addWidget(dayHeader);

        const QString key = d.toString(QStringLiteral("yyyy-MM-dd"));
        const auto it = byDate.find(key);
        if (it != byDate.end())
        {
            for (const Appointment& appt : it->second)
            {
                QString patientName = QStringLiteral("Patient #%1").arg(appt.getPatientID());
                if (const Patient* p = m_hospital.findPatient(appt.getPatientID()))
                {
                    patientName = QString::fromStdString(p->getName());
                }
                QString deptName = QStringLiteral("Dept #%1").arg(appt.getDepartmentID());
                if (Department* dept = m_hospital.findDepartment(appt.getDepartmentID()))
                {
                    deptName = QString::fromStdString(dept->getName());
                }
                colLayout->addWidget(createAppointmentChip(
                    appt.getAppointmentID(),
                    QString::fromStdString(appt.getAppointmentTime()),
                    patientName,
                    QString::fromStdString(appt.getStatus()),
                    deptName,
                    colCard
                ));
            }
        }
        else
        {
            QLabel* emptyLbl = new QLabel(QStringLiteral("No appointments"), colCard);
            emptyLbl->setObjectName(QStringLiteral("cardNote"));
            emptyLbl->setStyleSheet(QStringLiteral("border: none;"));
            colLayout->addWidget(emptyLbl);
        }

        colLayout->addStretch(1);
        colsLayout->addWidget(colCard, 1);
    }
}

void AppointmentsCalendarWidget::renderDayView()
{
    clearLayout(m_dayLayout);

    m_periodLabel->setText(m_anchorDate.toString(QStringLiteral("dddd, MMMM d, yyyy")));
    const QString key = m_anchorDate.toString(QStringLiteral("yyyy-MM-dd"));

    std::vector<Appointment> dayAppts;
    for (const Appointment& appt : m_hospital.getAllAppointments())
    {
        if (QString::fromStdString(appt.getAppointmentDate()) == key)
        {
            dayAppts.push_back(appt);
        }
    }

    std::sort(dayAppts.begin(), dayAppts.end(), [](const Appointment& a, const Appointment& b) {
        if (a.getAppointmentTime() != b.getAppointmentTime())
            return a.getAppointmentTime() < b.getAppointmentTime();
        return a.getAppointmentID() < b.getAppointmentID();
    });

    if (dayAppts.empty())
    {
        QLabel* emptyLbl = new QLabel(QStringLiteral("No appointments scheduled for %1.").arg(key), m_dayContainer);
        emptyLbl->setObjectName(QStringLiteral("cardDescription"));
        emptyLbl->setAlignment(Qt::AlignCenter);
        m_dayLayout->addWidget(emptyLbl, 1);
        return;
    }

    for (const Appointment& appt : dayAppts)
    {
        QString patientName = QStringLiteral("Patient #%1").arg(appt.getPatientID());
        if (const Patient* p = m_hospital.findPatient(appt.getPatientID()))
        {
            patientName = QString::fromStdString(p->getName());
        }

        QString deptName = QStringLiteral("Dept #%1").arg(appt.getDepartmentID());
        if (Department* dept = m_hospital.findDepartment(appt.getDepartmentID()))
        {
            deptName = QString::fromStdString(dept->getName());
        }

        QString docText = QStringLiteral("Unassigned");
        if (appt.hasAssignedDoctor())
        {
            if (Doctor* doc = m_hospital.findDoctor(appt.getDoctorID()))
            {
                docText = QString::fromStdString(doc->getName());
            }
            else
            {
                docText = QStringLiteral("Doctor #%1").arg(appt.getDoctorID());
            }
        }

        m_dayLayout->addWidget(createAppointmentChip(
            appt.getAppointmentID(),
            QString::fromStdString(appt.getAppointmentTime()),
            patientName,
            QString::fromStdString(appt.getStatus()),
            QStringLiteral("Department: %1   ·   Doctor: %2").arg(deptName, docText),
            m_dayContainer
        ));
    }

    m_dayLayout->addStretch(1);
}

