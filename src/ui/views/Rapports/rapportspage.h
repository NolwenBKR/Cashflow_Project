#ifndef RAPPORTSPAGE_H
#define RAPPORTSPAGE_H

#include <QWidget>
#include <QtCharts/QChartView>
#include <QDate>
#include <QtGlobal>

QT_CHARTS_USE_NAMESPACE

class QButtonGroup;
class QDateEdit;
class QFrame;
class QLabel;
class QPushButton;
class QScrollArea;
class QWidget;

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
    void datesPeriodeSelectionnee(QDate &debut, QDate &fin) const;
    QFrame *construireCarteResume(const QString &titre,
                                  QLabel *&valeur,
                                  QLabel *&sousTitre);

    bool m_donneesValides = false;
    qint64 m_totalRevenus = 0;
    qint64 m_totalDepenses = 0;
    int m_periodeSelectionnee = 2;
    QButtonGroup *m_groupePeriodes = nullptr;
    QWidget *m_datesPersonnalisees = nullptr;
    QDateEdit *m_dateDebutPersonnalisee = nullptr;
    QDateEdit *m_dateFinPersonnalisee = nullptr;
    QLabel *m_libellePeriode = nullptr;
    QLabel *m_erreur = nullptr;
    QLabel *m_revenusValeur = nullptr;
    QLabel *m_revenusSousTitre = nullptr;
    QLabel *m_depensesValeur = nullptr;
    QLabel *m_depensesSousTitre = nullptr;
    QLabel *m_epargneValeur = nullptr;
    QLabel *m_epargneSousTitre = nullptr;
    QLabel *m_categorieValeur = nullptr;
    QLabel *m_categorieSousTitre = nullptr;
    QWidget *m_resumeContainer = nullptr;
    QScrollArea *m_defilement = nullptr;
    QPushButton *m_boutonPdf = nullptr;
    QChartView *m_camembert = nullptr;
    QChartView *m_barres = nullptr;
    QChartView *m_courbe = nullptr;
    qint64 m_totalRevenus = 0;
    qint64 m_totalDepenses = 0;
};

#endif // RAPPORTSPAGE_H
