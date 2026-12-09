#include "rapportspage.h"

#include "../../../core/router/AppRouter.h"
#include "../../../core/services/DataNotifier.h"
#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/TransactionRepository.h"
#include "../../components/Icon.h"
#include "../../components/PageHeader.h"
#include "../../utils/Formatage.h"
#include "../../utils/theme.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>

#include <QButtonGroup>
#include <QColor>
#include <QCursor>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLocale>
#include <QMap>
#include <QMessageBox>
#include <QPageSize>
#include <QPainter>
#include <QPair>
#include <QPdfWriter>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStringList>
#include <QToolTip>
#include <QVBoxLayout>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>

namespace {

QString libellePeriode(const QDate &debut, const QDate &fin, bool datesPersonnalisees)
{
    const QLocale locale(QLocale::French);
    if (!datesPersonnalisees
        && debut.year() == fin.year() && debut.month() == fin.month()) {
        QString libelle = locale.toString(fin, QStringLiteral("MMMM yyyy"));
        if (!libelle.isEmpty()) {
            libelle[0] = libelle.at(0).toUpper();
        }
        return libelle;
    }

    if (datesPersonnalisees) {
        return QStringLiteral("%1 — %2")
            .arg(locale.toString(debut, QStringLiteral("dd MMM yyyy")),
                 locale.toString(fin, QStringLiteral("dd MMM yyyy")));
    }

    if (debut.year() == fin.year()) {
        return QStringLiteral("%1 — %2 %3")
            .arg(locale.toString(debut, QStringLiteral("MMMM")),
                 locale.toString(fin, QStringLiteral("MMMM")),
                 QString::number(fin.year()));
    }

    return QStringLiteral("%1 — %2")
        .arg(locale.toString(debut, QStringLiteral("dd MMM yyyy")),
             locale.toString(fin, QStringLiteral("dd MMM yyyy")));
}

void ouvrirTransactions(const QDate &debut, const QDate &fin, const QList<int> &categoryIds)
{
    QVariantList categories;
    for (int categoryId : categoryIds) {
        categories.append(categoryId);
    }

    QVariantMap params;
    if (!categoryIds.isEmpty()) {
        params.insert(QStringLiteral("categoryIds"), categories);
        params.insert(QStringLiteral("depensesSeulement"), true);
    }
    params.insert(QStringLiteral("dateStart"), debut.toString(Qt::ISODate));
    params.insert(QStringLiteral("dateEnd"), fin.toString(Qt::ISODate));
    AppRouter::instance().navigateTo(QStringLiteral("transactions"), params);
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
    if (!vue) {
        delete graphique;
        return;
    }
    QChart *ancien = vue->chart();
    vue->setChart(graphique);
    delete ancien;
}

QChartView *nouvelleVue(QWidget *parent, const QString &nomObjet)
{
    auto *vue = new QChartView(parent);
    vue->setObjectName(nomObjet);
    vue->setRenderHint(QPainter::Antialiasing);
    vue->setMinimumHeight(300);
    return vue;
}

QChart *graphiqueCamembert(const QList<Transaction> &periode,
                           const QHash<int, Category> &categories,
                           const QDate &debut,
                           const QDate &fin)
{
    QMap<int, qint64> parCategorie;
    for (const Transaction &t : periode) {
        if (t.type() == Transaction::Type::Depense) {
            parCategorie[t.categoryId()] += t.montant();
        }
    }

    auto *serie = new QPieSeries;
    serie->setHoleSize(0.55);
    for (auto it = parCategorie.constBegin(); it != parCategorie.constEnd(); ++it) {
        const Category categorie = categories.value(it.key());
        const QString nom = categorie.nom().isEmpty() ? QObject::tr("Sans catégorie") : categorie.nom();
        QPieSlice *part = serie->append(
            QStringLiteral("%1 : %2").arg(nom, Formatage::montant(it.value())),
            double(it.value()));
        const QColor couleur(categorie.couleur());
        if (couleur.isValid()) {
            part->setColor(couleur);
        }
        const int categoryId = it.key();
        QObject::connect(part, &QPieSlice::clicked, part, [categoryId, debut, fin]() {
            ouvrirTransactions(debut, fin, QList<int>() << categoryId);
        });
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
    for (auto it=parCategorie.constBegin(); it!=parCategorie.constEnd(); ++it,++index) {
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
    revenus->setColor(QColor(QStringLiteral("#0F766E")));
    depenses->setColor(QColor(QStringLiteral("#B42318")));

    QStringList mois;
    QList<QDate> debutsMois;
    qint64 maximum = 0;
    QDate m(debut.year(), debut.month(), 1);
    while (m <= fin) {
        qint64 r = 0;
        qint64 d = 0;
        for (const Transaction &t : periode) {
            if (t.date().year() == m.year() && t.date().month() == m.month()) {
                if (t.type() == Transaction::Type::Approvisionnement) {
                    r += t.montant();
                } else {
                    d += t.montant();
                }
            }
        }
        *revenus << double(r);
        *depenses << double(d);
        maximum = qMax(maximum, qMax(r, d));
        mois << QLocale(QLocale::French).toString(m, QStringLiteral("MMM yyyy"));
        debutsMois.append(m);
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
    QObject::connect(serie, &QBarSeries::clicked, serie,
                     [debutsMois, debut, fin](int index, QBarSet *) {
        if (index < 0 || index >= debutsMois.size()) {
            return;
        }
        const QDate premierDuMois = debutsMois.at(index);
        const QDate debutFiltre = qMax(premierDuMois, debut);
        const QDate finFiltre = qMin(premierDuMois.addMonths(1).addDays(-1), fin);
        ouvrirTransactions(debutFiltre, finFiltre, QList<int>());
    });

    QChart *graphique = nouveauGraphique(QObject::tr("Revenus vs dépenses"));
    graphique->addSeries(serie);
    revenus->setColor(QColor(QStringLiteral("#0F766E")));
    depenses->setColor(QColor(QStringLiteral("#B42318")));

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
        if (a.date() != b.date()) {
            return a.date() < b.date();
        }
        if (a.time() != b.time()) {
            return a.time() < b.time();
        }
        return a.id() < b.id();
    });

    auto enMs = [](const QDate &jour) {
        return double(QDateTime(jour, QTime(0, 0)).toMSecsSinceEpoch());
    };

    auto *courbe = new QLineSeries;
    courbe->setColor(QColor(QStringLiteral("#0F766E")));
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

    const QDate limite = qMin(fin, QDate::currentDate());
    if (limite > dernierJour) {
        courbe->append(enMs(limite), double(solde));
        dernierJour = limite;
    }

    QChart *graphique = nouveauGraphique(QObject::tr("Évolution du solde"));
    graphique->addSeries(courbe);
    courbe->setColor(QColor(QStringLiteral("#0F766E")));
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
    auto *entete = new PageHeader(
        tr("Rapports & graphiques"), tr("Une vue d’ensemble de votre activité financière."), this);
    m_boutonPdf = new QPushButton(tr("Exporter en PDF"), this);
    m_boutonPdf->setProperty("variant", QStringLiteral("primary"));
    Icon::setThemedButtonIcon(m_boutonPdf, QStringLiteral("arrow-down-to-line"));
    entete->actionsLayout()->addWidget(m_boutonPdf);

    m_libellePeriode = new QLabel(this);
    m_libellePeriode->setProperty("role", QStringLiteral("muted"));

    auto *filtresPeriode = new QHBoxLayout();
    filtresPeriode->setSpacing(10);
    filtresPeriode->addWidget(m_libellePeriode, 1);

    auto *groupePeriodesFrame = new QFrame(this);
    groupePeriodesFrame->setObjectName(QStringLiteral("rapportPeriode"));
    groupePeriodesFrame->setProperty("role", QStringLiteral("report-period-group"));
    auto *groupePeriodesLayout = new QHBoxLayout(groupePeriodesFrame);
    groupePeriodesLayout->setContentsMargins(3, 3, 3, 3);
    groupePeriodesLayout->setSpacing(2);
    m_groupePeriodes = new QButtonGroup(this);
    m_groupePeriodes->setObjectName(QStringLiteral("rapportChoixPeriode"));
    const QStringList periodes = {
        tr("Mois"), tr("Trimestre"), tr("6 mois"), tr("Année"), tr("Personnalisé")
    };
    for (int i = 0; i < periodes.size(); ++i) {
        auto *bouton = new QPushButton(periodes.at(i), groupePeriodesFrame);
        bouton->setCheckable(true);
        bouton->setCursor(Qt::PointingHandCursor);
        bouton->setProperty("role", QStringLiteral("report-period"));
        m_groupePeriodes->addButton(bouton, i);
        groupePeriodesLayout->addWidget(bouton);
        if (i == m_periodeSelectionnee) {
            bouton->setChecked(true);
        }
        connect(bouton, &QPushButton::clicked, this, [this, i]() {
            m_periodeSelectionnee = i;
            m_datesPersonnalisees->setVisible(i == 4);
            recharger();
        });
    }
    filtresPeriode->addWidget(groupePeriodesFrame);

    m_datesPersonnalisees = new QWidget(this);
    auto *datesPersonnaliseesLayout = new QHBoxLayout(m_datesPersonnalisees);
    datesPersonnaliseesLayout->setContentsMargins(0, 0, 0, 0);
    datesPersonnaliseesLayout->setSpacing(6);
    const QDate aujourdhui = QDate::currentDate();
    const QDate debutSixMois(QDate(aujourdhui.year(), aujourdhui.month(), 1).addMonths(-5));

    datesPersonnaliseesLayout->addWidget(new QLabel(tr("Du"), m_datesPersonnalisees));
    m_dateDebutPersonnalisee = new QDateEdit(m_datesPersonnalisees);
    m_dateDebutPersonnalisee->setObjectName(QStringLiteral("rapportDebut"));
    m_dateDebutPersonnalisee->setCalendarPopup(true);
    m_dateDebutPersonnalisee->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateDebutPersonnalisee->setDateRange(QDate(1900, 1, 1), aujourdhui);
    m_dateDebutPersonnalisee->setDate(debutSixMois);
    datesPersonnaliseesLayout->addWidget(m_dateDebutPersonnalisee);

    datesPersonnaliseesLayout->addWidget(new QLabel(tr("au"), m_datesPersonnalisees));
    m_dateFinPersonnalisee = new QDateEdit(m_datesPersonnalisees);
    m_dateFinPersonnalisee->setObjectName(QStringLiteral("rapportFin"));
    m_dateFinPersonnalisee->setCalendarPopup(true);
    m_dateFinPersonnalisee->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateFinPersonnalisee->setDateRange(debutSixMois, aujourdhui);
    m_dateFinPersonnalisee->setDate(aujourdhui);
    datesPersonnaliseesLayout->addWidget(m_dateFinPersonnalisee);
    m_datesPersonnalisees->hide();
    filtresPeriode->addWidget(m_datesPersonnalisees);

    m_erreur = new QLabel(this);
    m_erreur->setProperty("role", QStringLiteral("error-message"));
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    m_resumeContainer = new QWidget(this);
    auto *resumeLayout = new QHBoxLayout(m_resumeContainer);
    resumeLayout->setContentsMargins(0, 0, 0, 0);
    resumeLayout->setSpacing(14);
    resumeLayout->addWidget(construireCarteResume(
        tr("Revenus"), m_revenusValeur, m_revenusSousTitre), 1);
    resumeLayout->addWidget(construireCarteResume(
        tr("Dépenses"), m_depensesValeur, m_depensesSousTitre), 1);
    resumeLayout->addWidget(construireCarteResume(
        tr("Taux d’épargne"), m_epargneValeur, m_epargneSousTitre), 1);
    resumeLayout->addWidget(construireCarteResume(
        tr("Catégorie n° 1"), m_categorieValeur, m_categorieSousTitre), 1);

    m_camembert = nouvelleVue(this, QStringLiteral("rapportCamembert"));
    m_barres = nouvelleVue(this, QStringLiteral("rapportBarres"));
    m_courbe = nouvelleVue(this, QStringLiteral("rapportCourbe"));

    auto *contenu = new QWidget;
    auto *grille = new QGridLayout(contenu);
    grille->setContentsMargins(0, 0, 0, 0);
    grille->setSpacing(16);
    grille->addWidget(m_camembert, 0, 0);
    grille->addWidget(m_barres, 0, 1);
    grille->addWidget(m_courbe, 1, 0, 1, 2);

    m_defilement = new QScrollArea(this);
    m_defilement->setWidgetResizable(true);
    m_defilement->setFrameShape(QFrame::NoFrame);
    m_defilement->setWidget(contenu);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 24, 24, 24);
    principal->setSpacing(16);
    principal->addWidget(entete);
    principal->addLayout(filtresPeriode);
    principal->addWidget(m_erreur);
    principal->addWidget(m_resumeContainer);
    principal->addWidget(m_defilement, 1);

    connect(m_dateDebutPersonnalisee, &QDateEdit::dateChanged,
            this, [this, aujourdhui](const QDate &debut) {
        QSignalBlocker blocker(m_dateFinPersonnalisee);
        m_dateFinPersonnalisee->setDateRange(debut, aujourdhui);
        if (m_dateFinPersonnalisee->date() < debut) {
            m_dateFinPersonnalisee->setDate(debut);
        }
        if (m_periodeSelectionnee == 4) {
            recharger();
        }
    });
    connect(m_dateFinPersonnalisee, &QDateEdit::dateChanged,
            this, [this](const QDate &fin) {
        QSignalBlocker blocker(m_dateDebutPersonnalisee);
        m_dateDebutPersonnalisee->setDateRange(QDate(1900, 1, 1), fin);
        if (m_dateDebutPersonnalisee->date() > fin) {
            m_dateDebutPersonnalisee->setDate(fin);
        }
        if (m_periodeSelectionnee == 4) {
            recharger();
        }
    });

    connect(m_boutonPdf, &QPushButton::clicked, this, &RapportsPage::exporterPdf);
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &RapportsPage::recharger);

