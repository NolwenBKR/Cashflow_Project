#include "ui/views/MainWindow/mainwindow.h"
#include "core/router/AppRouter.h"
#include "resources/routes/routes.h"
#include "database/DatabaseManager.h"
#include "ui/utils/theme.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QMessageBox>
#include <QSslSocket>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[])
{
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
    QCoreApplication::setOrganizationName(QStringLiteral("Cashflood"));

    QApplication a(argc, argv);

    AppRouter::instance().init(buildAppRoutes());

    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dossier);
    const QString chemin = dossier + "/cashflood.db";

    if (!DatabaseManager::instance().initDatabase(chemin)) {
        QMessageBox::critical(nullptr, "Erreur",
                              "Impossible d'ouvrir la base de données :\n"
                                  + DatabaseManager::instance().lastError());
        return 1;
    }

    Theme::appliquer(Theme::courant());
    MainWindow w;
    w.show();

    AppRouter::instance().navigateTo(QStringLiteral("home"));

    return a.exec();
}
