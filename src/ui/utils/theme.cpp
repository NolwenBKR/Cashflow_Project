#include "theme.h"

#include "../components/Icon.h"

#include <QApplication>
#include <QFile>
#include <QSettings>
#include <QtCharts/QChartView>

QT_CHARTS_USE_NAMESPACE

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
    QSettings reglages;
    reglages.setValue(QStringLiteral("theme"),
                      mode == Mode::Sombre ? QStringLiteral("sombre") : QStringLiteral("clair"));

    const QString fichier = (mode == Mode::Sombre)
                                ? QStringLiteral(":/styles/dark.qss")
                                : QStringLiteral(":/styles/light.qss");

    QFile f(fichier);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
        qApp->setStyleSheet(QString::fromUtf8(f.readAll()));

    const QChart::ChartTheme chartTheme = mode == Mode::Sombre
                                              ? QChart::ChartThemeDark
                                              : QChart::ChartThemeLight;
    for (QWidget *widget : QApplication::allWidgets()) {
        auto *chartView = qobject_cast<QChartView *>(widget);
        if (chartView && chartView->chart()) {
            chartView->chart()->setTheme(chartTheme);
        }
    }

    Icon::refreshThemedIcons();
}