    recharger();
}

QFrame *RapportsPage::construireCarteResume(const QString &titre,
                                           QLabel *&valeur,
                                           QLabel *&sousTitre)
{
    auto *carte = new QFrame(this);
    carte->setObjectName(QStringLiteral("kpiCard"));
    auto *layout = new QVBoxLayout(carte);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(5);

    auto *titreLabel = new QLabel(titre, carte);
    titreLabel->setProperty("role", QStringLiteral("kpi-title"));
    valeur = new QLabel(QStringLiteral("—"), carte);
    valeur->setProperty("role", QStringLiteral("report-kpi-value"));
    sousTitre = new QLabel(QString(), carte);
    sousTitre->setProperty("role", QStringLiteral("kpi-subtitle"));
    sousTitre->setWordWrap(true);

    layout->addWidget(titreLabel);
    layout->addWidget(valeur);
    layout->addWidget(sousTitre);
    return carte;
}

void RapportsPage::datesPeriodeSelectionnee(QDate &debut, QDate &fin) const
{
    const QDate aujourdHui = QDate::currentDate();
    const QDate moisCourant(aujourdHui.year(), aujourdHui.month(), 1);
    fin = aujourdHui;

    switch (m_periodeSelectionnee) {
    case 0:
        debut = moisCourant;
        break;
    case 1: {
        const int premierMoisTrimestre = ((aujourdHui.month() - 1) / 3) * 3 + 1;
        debut = QDate(aujourdHui.year(), premierMoisTrimestre, 1);
        break;
    }
    case 2:
        debut = moisCourant.addMonths(-5);
        break;
    case 3:
        debut = QDate(aujourdHui.year(), 1, 1);
        break;
    default:
        debut = m_dateDebutPersonnalisee->date();
        fin = m_dateFinPersonnalisee->date();
        break;
    }
}

void RapportsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    recharger();
}

void RapportsPage::recharger()
{
    m_donneesValides = false;

    QStringList erreurs;
    QString erreur;

    QDate debut;
    QDate fin;
    datesPeriodeSelectionnee(debut, fin);
    if (!debut.isValid() || !fin.isValid() || debut > fin) {
        m_erreur->setText(tr("La période sélectionnée est invalide."));
        m_erreur->show();
        m_resumeContainer->hide();
        m_defilement->hide();
        m_boutonPdf->setEnabled(false);
        return;
    }

    AccountRepository depotComptes;
    const QList<Compte> comptes = depotComptes.findAll(&erreur);
    if (!erreur.isEmpty()) {
        erreurs << erreur;
    }
    qint64 soldeInitialTotal = 0;
    for (const Compte &compte : comptes) {
        soldeInitialTotal += compte.soldeInitial();
    }

    CategoryRepository depotCategories;
    erreur.clear();
    const QList<Category> listeCategories = depotCategories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        erreurs << erreur;
    }
    QHash<int, Category> categories;
    for (const Category &c : listeCategories) {
        categories.insert(c.id(), c);
    }

    TransactionRepository depotTransactions;
    erreur.clear();
    const QList<Transaction> toutes = depotTransactions.findAll(&erreur);
    if (!erreur.isEmpty()) {
        erreurs << erreur;
    }

    if (!erreurs.isEmpty()) {
        m_erreur->setText(tr("Lecture des données impossible : ")
                          + erreurs.join(QStringLiteral(" ; ")));
        m_erreur->show();
        m_resumeContainer->hide();
        m_defilement->hide();
        m_boutonPdf->setEnabled(false);
        return;
    }

    QList<Transaction> periode;
    qint64 soldeDepart = soldeInitialTotal;
    m_totalRevenus = 0;
    m_totalDepenses = 0;
    QMap<int, qint64> depensesParCategorie;
    for (const Transaction &t : toutes) {
        if (t.date() < debut) {
            soldeDepart += t.montantDelta();
        } else if (t.date() <= fin) {
            periode.append(t);
            if (t.type() == Transaction::Type::Approvisionnement) {
                m_totalRevenus += t.montant();
            } else {
                m_totalDepenses += t.montant();
                depensesParCategorie[t.categoryId()] += t.montant();
            }
        }
    }

    const QDate premierMois(debut.year(), debut.month(), 1);
    const QDate dernierMois(fin.year(), fin.month(), 1);
    const int nombreMois = qMax(
        1, (dernierMois.year() - premierMois.year()) * 12
               + dernierMois.month() - premierMois.month() + 1);
    m_libellePeriode->setText(
        libellePeriode(debut, fin, m_periodeSelectionnee == 4));
    m_revenusValeur->setText(Formatage::montant(m_totalRevenus));
    m_revenusSousTitre->setText(
        tr("Moyenne : %1 / mois").arg(Formatage::montant(m_totalRevenus / nombreMois)));
    m_depensesValeur->setText(Formatage::montant(m_totalDepenses));
    m_depensesSousTitre->setText(
        tr("Moyenne : %1 / mois").arg(Formatage::montant(m_totalDepenses / nombreMois)));

    if (m_totalRevenus > 0) {
        const qint64 tauxEpargne = qRound64(
            (double(m_totalRevenus - m_totalDepenses) / double(m_totalRevenus)) * 100.0);
        m_epargneValeur->setText(tr("%1 %").arg(tauxEpargne));
        m_epargneSousTitre->setText(tr("Part des revenus non dépensée"));
    } else {
        m_epargneValeur->setText(QStringLiteral("—"));
        m_epargneSousTitre->setText(tr("Aucun revenu sur la période"));
    }

    int categoriePrincipaleId = 0;
    qint64 montantCategoriePrincipale = 0;
    for (auto it = depensesParCategorie.constBegin();
         it != depensesParCategorie.constEnd(); ++it) {
        if (it.value() > montantCategoriePrincipale) {
            categoriePrincipaleId = it.key();
            montantCategoriePrincipale = it.value();
        }
    }
    if (montantCategoriePrincipale > 0 && m_totalDepenses > 0) {
        const QString nomCategorie = categories.value(categoriePrincipaleId).nom();
        m_categorieValeur->setText(nomCategorie.isEmpty() ? tr("Sans catégorie") : nomCategorie);
        const int part = qRound(double(montantCategoriePrincipale)
                                * 100.0 / double(m_totalDepenses));
        m_categorieSousTitre->setText(tr("%1 % des dépenses").arg(part));
    } else {
        m_categorieValeur->setText(tr("Aucune"));
        m_categorieSousTitre->setText(tr("Aucune dépense sur la période"));
    }

    remplacerGraphique(m_camembert, graphiqueCamembert(periode, categories, debut, fin));
    remplacerGraphique(m_barres, graphiqueBarres(periode, debut, fin));
    remplacerGraphique(m_courbe, graphiqueCourbe(periode, soldeDepart, debut, fin));

    m_donneesValides = true;
    m_erreur->hide();
    m_resumeContainer->show();
    m_defilement->show();
    m_boutonPdf->setEnabled(true);
}

