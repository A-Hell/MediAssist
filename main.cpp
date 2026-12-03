#include <QApplication>
#include <QIcon>
#include <QMessageBox>

#include "Common.h"
#include "Managers/HospitalSystem.h"
#include "Interface/GUI/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("MediAssist"));
    app.setOrganizationName(QStringLiteral("MediAssist"));
    app.setWindowIcon(QIcon(QStringLiteral(":/assets/mediassist-app-icon-navy-1024.png")));

    HospitalSystem hospital;

    if (!hospital.loadHospitalData())
    {
        cerr << RED << "Error loading hospital data!" << RESET << endl;
        QMessageBox::critical(
            nullptr,
            QStringLiteral("MediAssist - Startup Error"),
            QStringLiteral("Failed to load hospital data from the Data directory. The application will now close.")
        );
        return 1;
    }

    cout << GREEN << "Hospital data loaded successfully!" << RESET << endl;

    MainWindow mainWindow(hospital);
    mainWindow.showMaximized();

    int exitCode = app.exec();

    if (!hospital.saveHospitalData())
    {
        cerr << RED << "Error saving hospital data!" << RESET << endl;
        QMessageBox::critical(
            nullptr,
            QStringLiteral("MediAssist - Save Error"),
            QStringLiteral("Failed to save hospital data on exit.")
        );
        return 1;
    }

    cout << GREEN << "Hospital data saved successfully!" << RESET << endl;

    return exitCode;
}
