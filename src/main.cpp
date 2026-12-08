#include "ui/views/MainWindow/mainwindow.h"
#include "core/router/AppRouter.h"
#include "resources/routes/routes.h"
#include "database/DatabaseManager.h"
#include "database/repositories/RecurrenceRepository.h"
#include "ui/utils/theme.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QSslSocket>
#include <QSaveFile>
#include <QStandardPaths>

static bool installOpenSslFromResource(const QString &archSubdir, QString *error)
{
    const QString runtimeDirectory =
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + QStringLiteral("/openssl/") + archSubdir;

    if (!QDir().mkpath(runtimeDirectory)) {
        if (error) {
            *error = QStringLiteral("Impossible de creer le dossier OpenSSL : %1").arg(runtimeDirectory);
        }
        return false;
    }

    const char *dllNames[] = {"libcrypto-1_1.dll", "libssl-1_1.dll"};

    const int dllCount = sizeof(dllNames) / sizeof(dllNames[0]);
    for (int i = 0; i < dllCount; ++i) {
        const QString dllName = QString::fromLatin1(dllNames[i]);
        QFile source(QStringLiteral(":/openssl/") + archSubdir + QLatin1Char('/') + dllName);
        if (!source.open(QIODevice::ReadOnly)) {
            if (error) {
                *error = QStringLiteral("Ressource OpenSSL introuvable : %1").arg(source.fileName());
            }
            return false;
        }

        const QByteArray contents = source.readAll();
        if (contents.isEmpty() || source.error() != QFile::NoError) {
            if (error) {
                *error = QStringLiteral("Impossible de lire la ressource OpenSSL : %1").arg(source.fileName());
            }
            return false;
        }

        const QString destinationPath = runtimeDirectory + QLatin1Char('/') + dllName;
        QFile existing(destinationPath);
        if (existing.open(QIODevice::ReadOnly) && existing.readAll() == contents) {
            continue;
        }

        QSaveFile destination(destinationPath);
        if (!destination.open(QIODevice::WriteOnly)
                || destination.write(contents) != contents.size()
                || !destination.commit()) {
            if (error) {
                *error = QStringLiteral("Impossible d'installer la bibliotheque OpenSSL : %1")
                        .arg(destinationPath);
            }
            return false;
        }
    }

    const QByteArray nativeDir = QDir::toNativeSeparators(runtimeDirectory).toLocal8Bit();
    const QByteArray currentPath = qgetenv("PATH");
    const QList<QByteArray> pathParts = currentPath.split(';');
    if (!pathParts.contains(nativeDir)) {
        const QByteArray updatedPath = currentPath.isEmpty()
                ? nativeDir
                : nativeDir + ';' + currentPath;
        if (!qputenv("PATH", updatedPath)) {
            if (error) {
                *error = QStringLiteral("Impossible d'ajouter le dossier OpenSSL au PATH.");
            }
            return false;
        }
    }

    return true;
}

static bool prepareOpenSslRuntime(QString *error)
{
#if defined(Q_OS_WIN) && (defined(Q_PROCESSOR_X86_32) || defined(Q_PROCESSOR_X86_64))
#if defined(Q_PROCESSOR_X86_32)
    const QString archSubdir = QStringLiteral("x86");
#else
    const QString archSubdir = QStringLiteral("x64");
#endif

    if (!installOpenSslFromResource(archSubdir, error)) {
        return false;
    }

    if (!QSslSocket::supportsSsl()) {
        if (error) {
            *error = QStringLiteral(
                        "Qt attend %1 (%2), mais les DLL OpenSSL (%3) n'ont pas pu etre chargees.")
                    .arg(QSslSocket::sslLibraryBuildVersionString(),
                         QSysInfo::buildAbi(),
                         archSubdir);
        }
        return false;
    }
#else
    Q_UNUSED(error);
#endif
    return true;
}

int main(int argc, char *argv[])
{
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
    QCoreApplication::setOrganizationName(QStringLiteral("Cashflood"));

    QApplication a(argc, argv);

    QString openSslError;
    if (!prepareOpenSslRuntime(&openSslError)) {
        qWarning() << openSslError;
    }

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

    RecurrenceRepository recurrences;
    QString erreurRecurrences;
    int generees=0;
    if (!recurrences.genererEcheances(QDate::currentDate(), &generees, &erreurRecurrences)) {
        QMessageBox::warning(nullptr, QObject::tr("Récurrences"), QObject::tr("Impossible de générer les échéances :\n%1").arg(erreurRecurrences));
    }

    Theme::appliquer(Theme::courant());
    MainWindow w;
    w.show();


    return a.exec();
}
