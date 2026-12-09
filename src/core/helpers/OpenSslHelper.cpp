#include "OpenSslHelper.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QSslSocket>
#include <QStandardPaths>
#include <QSysInfo>

namespace OpenSslHelper {

static bool installFromResource(const QString &archSubdir, QString *error)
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

bool prepareRuntime(QString *error)
{
#if defined(Q_OS_WIN) && (defined(Q_PROCESSOR_X86_32) || defined(Q_PROCESSOR_X86_64))
#if defined(Q_PROCESSOR_X86_32)
    const QString archSubdir = QStringLiteral("x86");
#else
    const QString archSubdir = QStringLiteral("x64");
#endif

    if (!installFromResource(archSubdir, error)) {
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

} // namespace OpenSslHelper
