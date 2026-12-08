#ifndef RAPPORTSPAGE_H
#define RAPPORTSPAGE_H

#include <QWidget>
#include <QtCharts/QChartView>

QT_CHARTS_USE_NAMESPACE

class QComboBox;
class QLabel;

class RapportsPage : public QWidget
{
    Q_OBJECT

public:
    explicit RapportsPage(QWidget *parent = nullptr);
    bool exporterPdfVers(const QString &chemin, QString *erreur = nullptr);

public slots:
    void recharger();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void exporterPdf();

    bool m_donneesValides = false;
    qint64 m_totalRevenus = 0;
    qint64 m_totalDepenses = 0;
    QComboBox *m_periode = nullptr;
    QLabel *m_erreur = nullptr;
    QChartView *m_camembert = nullptr;
    QChartView *m_barres = nullptr;
    QChartView *m_courbe = nullptr;
};

#endif // RAPPORTSPAGE_H
