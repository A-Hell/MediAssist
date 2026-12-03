#include "ThemeManager.h"

#include <QApplication>
#include <QFont>
#include <QStyleFactory>
#include <QWidget>

ThemeManager::ThemeManager()
    : m_currentTheme(Theme::ClinicalLight)
    , m_initialized(false)
    , m_lightStyleSheet(buildStyleSheet(Theme::ClinicalLight))
    , m_darkStyleSheet(buildStyleSheet(Theme::ClinicalDark))
{
}

ThemeManager::Theme ThemeManager::currentTheme() const
{
    return m_currentTheme;
}

bool ThemeManager::isDarkTheme() const
{
    return m_currentTheme == Theme::ClinicalDark;
}

void ThemeManager::setTheme(Theme theme)
{
    m_currentTheme = theme;
}

void ThemeManager::toggleTheme()
{
    m_currentTheme = (m_currentTheme == Theme::ClinicalLight)
        ? Theme::ClinicalDark
        : Theme::ClinicalLight;
}

void ThemeManager::applyTheme(QApplication* app)
{
    if (!app)
    {
        return;
    }

    // Apply Fusion style and base font once at startup so theme toggles do not re-broadcast font/native-style resets
    if (!m_initialized)
    {
        if (QStyle* fusionStyle = QStyleFactory::create(QStringLiteral("Fusion")))
        {
            app->setStyle(fusionStyle);
        }
        app->setFont(QFont(QStringLiteral("Segoe UI"), 10));
        m_initialized = true;
    }

    const QString& targetStyleSheet = isDarkTheme() ? m_darkStyleSheet : m_lightStyleSheet;

    const QWidgetList topLevelWidgets = app->topLevelWidgets();
    for (QWidget* widget : topLevelWidgets)
    {
        widget->setUpdatesEnabled(false);
    }

    app->setStyleSheet(targetStyleSheet);

    for (QWidget* widget : topLevelWidgets)
    {
        widget->setUpdatesEnabled(true);
        widget->update();
    }
}

QString ThemeManager::toggleButtonLabel() const
{
    return isDarkTheme()
        ? QStringLiteral("Switch to Light Mode")
        : QStringLiteral("Switch to Dark Mode");
}

