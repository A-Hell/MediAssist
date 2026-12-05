#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QEasingCurve>
#include <QEvent>
#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QProxyStyle>
#include <QSettings>
#include <QStyleFactory>
#include <QVariantAnimation>
#include <QWidget>

namespace
{
class ChevronOverlay : public QWidget
{
public:
    explicit ChevronOverlay(QComboBox* combo)
        : QWidget(combo)
        , m_combo(combo)
        , m_angle(0.0)
        , m_lightPixmap(QStringLiteral(":/assets/chevron-down-light.png"))
        , m_darkPixmap(QStringLiteral(":/assets/chevron-down-dark.png"))
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
    }

    void setAngle(qreal angle)
    {
        m_angle = angle;
        update();
    }

    qreal angle() const { return m_angle; }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (!m_combo)
        {
            return;
        }

        const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();
        const QPixmap& pixmap = isDark ? m_darkPixmap : m_lightPixmap;
        if (pixmap.isNull())
        {
            return;
        }

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        if (!m_combo->isEnabled())
        {
            painter.setOpacity(0.45);
        }

        const QPointF center(width() / 2.0, height() / 2.0);
        painter.translate(center);
        painter.rotate(m_angle);
        const QRectF targetRect(-6.0, -6.0, 12.0, 12.0);
        painter.drawPixmap(targetRect, pixmap, QRectF(pixmap.rect()));
    }

private:
    QPointer<QComboBox> m_combo;
    qreal m_angle;
    QPixmap m_lightPixmap;
    QPixmap m_darkPixmap;
};

class ComboChevronAnimator : public QObject
{
public:
    explicit ComboChevronAnimator(QComboBox* combo)
        : QObject(combo)
        , m_combo(combo)
        , m_overlay(new ChevronOverlay(combo))
        , m_popupWindow(combo->view() ? combo->view()->window() : nullptr)
        , m_animation(new QVariantAnimation(this))
    {
        setObjectName(QStringLiteral("mediassistComboChevronAnimator"));
        m_animation->setDuration(140);
        m_animation->setEasingCurve(QEasingCurve::OutCubic);

        connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            if (m_overlay)
            {
                m_overlay->setAngle(value.toReal());
            }
        });

        combo->installEventFilter(this);
        if (m_popupWindow)
        {
            m_popupWindow->installEventFilter(this);
        }

        syncOverlayGeometry();
    }

    ~ComboChevronAnimator() override
    {
        if (m_animation)
        {
            m_animation->stop();
        }
        if (m_popupWindow)
        {
            m_popupWindow->removeEventFilter(this);
        }
        if (m_combo)
        {
            m_combo->removeEventFilter(this);
        }
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (!m_combo || !m_overlay)
        {
            if (m_animation)
            {
                m_animation->stop();
            }
            return false;
        }

        if (watched == m_combo)
        {
            if (event->type() == QEvent::Resize || event->type() == QEvent::Show)
            {
                syncOverlayGeometry();
            }
            else if (event->type() == QEvent::EnabledChange)
            {
                m_overlay->update();
            }
        }
        else if (m_popupWindow && watched == m_popupWindow)
        {
            if (event->type() == QEvent::Show)
            {
                animateTo(180.0);
            }
            else if (event->type() == QEvent::Hide)
            {
                if (m_combo->isVisible())
                {
                    animateTo(0.0);
                }
                else
                {
                    m_animation->stop();
                    m_overlay->setAngle(0.0);
                }
            }
        }

        return QObject::eventFilter(watched, event);
    }

private:
    void syncOverlayGeometry()
    {
        if (!m_combo || !m_overlay)
        {
            return;
        }
        const int buttonWidth = 28;
        m_overlay->setGeometry(m_combo->width() - buttonWidth, 1, buttonWidth - 1, qMax(1, m_combo->height() - 2));
        m_overlay->raise();
    }

    void animateTo(qreal targetAngle)
    {
        if (!m_overlay || !m_animation)
        {
            return;
        }
        m_animation->stop();
        m_animation->setStartValue(m_overlay->angle());
        m_animation->setEndValue(targetAngle);
        m_animation->start();
    }

    QPointer<QComboBox> m_combo;
    QPointer<ChevronOverlay> m_overlay;
    QPointer<QWidget> m_popupWindow;
    QVariantAnimation* m_animation;
};

class ClinicalStyle : public QProxyStyle
{
public:
    explicit ClinicalStyle(QStyle* baseStyle)
        : QProxyStyle(baseStyle)
    {
    }

