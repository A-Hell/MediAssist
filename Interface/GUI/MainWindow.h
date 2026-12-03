#pragma once

#include <QMainWindow>
#include <QString>
#include <QVector>

#include "ThemeManager.h"

class QButtonGroup;
class QLabel;
class QPushButton;
class QStackedWidget;
class QWidget;
class HospitalSystem;
class AppointmentsPage;
class DataVisualizationPage;
class DepartmentsPage;
class DoctorsPage;
class OverviewPage;
class PatientsPage;
class ReportsPage;
class TriagePage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onNavigationClicked(int index);
    void onThemeToggled();

private:
    struct NavItem
    {
        QString title;
        QString subtitle;
        QString description;
    };

    void setupUi();
    QWidget* createSidebar(const QVector<NavItem>& items);
    QWidget* createHeader();
    QWidget* createPlaceholderPage(const NavItem& item);
    void selectPage(int index);

    HospitalSystem& m_hospital;
    ThemeManager m_themeManager;

    QButtonGroup* m_navGroup;
    QStackedWidget* m_stackedWidget;
    OverviewPage* m_overviewPage;
    PatientsPage* m_patientsPage;
    AppointmentsPage* m_appointmentsPage;
    DoctorsPage* m_doctorsPage;
    DepartmentsPage* m_departmentsPage;
    ReportsPage* m_reportsPage;
    DataVisualizationPage* m_dataVizPage;
    TriagePage* m_triagePage;
    QLabel* m_pageTitleLabel;
    QLabel* m_pageSubtitleLabel;
    QPushButton* m_themeToggleButton;
    QVector<NavItem> m_navItems;
};

