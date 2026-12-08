#include "rapportspage.h"

#include "../../utils/Formatage.h"
#include "../../utils/theme.h"
#include "../../../core/services/DataNotifier.h"
#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/TransactionRepository.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>

#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QSaveFile>
#include <QtCharts/QLegend>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QCursor>
#include <QToolTip>
#include <algorithm>

namespace {

void bornesPeriode(int index, QDate &debut, QDate &fin)
{
    const QDate aujourdhui = QDate::currentDate();
    const QDate moisCourant(aujourdhui.year(), aujourdhui.month(), 1);
    if (index == 1) {                       // 3 derniers mois
        debut = moisCourant.addMonths(-2);
        fin = moisCourant.addMonths(1).addDays(-1);
    } else if (index == 2) {                // annee en cours
        debut = QDate(aujourdhui.year(), 1, 1);
        fin = QDate(aujourdhui.year(), 12, 31);
    } else {                                // mois en cours
        debut = moisCourant;
        fin = moisCourant.addMonths(1).addDays(-1);
    }
}

QChart *nouveauGraphique(const QString &titre)
{
    auto *graphique = new QChart;
    graphique->setTheme(Theme::courant() == Theme::Mode::Sombre ? QChart::ChartThemeDark
                                                                : QChart::ChartThemeLight);
    graphique->setTitle(titre);
    graphique->setAnimationOptions(QChart::NoAnimation);
    return graphique;
}

void remplacerGraphique(QChartView *vue, QChart *graphique)
{
    QChart *ancien = vue->chart();
    vue->setChart(graphique);
    delete ancien; // setChart libère la propriété de l'ancien graphique.
}

QChartView *nouvelleVue(QWidget *parent)
{
    auto *vue = new QChartView(parent);
    vue->setRenderHint(QPainter::Antialiasing);
    vue->setMinimumHeight(300);
    return vue;
}

QChart *graphiqueCamembert(const QList<Transaction> &periode, const QHash<int, Category> &categories)
{
    QMap<int, qint64> parCategorie;
    for (const Transaction &t : periode) {
        if (t.type() == Transaction::Type::Depense)
            parCategorie[t.categoryId()] += t.montant();
    }

    auto *serie = new QPieSeries;
    for (auto it = parCategorie.constBegin(); it != parCategorie.constEnd(); ++it) {
        const Category categorie = categories.value(it.key());
        const QString nom = categorie.nom().isEmpty() ? QObject::tr("Sans catégorie") : categorie.nom();
        QPieSlice *part = serie->append(
            QStringLiteral("%1 : %2").arg(nom, Formatage::montant(it.value())),
            double(it.value()));
        const QColor couleur(categorie.couleur());
        if (couleur.isValid())
            part->setColor(couleur);
        QObject::connect(part, &QPieSlice::hovered, part, [part](bool survol) {
            if (survol) {
                part->setExploded(true);
                QToolTip::showText(QCursor::pos(),
                                   QStringLiteral("%1\n%2 %")
                                       .arg(part->label())
                                       .arg(part->percentage() * 100.0, 0, 'f', 1));
            } else {
                part->setExploded(false);
                QToolTip::hideText();
            }
        });
    }

    QChart *graphique = nouveauGraphique(parCategorie.isEmpty()
                                             ? QObject::tr("Dépenses par catégorie : aucune dépense sur la période")
                                             : QObject::tr("Dépenses par catégorie"));
    graphique->addSeries(serie);
    int index=0;
    for (auto it=parCategorie.constBegin();it!=parCategorie.constEnd();++it,++index) {
        const QColor couleur(categories.value(it.key()).couleur());
        if (couleur.isValid()) serie->slices().at(index)->setColor(couleur);
    }
    graphique->legend()->setAlignment(Qt::AlignRight);
    return graphique;
}

QChart *graphiqueBarres(const QList<Transaction> &periode, const QDate &debut, const QDate &fin)
{
    auto *revenus = new QBarSet(QObject::tr("Revenus"));
    auto *depenses = new QBarSet(QObject::tr("Dépenses"));
    revenus->setColor(QColor("#0F766E"));
    depenses->setColor(QColor("#B42318"));

    QStringList mois;
    qint64 maximum = 0;
    QDate m(debut.year(), debut.month(), 1);
    while (m <= fin) {
        qint64 r = 0;
        qint64 d = 0;
        for (const Transaction &t : periode) {
            if (t.date().year() == m.year() && t.date().month() == m.month()) {
                if (t.type() == Transaction::Type::Approvisionnement)
                    r += t.montant();
                else
                    d += t.montant();
            }
        }
        *revenus << double(r);
        *depenses << double(d);
        maximum = qMax(maximum, qMax(r, d));
        mois << m.toString(QStringLiteral("MM/yyyy"));
        m = m.addMonths(1);
    }

    auto *serie = new QBarSeries;
    serie->append(revenus);
    serie->append(depenses);
    QObject::connect(serie, &QBarSeries::hovered, serie,
                     [mois](bool survol, int index, QBarSet *ensemble) {
        if (!survol || !ensemble || index < 0 || index >= mois.size()) {
            QToolTip::hideText();
            return;
        }
        QToolTip::showText(QCursor::pos(),
                           QStringLiteral("%1 - %2\n%3")
                               .arg(mois.at(index), ensemble->label(),
                                    Formatage::montant(qint64(ensemble->at(index)))));
    });

    QChart *graphique = nouveauGraphique(QObject::tr("Revenus et dépenses par mois"));
    graphique->addSeries(serie);
    revenus->setColor(QColor("#0F766E"));
    depenses->setColor(QColor("#B42318"));

    auto *axeX = new QBarCategoryAxis;
    axeX->append(mois);
    graphique->addAxis(axeX, Qt::AlignBottom);
    serie->attachAxis(axeX);

    auto *axeY = new QValueAxis;
    axeY->setRange(0, maximum > 0 ? double(maximum) * 1.1 : 1000.0);
    axeY->applyNiceNumbers();
    axeY->setLabelFormat(QStringLiteral("%.0f"));
    graphique->addAxis(axeY, Qt::AlignLeft);
    serie->attachAxis(axeY);

    graphique->legend()->setAlignment(Qt::AlignBottom);
    return graphique;
}

QChart *graphiqueCourbe(QList<Transaction> periode, qint64 soldeDepart, const QDate &debut, const QDate &fin)
{
    std::sort(periode.begin(), periode.end(), [](const Transaction &a, const Transaction &b) {
        if (a.date() != b.date())
            return a.date() < b.date();
        if (a.time() != b.time()) return a.time() < b.time();
        return a.id() < b.id();
    });

    auto enMs = [](const QDate &jour) {
        return double(QDateTime(jour, QTime(0, 0)).toMSecsSinceEpoch());
    };

    auto *courbe = new QLineSeries;
    courbe->setColor(QColor("#0F766E"));
    courbe->setPointsVisible(true);
    QObject::connect(courbe, &QLineSeries::hovered, courbe,
                     [](const QPointF &point, bool survol) {
        if (!survol) {
            QToolTip::hideText();
            return;
        }
        const QDate jour = QDateTime::fromMSecsSinceEpoch(qint64(point.x())).date();
        QToolTip::showText(QCursor::pos(),
                           QStringLiteral("%1\nSolde : %2")
                               .arg(jour.toString(QStringLiteral("dd/MM/yyyy")),
                                    Formatage::montant(qint64(point.y()))));
    });

    qint64 solde = soldeDepart;
    qint64 minimum = solde;
    qint64 maximum = solde;
    courbe->append(enMs(debut), double(solde));
    QDate dernierJour = debut;

    for (const Transaction &t : periode) {
        solde += t.montantDelta();
        minimum = qMin(minimum, solde);
        maximum = qMax(maximum, solde);
        courbe->append(enMs(t.date()), double(solde));
        dernierJour = t.date();
    }

    // La courbe va jusqu'a aujourd'hui (ou la fin de la periode)
    const QDate limite = qMin(fin, QDate::currentDate());
    if (limite > dernierJour) {
        courbe->append(enMs(limite), double(solde));
        dernierJour = limite;
    }

    QChart *graphique = nouveauGraphique(QObject::tr("Évolution du solde"));
    graphique->addSeries(courbe);
    courbe->setColor(QColor("#0F766E"));
    graphique->legend()->hide();

    auto *axeX = new QDateTimeAxis;
    axeX->setFormat(QStringLiteral("dd/MM"));
    axeX->setTickCount(6);
    axeX->setRange(QDateTime(debut, QTime(0, 0)),
                   QDateTime(qMax(dernierJour, debut.addDays(1)), QTime(0, 0)));
    graphique->addAxis(axeX, Qt::AlignBottom);
    courbe->attachAxis(axeX);

    if (maximum - minimum < 1000) {
        const qint64 milieu = (minimum + maximum) / 2;
        minimum = milieu - 500;
        maximum = milieu + 500;
    }
    const double marge = double(maximum - minimum) * 0.1;
    auto *axeY = new QValueAxis;
    axeY->setRange(double(minimum) - marge, double(maximum) + marge);
        axeY->applyNiceNumbers();
    axeY->setLabelFormat(QStringLiteral("%.0f"));
    graphique->addAxis(axeY, Qt::AlignLeft);
    courbe->attachAxis(axeY);

    return graphique;
}

} // namespace