    void polish(QWidget* widget) override
    {
        QProxyStyle::polish(widget);
        if (QComboBox* combo = qobject_cast<QComboBox*>(widget))
        {
            if (!combo->findChild<QObject*>(QStringLiteral("mediassistComboChevronAnimator"), Qt::FindDirectChildrenOnly))
            {
                new ComboChevronAnimator(combo);
            }
        }
    }

    int styleHint(StyleHint hint, const QStyleOption* option = nullptr,
                  const QWidget* widget = nullptr, QStyleHintReturn* returnData = nullptr) const override
    {
        // Drop menus cleanly below the combo box instead of overlapping the input
        if (hint == QStyle::SH_ComboBox_Popup)
        {
            return 0;
        }
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};
} // namespace

ThemeManager::ThemeManager()
    : m_currentTheme(Theme::ClinicalLight)
    , m_initialized(false)
    , m_lightStyleSheet(buildStyleSheet(Theme::ClinicalLight))
    , m_darkStyleSheet(buildStyleSheet(Theme::ClinicalDark))
{
    QSettings settings;
    const QString saved = settings.value(QStringLiteral("ui/theme"), QStringLiteral("light")).toString();
    if (saved == QStringLiteral("dark"))
    {
        m_currentTheme = Theme::ClinicalDark;
    }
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
    QSettings settings;
    settings.setValue(QStringLiteral("ui/theme"), isDarkTheme() ? QStringLiteral("dark") : QStringLiteral("light"));
}

void ThemeManager::toggleTheme()
{
    setTheme((m_currentTheme == Theme::ClinicalLight)
        ? Theme::ClinicalDark
        : Theme::ClinicalLight);
}