void RapportsPage::exporterPdf()
{
    if (!m_boutonPdf->isEnabled()) {
        return;
    }

    const QString chemin = QFileDialog::getSaveFileName(
        this, tr("Exporter le rapport"),
        QStringLiteral("rapport-%1.pdf").arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"))),
        tr("Fichiers PDF (*.pdf)"));
    if (chemin.isEmpty()) {
        return;
    }

    QFileInfo info(chemin);
    QString cheminPdf = chemin;
    if (info.suffix().compare(QStringLiteral("pdf"), Qt::CaseInsensitive) != 0) {
        cheminPdf = info.dir().filePath(info.completeBaseName() + QStringLiteral(".pdf"));
    }

    QString erreur;
    if (!exporterPdfVers(cheminPdf, &erreur)) {
        QMessageBox::warning(this, tr("Export PDF"), erreur);
        return;
    }

    QMessageBox::information(this, tr("Export PDF"),
                             tr("Rapport exporté :\n%1").arg(cheminPdf));
}

bool RapportsPage::exporterPdfVers(const QString &chemin, QString *erreur)
{
    if (erreur) {
        erreur->clear();
    }
    auto echec = [erreur](const QString &message) {
        if (erreur) {
            *erreur = message;
        }
        return false;
    };

    recharger();
    if (!m_donneesValides) {
        return echec(m_erreur->text().isEmpty() ? tr("Données invalides pour l'export PDF.")
                                                : m_erreur->text());
    }

    QSaveFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly)) {
        return echec(tr("Impossible d’écrire le fichier :\n%1").arg(fichier.errorString()));
    }

    {
        QPdfWriter pdf(&fichier);
        pdf.setPageSize(QPageSize(QPageSize::A4));
        pdf.setResolution(150);
        pdf.setTitle(tr("Rapport financier"));
        pdf.setCreator(QStringLiteral("Ca$hfl00d"));

        QPainter peintre;
        if (!peintre.begin(&pdf)) {
            return echec(tr("Impossible de générer le document PDF."));
        }

        const int marge = qRound(pdf.resolution() * 0.55);
        const int largeur = pdf.width() - 2 * marge;
        int y = marge;
        const QColor texte(QStringLiteral("#13201F"));
        const QColor secondaire(QStringLiteral("#5B6B6A"));
        const QColor separateur(QStringLiteral("#DCE5E3"));
        const QColor accent(QStringLiteral("#0F766E"));

        QFont police = peintre.font();
        police.setPointSize(20);
        police.setBold(true);
        peintre.setFont(police);
        peintre.setPen(texte);
        peintre.drawText(QRect(marge, y, largeur, 42), Qt::AlignLeft | Qt::AlignVCenter,
                         tr("Rapport financier"));
        y += 48;

        police.setPointSize(11);
        police.setBold(false);
        peintre.setFont(police);
        peintre.setPen(secondaire);
        peintre.drawText(QRect(marge, y, largeur, 28), Qt::AlignLeft | Qt::AlignVCenter,
                         tr("Période : %1").arg(m_libellePeriode->text()));
        peintre.drawText(QRect(marge, y, largeur, 28), Qt::AlignRight | Qt::AlignVCenter,
                         tr("Généré le %1")
                             .arg(QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))));
        y += 40;
        peintre.setPen(separateur);
        peintre.drawLine(marge, y, marge + largeur, y);
        y += 22;

        police.setPointSize(14);
        police.setBold(true);
        peintre.setFont(police);
        peintre.setPen(texte);
        peintre.drawText(QRect(marge, y, largeur, 30), Qt::AlignLeft | Qt::AlignVCenter,
                         tr("Synthèse"));
        y += 36;

        const QList<QPair<QString, QString>> lignes = {
            qMakePair(tr("Revenus"), Formatage::montant(m_totalRevenus)),
            qMakePair(tr("Dépenses"), Formatage::montant(m_totalDepenses)),
            qMakePair(tr("Solde net"), Formatage::montant(m_totalRevenus - m_totalDepenses)),
            qMakePair(tr("Taux d’épargne"), m_epargneValeur->text()),
            qMakePair(tr("Catégorie principale"),
                      QStringLiteral("%1 · %2")
                          .arg(m_categorieValeur->text(), m_categorieSousTitre->text()))
        };
        for (int i = 0; i < lignes.size(); ++i) {
            police.setPointSize(11);
            police.setBold(i == 2);
            peintre.setFont(police);
            peintre.setPen(i == 2 ? accent : texte);
            const QRect ligne(marge, y, largeur, 36);
            peintre.drawText(ligne, Qt::AlignLeft | Qt::AlignVCenter, lignes.at(i).first);
            peintre.drawText(ligne, Qt::AlignRight | Qt::AlignVCenter, lignes.at(i).second);
            y += 36;
            if (i < lignes.size() - 1) {
                peintre.setPen(separateur);
                peintre.drawLine(marge, y, marge + largeur, y);
            }
        }

        auto dessinerVue = [&](QChartView *vue, int posY, int hauteurDispo) -> bool {
            if (!vue || hauteurDispo <= 0) {
                return false;
            }
            const QPixmap capture = vue->grab();
            if (capture.isNull()) {
                return false;
            }
            const QPixmap redimensionnee = capture.scaled(
                QSize(largeur, hauteurDispo), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            const int x = marge + (largeur - redimensionnee.width()) / 2;
            peintre.drawPixmap(x, posY, redimensionnee);
            return true;
        };

        y += 18;
        const int basPageReserve = 42;
        const int hauteurGraphiquesPage1 = pdf.height() - y - basPageReserve;
        const int hauteurUnGraphique = (hauteurGraphiquesPage1 - 16) / 2;
        if (!dessinerVue(m_camembert, y, hauteurUnGraphique)
            || !dessinerVue(m_barres, y + hauteurUnGraphique + 16, hauteurUnGraphique)) {
            peintre.end();
            return echec(tr("Impossible de capturer les graphiques du rapport."));
        }

        police.setPointSize(9);
        police.setBold(false);
        peintre.setFont(police);
        peintre.setPen(secondaire);
        peintre.drawText(QRect(marge, pdf.height() - marge - 24, largeur, 24),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         tr("Généré par Ca$hfl00d"));

        if (!pdf.newPage()) {
            peintre.end();
            return echec(tr("Impossible de créer la deuxième page du PDF."));
        }

        y = marge;
        police.setPointSize(14);
        police.setBold(true);
        peintre.setFont(police);
        peintre.setPen(texte);
        peintre.drawText(QRect(marge, y, largeur, 32), Qt::AlignLeft | Qt::AlignVCenter,
                         tr("Évolution du solde"));
        y += 42;

        if (!dessinerVue(m_courbe, y, pdf.height() - y - basPageReserve)) {
            peintre.end();
            return echec(tr("Impossible de capturer la courbe d'évolution du solde."));
        }

        police.setPointSize(9);
        police.setBold(false);
        peintre.setFont(police);
        peintre.setPen(secondaire);
        peintre.drawText(QRect(marge, pdf.height() - marge - 24, largeur, 24),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         tr("Généré par Ca$hfl00d"));

        if (!peintre.end()) {
            return echec(tr("Impossible de finaliser le document PDF."));
        }
    }

    if (!fichier.commit()) {
        return echec(tr("Impossible d’enregistrer le fichier :\n%1").arg(fichier.errorString()));
    }
    return true;
}