RapportsPage::RapportsPage(QWidget *parent)
    : QWidget(parent)
{
    auto *titre = new QLabel(tr("Rapports"), this);
    titre->setProperty("role", QStringLiteral("page-title"));

    m_periode = new QComboBox(this);
    m_periode->setObjectName(QStringLiteral("rapportPeriode"));
    m_periode->addItem(tr("Mois en cours"));
    m_periode->addItem(tr("3 derniers mois"));
    m_periode->addItem(tr("Année en cours"));

    auto *boutonPdf = new QPushButton(tr("Exporter en PDF"), this);

    auto *entete = new QHBoxLayout;
    entete->addWidget(titre);
    entete->addStretch();
    entete->addWidget(new QLabel(tr("Période :"), this));
    entete->addWidget(m_periode);
    entete->addWidget(boutonPdf);

    m_erreur = new QLabel(this);
    m_erreur->setProperty("role", QStringLiteral("error-message"));
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    m_camembert = nouvelleVue(this);
    m_barres = nouvelleVue(this);
    m_courbe = nouvelleVue(this);
    m_camembert->setObjectName(QStringLiteral("rapportCamembert"));
    m_barres->setObjectName(QStringLiteral("rapportBarres"));
    m_courbe->setObjectName(QStringLiteral("rapportCourbe"));

    auto *contenu = new QWidget;
    auto *grille = new QGridLayout(contenu);
    grille->setContentsMargins(0, 0, 0, 0);
    grille->setSpacing(16);
    grille->addWidget(m_camembert, 0, 0);
    grille->addWidget(m_barres, 0, 1);
    grille->addWidget(m_courbe, 1, 0, 1, 2);

    auto *defilement = new QScrollArea(this);
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);
    defilement->setWidget(contenu);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 24, 24, 24);
    principal->setSpacing(16);
    principal->addLayout(entete);
    principal->addWidget(m_erreur);
    principal->addWidget(defilement, 1);

    connect(m_periode, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { recharger(); });
    connect(boutonPdf, &QPushButton::clicked, this, &RapportsPage::exporterPdf);
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &RapportsPage::recharger);

    recharger();
}

void RapportsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    recharger();   // donnees et theme a jour a chaque affichage
}

void RapportsPage::recharger()
{
    QStringList erreurs;
    QString erreur;

    QDate debut;
    QDate fin;
    bornesPeriode(m_periode->currentIndex(), debut, fin);

    AccountRepository depotComptes;
    const QList<Compte> comptes = depotComptes.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;
    qint64 soldeInitialTotal = 0;
    for (const Compte &compte : comptes)
        soldeInitialTotal += compte.soldeInitial();

    CategoryRepository depotCategories;
    erreur.clear();
    const QList<Category> listeCategories = depotCategories.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;
    QHash<int, Category> categories;
    for (const Category &c : listeCategories)
        categories.insert(c.id(), c);

    TransactionRepository depotTransactions;
    erreur.clear();
    const QList<Transaction> toutes = depotTransactions.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;

    QList<Transaction> periode;
    qint64 soldeDepart = soldeInitialTotal;
    for (const Transaction &t : toutes) {
        if (t.date() < debut)
            soldeDepart += t.montantDelta();
        else if (t.date() <= fin)
            periode.append(t);
    }

    m_totalRevenus=0; m_totalDepenses=0;
    for (const Transaction &t : periode) {
        if (t.type()==Transaction::Type::Approvisionnement) m_totalRevenus+=t.montant();
        else m_totalDepenses+=t.montant();
    }
    m_donneesValides=erreurs.isEmpty();
    remplacerGraphique(m_camembert,graphiqueCamembert(periode, categories));
    remplacerGraphique(m_barres,graphiqueBarres(periode, debut, fin));
    remplacerGraphique(m_courbe,graphiqueCourbe(periode, soldeDepart, debut, fin));

    if (erreurs.isEmpty()) {
        m_erreur->hide();
    } else {
        m_erreur->setText(tr("Lecture des données impossible : ") + erreurs.join(QStringLiteral(" ; ")));
        m_erreur->show();
    }
}

