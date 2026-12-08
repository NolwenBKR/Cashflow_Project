#include "TableauDeBordPage.h"

#include "../../utils/Formatage.h"
#include "../../components/CategoryBadge.h"
#include "../../components/TagBadge.h"
#include "../../../core/services/DataNotifier.h"
#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/EtiquetteRepository.h"
#include "../../../database/repositories/TransactionRepository.h"

#include <QDate>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QListWidget>
#include <QSizePolicy>
#include <QStringList>
#include <QVBoxLayout>
#include <QGridLayout>
#include <algorithm>

namespace {

// Petite carte : une legende grise et une grosse valeur
QFrame *creerCarte(QWidget *parent, const QString &titre, QLabel **valeur)
{
    auto *cadre = new QFrame(parent);
    cadre->setObjectName(QStringLiteral("carteTdb"));

    auto *disposition = new QVBoxLayout(cadre);
    disposition->setContentsMargins(16, 12, 16, 12);
    disposition->setSpacing(4);

    auto *legende = new QLabel(titre, cadre);
    legende->setObjectName(QStringLiteral("legendeTdb"));
    *valeur = new QLabel(QStringLiteral("—"), cadre);
    (*valeur)->setProperty("role", QStringLiteral("dashboard-value"));

    disposition->addWidget(legende);
    disposition->addWidget(*valeur);
    return cadre;
}

} // namespace

TableauDeBordPage::TableauDeBordPage(QWidget *parent)
    : QWidget(parent)
{
    auto *titre = new QLabel(tr("Tableau de bord"), this);
    titre->setProperty("role", QStringLiteral("page-title"));

    m_erreur = new QLabel(this);
    m_erreur->setProperty("role", QStringLiteral("error-message"));
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    auto *cartes = new QGridLayout;
    cartes->setSpacing(12);
    cartes->addWidget(creerCarte(this, tr("Solde total"), &m_total), 0, 0);
    cartes->addWidget(creerCarte(this, tr("Revenus du mois"), &m_revenus), 0, 1);
    cartes->addWidget(creerCarte(this, tr("Dépenses du mois"), &m_depenses), 1, 0);
    cartes->addWidget(creerCarte(this, tr("Bilan du mois"), &m_bilan), 1, 1);
    cartes->setColumnStretch(0, 1);
    cartes->setColumnStretch(1, 1);
    m_total->setObjectName(QStringLiteral("tdbSolde"));
    m_revenus->setObjectName(QStringLiteral("tdbRevenus"));
    m_depenses->setObjectName(QStringLiteral("tdbDepenses"));
    m_bilan->setObjectName(QStringLiteral("tdbBilan"));
    m_revenus->setProperty("role", QStringLiteral("financial-positive"));
    m_depenses->setProperty("role", QStringLiteral("financial-negative"));

    m_comptes = new QListWidget(this);
    m_comptes->setObjectName(QStringLiteral("tdbComptes"));
    m_comptes->setIconSize(QSize(14, 14));
    m_comptes->setSpacing(2);
    m_comptes->setSelectionMode(QAbstractItemView::NoSelection);

    m_dernieres = new QListWidget(this);
    m_dernieres->setObjectName(QStringLiteral("tdbDernieres"));
    m_dernieres->setIconSize(QSize(14, 14));
    m_dernieres->setSpacing(2);
    m_dernieres->setSelectionMode(QAbstractItemView::NoSelection);

    auto *boiteComptes = new QGroupBox(tr("Mes comptes"), this);
    auto *dispositionComptes = new QVBoxLayout(boiteComptes);
    dispositionComptes->addWidget(m_comptes);

    auto *boiteDernieres = new QGroupBox(tr("Dernières transactions"), this);
    auto *dispositionDernieres = new QVBoxLayout(boiteDernieres);
    dispositionDernieres->addWidget(m_dernieres);

    auto *colonnes = new QHBoxLayout;
    colonnes->setSpacing(16);
    colonnes->addWidget(boiteComptes, 1);
    colonnes->addWidget(boiteDernieres, 2);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 24, 24, 24);
    principal->setSpacing(16);
    principal->addWidget(titre);
    principal->addWidget(m_erreur);
    principal->addLayout(cartes);
    principal->addLayout(colonnes, 1);

    // La page se recharge toute seule quand les donnees changent
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &TableauDeBordPage::recharger);

    recharger();
}