QString ThemeManager::buildStyleSheet(Theme theme) const
{
    const bool dark = (theme == Theme::ClinicalDark);

    // Core design tokens
    const QString navy = QStringLiteral("#17324D");
    const QString teal = QStringLiteral("#159A9C");
    const QString tealHover = QStringLiteral("#128385");
    const QString tealPressed = QStringLiteral("#0F6C6E");

    const QString windowBg = dark ? QStringLiteral("#111B27") : QStringLiteral("#F4F7FA");
    const QString surfaceBg = dark ? QStringLiteral("#1C2A39") : QStringLiteral("#FFFFFF");
    const QString surfaceAltBg = dark ? QStringLiteral("#233447") : QStringLiteral("#EEF3F8");
    const QString borderColor = dark ? QStringLiteral("#2B3D52") : QStringLiteral("#DCE4EC");
    const QString dividerColor = dark ? QStringLiteral("#3A516B") : QStringLiteral("#CBD6E2");
    const QString upArrowIcon = dark ? QStringLiteral(":/assets/chevron-up-dark.png") : QStringLiteral(":/assets/chevron-up-light.png");
    const QString downArrowIcon = dark ? QStringLiteral(":/assets/chevron-down-dark.png") : QStringLiteral(":/assets/chevron-down-light.png");

    const QString textPrimary = dark ? QStringLiteral("#EDF2F7") : QStringLiteral("#17324D");
    const QString textSecondary = dark ? QStringLiteral("#9FB3C8") : QStringLiteral("#5B6E82");

    const QString sidebarBg = navy;
    const QString sidebarBorder = dark ? QStringLiteral("#243A52") : QStringLiteral("#12283E");
    const QString navText = QStringLiteral("#DCE6F1");
    const QString navHoverBg = QStringLiteral("#214366");
    const QString navActiveBg = teal;

    const QString toggleBg = dark ? QStringLiteral("#243548") : QStringLiteral("#F4F7FA");
    const QString toggleHoverBg = dark ? QStringLiteral("#2D4259") : QStringLiteral("#E5EDF5");
    const QString toggleBorder = dark ? QStringLiteral("#374F69") : QStringLiteral("#C9D6E2");

    QString qss = QStringLiteral(R"(
        QWidget {
            color: {{TEXT_PRIMARY}};
        }

        QMainWindow, #mainContainer, #contentArea {
            background-color: {{WINDOW_BG}};
        }

        /* Left Sidebar */
        #sidebar {
            background-color: {{SIDEBAR_BG}};
            border-right: 1px solid {{SIDEBAR_BORDER}};
        }

        #brandTitle {
            color: #FFFFFF;
            font-size: 20px;
            font-weight: 700;
            letter-spacing: 0.4px;
        }

        #brandSubtitle {
            color: #A9C0D6;
            font-size: 12px;
            font-weight: 500;
        }

        #sidebarDivider {
            background-color: #27496B;
            max-height: 1px;
            min-height: 1px;
            border: none;
        }

        #sidebarSectionLabel {
            color: #8BA8C4;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 1px;
        }

        #navButton {
            background-color: transparent;
            color: {{NAV_TEXT}};
            border: none;
            border-radius: 8px;
            padding: 10px 14px;
            text-align: left;
            font-size: 13px;
            font-weight: 500;
        }

        #navButton:hover {
            background-color: {{NAV_HOVER_BG}};
            color: #FFFFFF;
        }

        #navButton:checked {
            background-color: {{TEAL}};
            color: #FFFFFF;
            font-weight: 600;
        }

        #sidebarFooter {
            color: #8BA8C4;
            font-size: 11px;
            font-weight: 500;
        }

        /* Top Header */
        #headerBar {
            background-color: {{SURFACE_BG}};
            border-bottom: 1px solid {{BORDER}};
        }

        #pageTitleLabel {
            color: {{TEXT_PRIMARY}};
            font-size: 20px;
            font-weight: 700;
        }

        #pageSubtitleLabel {
            color: {{TEXT_SECONDARY}};
            font-size: 12px;
            font-weight: 400;
        }

        /* Buttons */
        QPushButton {
            background-color: {{TEAL}};
            color: #FFFFFF;
            border: 1px solid {{TEAL}};
            border-radius: 8px;
            padding: 8px 16px;
            font-size: 13px;
            font-weight: 600;
        }

        QPushButton:hover {
            background-color: {{TEAL_HOVER}};
            border-color: {{TEAL_HOVER}};
        }

        QPushButton:pressed {
            background-color: {{TEAL_PRESSED}};
            border-color: {{TEAL_PRESSED}};
        }

        QPushButton[variant="secondary"], #themeToggleButton {
            background-color: {{TOGGLE_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{TOGGLE_BORDER}};
            border-radius: 8px;
            padding: 8px 16px;
            font-size: 12px;
            font-weight: 600;
        }

        QPushButton[variant="secondary"]:hover, #themeToggleButton:hover {
            background-color: {{TOGGLE_HOVER_BG}};
            border-color: {{TEAL}};
        }

        QPushButton[variant="destructive"] {
            background-color: #C94A4A;
            color: #FFFFFF;
            border: 1px solid #C94A4A;
            border-radius: 8px;
            padding: 8px 16px;
            font-size: 13px;
            font-weight: 600;
        }

        QPushButton[variant="destructive"]:hover {
            background-color: #B03A3A;
            border-color: #B03A3A;
        }

        QPushButton[variant="destructive"]:pressed {
            background-color: #962D2D;
            border-color: #962D2D;
        }

        QPushButton:disabled,
        QPushButton[variant="secondary"]:disabled,
        QPushButton[variant="destructive"]:disabled {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_SECONDARY}};
            border-color: {{BORDER}};
        }

        /* Dialogs & Inputs */
        QDialog, QMessageBox {
            background-color: {{SURFACE_BG}};
        }

        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextEdit {
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{BORDER}};
            border-radius: 8px;
            padding: 7px 10px;
            font-size: 13px;
        }

        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
            border-color: {{TEAL}};
        }

        QSpinBox, QDoubleSpinBox {
            padding-right: 28px;
        }

        QSpinBox::up-button, QDoubleSpinBox::up-button {
            subcontrol-origin: border;
            subcontrol-position: top right;
            width: 24px;
            background-color: {{SURFACE_ALT_BG}};
            border-left: 1px solid {{DIVIDER}};
            border-bottom: 1px solid {{DIVIDER}};
            border-top-right-radius: 7px;
        }

        QSpinBox::down-button, QDoubleSpinBox::down-button {
            subcontrol-origin: border;
            subcontrol-position: bottom right;
            width: 24px;
            background-color: {{SURFACE_ALT_BG}};
            border-left: 1px solid {{DIVIDER}};
            border-bottom-right-radius: 7px;
        }

        QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
        QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
            background-color: {{TOGGLE_HOVER_BG}};
        }

        QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
            image: url({{UP_ARROW}});
            width: 12px;
            height: 12px;
        }

        QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
            image: url({{DOWN_ARROW}});
            width: 12px;
            height: 12px;
        }

        QComboBox {
            padding-right: 30px;
        }

        QComboBox::drop-down {
            subcontrol-origin: border;
            subcontrol-position: top right;
            width: 28px;
            background-color: {{SURFACE_ALT_BG}};
            border-left: 1px solid {{DIVIDER}};
            border-top-right-radius: 7px;
            border-bottom-right-radius: 7px;
        }

        QComboBox::drop-down:hover {
            background-color: {{TOGGLE_HOVER_BG}};
        }

        QComboBox::down-arrow {
            image: url({{DOWN_ARROW}});
            width: 12px;
            height: 12px;
        }

        QComboBox QAbstractItemView {
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{BORDER}};
            selection-background-color: {{TEAL}};
            selection-color: #FFFFFF;
        }

        /* Tables */
        QTableWidget, QTableView {
            background-color: {{SURFACE_BG}};
            alternate-background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{DIVIDER}};
            border-radius: 8px;
            gridline-color: {{DIVIDER}};
            selection-background-color: {{TEAL}};
            selection-color: #FFFFFF;
            outline: none;
        }

        QTableWidget::item, QTableView::item {
            padding: 6px 10px;
            border-right: 1px solid {{DIVIDER}};
            border-bottom: 1px solid {{BORDER}};
        }

        QHeaderView::section {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_SECONDARY}};
            border: none;
            border-bottom: 1px solid {{DIVIDER}};
            border-right: 1px solid {{DIVIDER}};
            padding: 8px 10px;
            font-size: 12px;
            font-weight: 600;
            text-align: left;
        }

        /* Content Surfaces */
        #placeholderCard, #sectionCard {
            background-color: {{SURFACE_BG}};
            border: 1px solid {{BORDER}};
            border-radius: 10px;
        }

        #cardTitle {
            color: {{TEXT_PRIMARY}};
            font-size: 16px;
            font-weight: 600;
        }

        #cardDivider {
            background-color: {{BORDER}};
            max-height: 1px;
            min-height: 1px;
            border: none;
        }

        #cardDescription {
            color: {{TEXT_SECONDARY}};
            font-size: 13px;
            font-weight: 400;
        }

        #cardNote {
            color: {{TEXT_SECONDARY}};
            font-size: 12px;
            font-weight: 400;
        }

        #statusBadge {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEAL}};
            border: 1px solid {{BORDER}};
            border-radius: 4px;
            padding: 4px 10px;
            font-size: 11px;
            font-weight: 600;
        }
    )");

    qss.replace(QStringLiteral("{{TEXT_PRIMARY}}"), textPrimary);
    qss.replace(QStringLiteral("{{TEXT_SECONDARY}}"), textSecondary);
    qss.replace(QStringLiteral("{{WINDOW_BG}}"), windowBg);
    qss.replace(QStringLiteral("{{SURFACE_BG}}"), surfaceBg);
    qss.replace(QStringLiteral("{{SURFACE_ALT_BG}}"), surfaceAltBg);
    qss.replace(QStringLiteral("{{BORDER}}"), borderColor);
    qss.replace(QStringLiteral("{{DIVIDER}}"), dividerColor);
    qss.replace(QStringLiteral("{{UP_ARROW}}"), upArrowIcon);
    qss.replace(QStringLiteral("{{DOWN_ARROW}}"), downArrowIcon);
    qss.replace(QStringLiteral("{{SIDEBAR_BG}}"), sidebarBg);
    qss.replace(QStringLiteral("{{SIDEBAR_BORDER}}"), sidebarBorder);
    qss.replace(QStringLiteral("{{NAV_TEXT}}"), navText);
    qss.replace(QStringLiteral("{{NAV_HOVER_BG}}"), navHoverBg);
    qss.replace(QStringLiteral("{{TEAL}}"), navActiveBg);
    qss.replace(QStringLiteral("{{TEAL_HOVER}}"), tealHover);
    qss.replace(QStringLiteral("{{TEAL_PRESSED}}"), tealPressed);
    qss.replace(QStringLiteral("{{TOGGLE_BG}}"), toggleBg);
    qss.replace(QStringLiteral("{{TOGGLE_BORDER}}"), toggleBorder);
    qss.replace(QStringLiteral("{{TOGGLE_HOVER_BG}}"), toggleHoverBg);

    return qss;
}