void RapportsPage::exporterPdf()
{
    QString chemin = QFileDialog::getSaveFileName(
        this, tr("Exporter le rapport"), QStringLiteral("rapport.pdf"), tr("Fichiers PDF (*.pdf)"));
    if (chemin.isEmpty()) return;
    if (!chemin.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) chemin += QStringLiteral(".pdf");
    QString erreur;
    if (!exporterPdfVers(chemin,&erreur)) {
        QMessageBox::warning(this,tr("Export PDF"),erreur); return;
    }
    QMessageBox::information(this,tr("Export PDF"),tr("Rapport exporté :\n%1").arg(chemin));
}

bool RapportsPage::exporterPdfVers(const QString &chemin, QString *erreur)
{
    if (erreur) erreur->clear();
    auto echec=[erreur](const QString &message) { if (erreur) *erreur=message; return false; };
    recharger();
    if (!m_donneesValides) return echec(m_erreur->text());
    QSaveFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly)) return echec(fichier.errorString());
    {
        QPdfWriter pdf(&fichier);
        pdf.setPageSize(QPageSize(QPageSize::A4));
        pdf.setResolution(150);
        pdf.setTitle(QStringLiteral("Rapport Ca$hfl00d"));
        QPainter peintre(&pdf);
        if (!peintre.isActive()) return echec(tr("Impossible de créer le PDF."));
        const int largeur=pdf.width(), hauteur=pdf.height();
        auto dessiner=[&](QChartView *vue,int y,int h) {
            const QPixmap image=vue->grab();
            if (image.isNull() || h<=0) return false;
            const QPixmap reduite=image.scaled(QSize(largeur,h),Qt::KeepAspectRatio,Qt::SmoothTransformation);
            peintre.drawPixmap((largeur-reduite.width())/2,y,reduite);
            return true;
        };
        QFont police=peintre.font();
        police.setPointSize(20); police.setBold(true); peintre.setFont(police);
        peintre.drawText(QRect(0,0,largeur,90),Qt::AlignLeft|Qt::AlignVCenter,QStringLiteral("Ca$hfl00d - Rapport"));
        police.setPointSize(11); police.setBold(false); peintre.setFont(police);
        QDate debut,fin; bornesPeriode(m_periode->currentIndex(),debut,fin);
        peintre.drawText(QRect(0,90,largeur,60),Qt::AlignLeft|Qt::AlignVCenter,
            tr("Période : %1 au %2 · Généré le %3").arg(debut.toString("dd/MM/yyyy"),fin.toString("dd/MM/yyyy"),QDate::currentDate().toString("dd/MM/yyyy")));
        peintre.drawText(QRect(0,150,largeur,60),Qt::AlignLeft|Qt::AlignVCenter,tr("Revenus : %1").arg(Formatage::montant(m_totalRevenus)));
        peintre.drawText(QRect(0,210,largeur,60),Qt::AlignLeft|Qt::AlignVCenter,tr("Dépenses : %1").arg(Formatage::montant(m_totalDepenses)));
        peintre.drawText(QRect(0,270,largeur,60),Qt::AlignLeft|Qt::AlignVCenter,tr("Bilan : %1").arg(Formatage::montant(m_totalRevenus-m_totalDepenses)));
        const int h=(hauteur-390)/2;
        if (!dessiner(m_camembert,350,h) || !dessiner(m_barres,370+h,h) || !pdf.newPage()) {
            peintre.end(); return echec(tr("Impossible de dessiner les graphiques ou de créer la deuxième page."));
        }
        peintre.drawText(QRect(0,0,largeur,90),Qt::AlignLeft|Qt::AlignVCenter,tr("Évolution du solde"));
        if (!dessiner(m_courbe,100,hauteur-120) || !peintre.end()) return echec(tr("Impossible de terminer le PDF."));
    }
    if (!fichier.commit()) return echec(fichier.errorString());
    return true;
}
