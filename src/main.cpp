#include "ui/views/MainWindow/mainwindow.h"
#include "core/router/AppRouter.h"
#include "resources/routes/routes.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include "database/DatabaseManager.h"
#include "ui/utils/theme.h"
#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    AppRouter::instance().init(buildAppRoutes());


    QFontDatabase::addApplicationFont(":/fonts/Inter_24pt-Regular.ttf");
    QFontDatabase::addApplicationFont(":/fonts/Inter_24pt-SemiBold.ttf");
    QFontDatabase::addApplicationFont(":/fonts/SpaceGrotesk-SemiBold.ttf");
    QFontDatabase::addApplicationFont(":/fonts/SpaceGrotesk-Bold.ttf");

    QFile f(":/styles/light.qss");
    if (f.open(QFile::ReadOnly))
        a.setStyleSheet(QString::fromUtf8(f.readAll()));

    a.setApplicationName("Cashflood");
    a.setOrganizationName("Cashflood");
    // Dossier de données de l'application (ex. ~/.local/share/Cashflood sous Linux)
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dossier);
    const QString chemin = dossier + "/cashflood.db";

    // Ouvre la base et crée les tables avant d'afficher la fenêtre
    if (!DatabaseManager::instance().initDatabase(chemin)) {
        QMessageBox::critical(nullptr, "Erreur",
                              "Impossible d'ouvrir la base de données :\n"
                                  + DatabaseManager::instance().lastError());
        return 1;
    }
    Theme::appliquer(Theme::courant());
    MainWindow w;
    w.resize(960, 640);
    w.show();

    AppRouter::instance().navigateTo(QStringLiteral("home"));

    return a.exec();
}
