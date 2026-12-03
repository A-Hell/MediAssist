#pragma once

#include <QDate>
#include <QWidget>

class QButtonGroup;
class QGridLayout;
class QLabel;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;
class HospitalSystem;

class AppointmentsCalendarWidget : public QWidget
{
    Q_OBJECT

public:
    enum ViewMode
    {
        MonthMode = 0,
        WeekMode = 1,
        DayMode = 2
    };

    explicit AppointmentsCalendarWidget(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~AppointmentsCalendarWidget() override = default;

    void refresh();

signals:
    void appointmentClicked(int appointmentId);

private slots:
    void onModeChanged(int mode);
    void onPrevClicked();
    void onNextClicked();
    void onTodayClicked();

private:
    void setupUi();
    void renderCurrentView();
    void renderMonthView();
    void renderWeekView();
    void renderDayView();
    QPushButton* createAppointmentChip(int appointmentId, const QString& timeText,
                                       const QString& patientName, const QString& statusText,
                                       const QString& extraLine, QWidget* parent);

    HospitalSystem& m_hospital;
    ViewMode m_mode;
    QDate m_anchorDate;

    QButtonGroup* m_modeGroup;
    QLabel* m_periodLabel;
    QStackedWidget* m_viewStack;

    QWidget* m_monthContainer;
    QGridLayout* m_monthGrid;

    QScrollArea* m_weekScroll;
    QWidget* m_weekContainer;

    QScrollArea* m_dayScroll;
    QWidget* m_dayContainer;
    QVBoxLayout* m_dayLayout;
};

