#include "theme.h"

#include <QApplication>
#include <QFile>
#include <QSettings>

Theme::Mode Theme::courant()
{
    QSettings reglages;
    return reglages.value(QStringLiteral("theme"), QStringLiteral("clair")).toString()
                   == QLatin1String("sombre")
               ? Mode::Sombre
               : Mode::Clair;
}

void Theme::appliquer(Mode mode)
{
    const QString fichier = (mode == Mode::Sombre)
                                ? QStringLiteral(":/themes/sombre.qss")
                                : QStringLiteral(":/themes/clair.qss");

    QFile f(fichier);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
        qApp->setStyleSheet(QString::fromUtf8(f.readAll()));

    QSettings reglages;
    reglages.setValue(QStringLiteral("theme"),
                      mode == Mode::Sombre ? QStringLiteral("sombre") : QStringLiteral("clair"));
}