void TableauDeBordPage::recharger()
{
    QStringList erreurs;
    QString erreur;

    // --- Comptes et solde total
    AccountRepository depotComptes;
    const QList<Compte> comptes = depotComptes.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;

    qint64 total = 0;
    QHash<int, QString> nomsComptes;
    m_comptes->clear();
    for (const Compte &compte : comptes) {
        total += compte.solde();
        nomsComptes.insert(compte.id(), compte.nom());

        auto *ligne = new QListWidgetItem(
            QStringLiteral("%1   %2").arg(compte.nom(), Formatage::montant(compte.solde())),
            m_comptes);
        ligne->setIcon(Formatage::pastille(compte.couleur()));
    }
    if (comptes.isEmpty())
        new QListWidgetItem(tr("Aucun compte pour le moment."), m_comptes);
    m_total->setText(Formatage::montant(total));

    // --- Revenus et depenses du mois courant
    TransactionRepository depotTransactions;
    const QDate aujourdhui = QDate::currentDate();
    const QDate debut(aujourdhui.year(), aujourdhui.month(), 1);
    const QDate fin = debut.addMonths(1).addDays(-1);

    erreur.clear();
    const QList<Transaction> duMois = depotTransactions.findByDateRange(debut, fin, &erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;

    qint64 revenus = 0;
    qint64 depenses = 0;
    for (const Transaction &t : duMois) {
        if (t.type() == Transaction::Type::Approvisionnement)
            revenus += t.montant();
        else
            depenses += t.montant();
    }
    m_revenus->setText(Formatage::montant(revenus));
    m_depenses->setText(Formatage::montant(depenses));
    m_bilan->setText(Formatage::montantSigne(revenus - depenses));

    // --- Les 5 dernieres transactions
    CategoryRepository depotCategories;
    erreur.clear();
    const QList<Category> categories = depotCategories.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;
    QHash<int, Category> parId;
    for (const Category &c : categories)
        parId.insert(c.id(), c);

    EtiquetteRepository depotEtiquettes;
    erreur.clear();
    const QList<Etiquette> etiquettes = depotEtiquettes.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;
    QHash<int, Etiquette> etiquettesParId;
    for (const Etiquette &etiquette : etiquettes)
        etiquettesParId.insert(etiquette.id(), etiquette);

    erreur.clear();
    QList<Transaction> toutes = depotTransactions.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;

    std::sort(toutes.begin(), toutes.end(), [](const Transaction &a, const Transaction &b) {
        if (a.date() != b.date())
            return a.date() > b.date();
        if (a.time() != b.time()) return a.time() > b.time();
        return a.id() > b.id();
    });

    m_dernieres->clear();
    const int nombre = qMin(5, toutes.size());
    for (int i = 0; i < nombre; ++i) {
        const Transaction &t = toutes.at(i);
        const Category categorie = parId.value(t.categoryId());
        const qint64 delta = t.montantDelta();
        auto *item = new QListWidgetItem(m_dernieres);
        item->setSizeHint(QSize(0, 68));

        auto *ligne = new QWidget(m_dernieres);
        ligne->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *disposition = new QVBoxLayout(ligne);
        disposition->setContentsMargins(8, 4, 8, 4);
        disposition->setSpacing(3);

        auto *lignePrincipale = new QHBoxLayout;
        lignePrincipale->setSpacing(8);
        auto *date = new QLabel(t.date().toString(QStringLiteral("dd/MM")), ligne);
        date->setProperty("role", QStringLiteral("muted"));
        date->setFixedWidth(42);

        auto *nom = new QLabel(t.nom(), ligne);
        nom->setTextFormat(Qt::PlainText);
        nom->setMinimumWidth(0);
        nom->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        auto *montant = new QLabel(Formatage::montantSigne(delta), ligne);
        montant->setProperty("role", delta >= 0
                                        ? QStringLiteral("financial-positive")
                                        : QStringLiteral("financial-negative"));
        montant->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        montant->setMinimumWidth(110);

        lignePrincipale->addWidget(date);
        lignePrincipale->addWidget(nom, 1);
        lignePrincipale->addWidget(montant);
        disposition->addLayout(lignePrincipale);

        auto *ligneBadges = new QHBoxLayout;
        ligneBadges->setSpacing(6);
        const QString nomCategorie = categorie.nom().isEmpty()
                                        ? tr("Sans catégorie")
                                        : categorie.nom();
        ligneBadges->addWidget(new CategoryBadge(nomCategorie, categorie.couleur(), ligne));
        QList<Etiquette> etiquettesTransaction;
        for (int etiquetteId : t.etiquetteIds()) {
            const auto etiquette = etiquettesParId.constFind(etiquetteId);
            if (etiquette != etiquettesParId.cend())
                etiquettesTransaction.append(etiquette.value());
        }
        const int etiquettesAffichees = qMin(2, etiquettesTransaction.size());
        for (int j = 0; j < etiquettesAffichees; ++j) {
            const Etiquette &etiquette = etiquettesTransaction.at(j);
            ligneBadges->addWidget(new TagBadge(etiquette.nom(), etiquette.couleur(), ligne));
        }
        if (etiquettesTransaction.size() > etiquettesAffichees) {
            auto *reste = new QLabel(QStringLiteral("+%1").arg(etiquettesTransaction.size() - etiquettesAffichees),
                                     ligne);
            reste->setProperty("role", QStringLiteral("muted"));
            QStringList nomsEtiquettes;
            for (const Etiquette &etiquette : etiquettesTransaction)
                nomsEtiquettes.append(etiquette.nom());
            reste->setToolTip(nomsEtiquettes.join(QStringLiteral(", ")));
            ligneBadges->addWidget(reste);
        }
        ligneBadges->addStretch();

        auto *compte = new QLabel(nomsComptes.value(t.accountId()), ligne);
        compte->setTextFormat(Qt::PlainText);
        compte->setProperty("role", QStringLiteral("muted"));
        ligneBadges->addWidget(compte);
        disposition->addLayout(ligneBadges);
        m_dernieres->setItemWidget(item, ligne);
    }
    if (toutes.isEmpty())
        new QListWidgetItem(tr("Aucune transaction pour le moment."), m_dernieres);

    // --- Message d'erreur eventuel
    if (erreurs.isEmpty()) {
        m_erreur->hide();
    } else {
        m_erreur->setText(tr("Lecture des données impossible : ") + erreurs.join(QStringLiteral(" ; ")));
        m_erreur->show();
    }
}
