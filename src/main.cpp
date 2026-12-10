#include "ui/views/MainWindow/mainwindow.h"
#include "core/router/AppRouter.h"
#include "core/helpers/FontHelper.h"
#include "core/helpers/OpenSslHelper.h"
#include "resources/routes/routes.h"
#include "database/DatabaseManager.h"
#include "database/repositories/RecurrenceRepository.h"
#include "ui/utils/theme.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QIcon>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
    QCoreApplication::setOrganizationName(QStringLiteral("Cashflood"));

    QApplication a(argc, argv);
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/assets/logo.png")));

    QString fontError;
    if (!FontHelper::loadApplicationFonts(&fontError)) {
        QMessageBox::critical(nullptr, QObject::tr("Erreur"), fontError);
        return 1;
    }

    QString openSslError;
    if (!OpenSslHelper::prepareRuntime(&openSslError)) {
        qWarning() << openSslError;
    }

    // Traduction
    QTranslator translator;
    QSettings settings;
    const QString language =
        settings.value(QStringLiteral("language"), QStringLiteral("en")).toString();

    if (language == QLatin1String("fr")) {
        translator.load(QStringLiteral(":/translations/cashflood_fr.qm"));
    } else {
        translator.load(QStringLiteral(":/translations/cashflood_en.qm"));
    }

    a.installTranslator(&translator);


    AppRouter::instance().init(buildAppRoutes());

    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dossier);
    const QString chemin = dossier + "/cashflood.db";

    if (!DatabaseManager::instance().initDatabase(chemin)) {
        QMessageBox::critical(nullptr, QObject::tr("Erreur"),
                              QObject::tr("Impossible d'ouvrir la base de données :\n%1")
                                  .arg(DatabaseManager::instance().lastError()));
        return 1;
    }

    RecurrenceRepository recurrences;
    QString erreurRecurrences;
    int generees=0;
    if (!recurrences.genererEcheances(QDate::currentDate(), &generees, &erreurRecurrences)) {
        QMessageBox::warning(nullptr, QObject::tr("Récurrences"), QObject::tr("Impossible de générer les échéances :\n%1").arg(erreurRecurrences));
    }

    Theme::appliquer(Theme::courant());
    int exitCode = 0;
    {
        MainWindow w;
        w.show();
        exitCode = a.exec();
    }

    if (a.property("restartRequested").toBool()) {
        QStringList arguments = QCoreApplication::arguments();
        if (!arguments.isEmpty()) {
            arguments.removeFirst();
        }
        DatabaseManager::instance().database().close();
        if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), arguments)) {
            QMessageBox::critical(nullptr, QObject::tr("Erreur"),
                                  QObject::tr("Impossible de redémarrer l’application."));
            return 1;
        }
    }

    return exitCode;
}
