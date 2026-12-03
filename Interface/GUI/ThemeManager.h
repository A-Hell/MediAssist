#pragma once

#include <QString>

class QApplication;

class ThemeManager
{
public:
    enum class Theme
    {
        ClinicalLight,
        ClinicalDark
    };

    ThemeManager();

    Theme currentTheme() const;
    bool isDarkTheme() const;

    void setTheme(Theme theme);
    void toggleTheme();
    void applyTheme(QApplication* app);

    QString buildStyleSheet(Theme theme) const;
    QString toggleButtonLabel() const;

private:
    Theme m_currentTheme;
    bool m_initialized;
    QString m_lightStyleSheet;
    QString m_darkStyleSheet;
};
