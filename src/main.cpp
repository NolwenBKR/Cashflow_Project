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

static bool ensureEmbeddedOpenSslLoaded()
{
    const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    const QString sslDirPath = QDir(baseDir).filePath(QStringLiteral("openssl32"));
    qDebug() << "[OpenSSL] Dossier cible :" << QDir::toNativeSeparators(sslDirPath);

    QDir dir(sslDirPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        qWarning() << "[OpenSSL] ERREUR : impossible de creer le dossier :" << sslDirPath;
        return false;
    }

    const QStringList dlls = {
        QStringLiteral("libcrypto-1_1.dll"),
        QStringLiteral("libssl-1_1.dll")
    };

    for (const QString &dllName : dlls) {
        const QString resPath = QStringLiteral(":/openssl/x86/%1").arg(dllName);
        const QString outPath = dir.filePath(dllName);
        const QString nativeOutPath = QDir::toNativeSeparators(outPath);

        QFile resFile(resPath);
        if (!resFile.exists()) {
            qWarning() << "[OpenSSL] ERREUR : ressource absente dans .qrc :" << resPath;
            return false;
        }
        qDebug() << "[OpenSSL] Ressource trouvee :" << resPath << "| taille :" << resFile.size() << "octets";

        QFileInfo outInfo(outPath);
        const bool besoinCopie = (!outInfo.exists() || outInfo.size() != resFile.size());

        if (!besoinCopie) {
            qDebug() << "[OpenSSL] Deja present et a jour :" << nativeOutPath << "(" << outInfo.size() << "octets )";
        } else {
            if (outInfo.exists()) {
                const bool removed = QFile::remove(outPath);
                qDebug() << "[OpenSSL] Ancien fichier supprime (" << removed << ") :" << nativeOutPath;
            }

            if (!resFile.copy(outPath)) {
                qWarning() << "[OpenSSL] ERREUR copie vers" << nativeOutPath << ":" << resFile.errorString();
                return false;
            }

            QFile::setPermissions(outPath,
                                  QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                  QFileDevice::ReadUser  | QFileDevice::WriteUser);
            qDebug() << "[OpenSSL] COPIE REUSSIE vers :" << nativeOutPath << "(" << QFileInfo(outPath).size() << "octets )";
        }
    }

#ifdef Q_OS_WIN
    const std::wstring nativeDir = QDir::toNativeSeparators(sslDirPath).toStdWString();
    const BOOL setDirOk = SetDllDirectoryW(nativeDir.c_str());
    qDebug() << "[OpenSSL] SetDllDirectoryW resultat :" << (setDirOk != 0);
#endif

    QLibrary cryptoLib(dir.filePath(QStringLiteral("libcrypto-1_1.dll")));
    QLibrary sslLib(dir.filePath(QStringLiteral("libssl-1_1.dll")));

    const bool okCrypto = cryptoLib.load();
    qDebug() << "[OpenSSL] Chargement libcrypto-1_1.dll :" << okCrypto
             << (okCrypto ? QString() : QStringLiteral("-> ") + cryptoLib.errorString());

    const bool okSsl = sslLib.load();
    qDebug() << "[OpenSSL] Chargement libssl-1_1.dll :" << okSsl
             << (okSsl ? QString() : QStringLiteral("-> ") + sslLib.errorString());

    return okCrypto && okSsl;
}

int main(int argc, char *argv[])
{
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
    QCoreApplication::setOrganizationName(QStringLiteral("Cashflood"));

    const bool sslReady = ensureEmbeddedOpenSslLoaded();
    qDebug() << "[OpenSSL] ensureEmbeddedOpenSslLoaded() =" << sslReady;

    QApplication a(argc, argv);
    qDebug() << "[OpenSSL] supportsSsl() =" << QSslSocket::supportsSsl()
             << "| version =" << QSslSocket::sslLibraryVersionString();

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