void ThemeManager::applyTheme(QApplication* app)
{
    if (!app)
    {
        return;
    }

    // Apply Fusion style (with non-overlapping combo popups) and base font once at startup
    if (!m_initialized)
    {
        if (QStyle* fusionStyle = QStyleFactory::create(QStringLiteral("Fusion")))
        {
            app->setStyle(new ClinicalStyle(fusionStyle));
        }
        QApplication::setEffectEnabled(Qt::UI_AnimateCombo, true);
        app->setFont(QFont(QStringLiteral("Segoe UI"), 10));
        m_initialized = true;
    }

    app->setProperty("mediassistDarkTheme", isDarkTheme());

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

        QPushButton#compactTableButton {
            border-radius: 7px;
            padding: 2px 10px;
            font-size: 12px;
            font-weight: 600;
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

        QLineEdit, QSpinBox, QDoubleSpinBox, QDateEdit, QTimeEdit, QComboBox, QTextEdit, QListWidget {
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{BORDER}};
            border-radius: 8px;
            padding: 7px 10px;
            font-size: 13px;
        }

        QListWidget {
            outline: none;
        }

        QListWidget::item {
            padding: 6px 8px;
            border-radius: 6px;
            color: {{TEXT_PRIMARY}};
        }

        QListWidget::item:hover {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_PRIMARY}};
        }

        QListWidget::item:selected {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_PRIMARY}};
        }

        QListWidget::indicator {
            width: 16px;
            height: 16px;
            border-radius: 4px;
            border: 1px solid {{DIVIDER}};
            background-color: {{SURFACE_BG}};
        }

        QListWidget::indicator:hover {
            border-color: {{TEAL}};
        }

        QListWidget::indicator:checked {
            border: 1px solid {{TEAL}};
            background-color: {{TEAL}};
            image: url(:/assets/check-white.png);
        }

        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 2px;
        }

        QScrollBar::handle:vertical {
            background: {{DIVIDER}};
            border-radius: 4px;
            min-height: 24px;
        }

        QScrollBar::handle:vertical:hover {
            background: {{TEAL}};
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            height: 0px;
            background: transparent;
        }

        QScrollBar:horizontal {
            background: transparent;
            height: 6px;
            margin: 2px;
        }

        QScrollBar::handle:horizontal {
            background: {{DIVIDER}};
            border-radius: 3px;
            min-width: 24px;
        }

        QScrollBar::handle:horizontal:hover {
            background: {{TEAL}};
        }

        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
            width: 0px;
            background: transparent;
        }

        #deptScrollArea, #deptBarContainer {
            background: transparent;
            border: none;
        }

        #deptTabButton, #dsaTabButton {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{BORDER}};
            border-radius: 8px;
            padding: 7px 14px;
            font-size: 12px;
            font-weight: 600;
        }

        #dsaTabButton {
            text-align: left;
        }

        #deptTabButton:hover, #dsaTabButton:hover {
            background-color: {{TOGGLE_HOVER_BG}};
            border-color: {{TEAL}};
        }

        #deptTabButton:checked, #dsaTabButton:checked {
            background-color: {{TEAL}};
            color: #FFFFFF;
            border-color: {{TEAL}};
        }

        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QTimeEdit:focus, QComboBox:focus {
            border-color: {{TEAL}};
        }

        QSpinBox, QDoubleSpinBox, QTimeEdit {
            padding: 7px 30px 7px 10px;
        }

        QDateEdit {
            padding: 7px 32px 7px 10px;
        }

        QDateEdit::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 28px;
            border-left: 1px solid {{DIVIDER}};
            background-color: {{SURFACE_ALT_BG}};
            border-top-right-radius: 7px;
            border-bottom-right-radius: 7px;
        }

        QDateEdit::drop-down:hover {
            background-color: {{TOGGLE_HOVER_BG}};
        }

        QDateEdit::down-arrow {
            image: url({{DOWN_ARROW}});
            width: 14px;
            height: 14px;
        }

        QCalendarWidget {
            background-color: {{SURFACE_BG}};
            border: 1px solid {{BORDER}};
            border-radius: 0px;
        }

        QCalendarWidget QWidget {
            alternate-background-color: {{SURFACE_ALT_BG}};
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
        }

        QCalendarWidget #qt_calendar_navigationbar {
            background-color: {{SURFACE_ALT_BG}};
            border-bottom: 1px solid {{DIVIDER}};
            padding: 4px;
        }

        QCalendarWidget QTableView {
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
            gridline-color: {{DIVIDER}};
            border: none;
            border-radius: 0px;
            selection-background-color: {{TEAL}};
            selection-color: #FFFFFF;
            outline: none;
        }

        QCalendarWidget QTableView::item {
            padding: 0px;
            border: none;
        }

        QCalendarWidget QAbstractItemView:enabled {
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
            selection-background-color: {{TEAL}};
            selection-color: #FFFFFF;
        }

        QCalendarWidget QAbstractItemView:disabled {
            color: {{TEXT_MUTED}};
        }

        QCalendarWidget QToolButton {
            color: {{TEXT_PRIMARY}};
            background-color: transparent;
            border-radius: 6px;
            padding: 4px 8px;
            font-weight: 600;
        }

        QCalendarWidget QToolButton:hover {
            background-color: {{TOGGLE_HOVER_BG}};
        }

        QSpinBox::up-button, QDoubleSpinBox::up-button, QTimeEdit::up-button {
            subcontrol-origin: border;
            subcontrol-position: top right;
            width: 24px;
            background-color: {{SURFACE_ALT_BG}};
            border-left: 1px solid {{DIVIDER}};
            border-bottom: 1px solid {{DIVIDER}};
            border-top-right-radius: 7px;
        }

        QSpinBox::down-button, QDoubleSpinBox::down-button, QTimeEdit::down-button {
            subcontrol-origin: border;
            subcontrol-position: bottom right;
            width: 24px;
            background-color: {{SURFACE_ALT_BG}};
            border-left: 1px solid {{DIVIDER}};
            border-bottom-right-radius: 7px;
        }

        QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover, QTimeEdit::up-button:hover,
        QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover, QTimeEdit::down-button:hover {
            background-color: {{TOGGLE_HOVER_BG}};
        }

        QSpinBox::up-arrow, QDoubleSpinBox::up-arrow, QTimeEdit::up-arrow {
            image: url({{UP_ARROW}});
            width: 12px;
            height: 12px;
        }

        QSpinBox::down-arrow, QDoubleSpinBox::down-arrow, QTimeEdit::down-arrow {
            image: url({{DOWN_ARROW}});
            width: 12px;
            height: 12px;
        }

        QComboBox {
            padding-right: 30px;
        }

        QComboBox QLineEdit {
            border: none;
            background: transparent;
            padding: 0px;
            margin: 0px;
        }

        QComboBox:on {
            border-color: {{TEAL}};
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
            image: none;
            width: 0px;
            height: 0px;
        }

        QComboBox QAbstractItemView, #searchableComboPopup {
            background-color: {{SURFACE_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{DIVIDER}};
            border-radius: 8px;
            padding: 4px;
            outline: none;
            selection-background-color: {{TEAL}};
            selection-color: #FFFFFF;
        }

        QComboBox QAbstractItemView::item, #searchableComboPopup::item {
            min-height: 28px;
            padding: 4px 10px;
            border-radius: 6px;
        }

        QComboBox QAbstractItemView::item:hover, #searchableComboPopup::item:hover {
            background-color: {{SURFACE_ALT_BG}};
            color: {{TEXT_PRIMARY}};
        }

        QComboBox QAbstractItemView::item:selected, #searchableComboPopup::item:selected {
            background-color: {{TEAL}};
            color: #FFFFFF;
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
