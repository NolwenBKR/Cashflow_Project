#include "theme.h"

#include "../components/Icon.h"

#include <QApplication>
#include <QFile>
#include <QSettings>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLegend>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QLineSeries>
#include <QColor>
#include <QList>
#include <QPair>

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
            QChart *chart=chartView->chart();
            // Préserver les couleurs métier des rapports lors du changement de thème.
            QList<QPair<QPieSlice*,QColor>> parts;
            QList<QPair<QBarSet*,QColor>> barres;
            QList<QPair<QLineSeries*,QColor>> courbes;
            if (chartView->objectName().startsWith(QStringLiteral("rapport"))) {
                for (QAbstractSeries *serie : chart->series()) {
                    if (auto *pie=qobject_cast<QPieSeries*>(serie))
                        for (QPieSlice *part : pie->slices()) parts.append(qMakePair(part,part->color()));
                    if (auto *bar=qobject_cast<QBarSeries*>(serie))
                        for (QBarSet *set : bar->barSets()) barres.append(qMakePair(set,set->color()));
                    if (auto *line=qobject_cast<QLineSeries*>(serie)) courbes.append(qMakePair(line,line->color()));
                }
            }
            chart->setTheme(chartTheme);
            for (const auto &part : parts) part.first->setColor(part.second);
            for (const auto &barre : barres) barre.first->setColor(barre.second);
            for (const auto &courbe : courbes) courbe.first->setColor(courbe.second);
        }
    }

    Icon::refreshThemedIcons();
}
