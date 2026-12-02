#include "TableauDeBordPage.h"

#include "../../utils/Formatage.h"
#include "../../../core/services/DataNotifier.h"
#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/TransactionRepository.h"

#include <QBrush>
#include <QColor>
#include <QDate>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QListWidget>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>

namespace {

// Petite carte : une legende grise et une grosse valeur
QFrame *creerCarte(QWidget *parent, const QString &titre, QLabel **valeur)
{
    auto *cadre = new QFrame(parent);
    cadre->setObjectName(QStringLiteral("carteTdb"));
    cadre->setStyleSheet(QStringLiteral(
        "QFrame#carteTdb { background: #FFFFFF; border: 1px solid #E2E8E7; border-radius: 12px; }"));

    auto *disposition = new QVBoxLayout(cadre);
    disposition->setContentsMargins(16, 12, 16, 12);
    disposition->setSpacing(4);

    auto *legende = new QLabel(titre, cadre);
    legende->setStyleSheet(QStringLiteral("color: #5B6B6A; font-size: 13px;"));
    *valeur = new QLabel(QStringLiteral("—"), cadre);
    (*valeur)->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700;"));

    disposition->addWidget(legende);
    disposition->addWidget(*valeur);
    return cadre;
}

} // namespace

TableauDeBordPage::TableauDeBordPage(QWidget *parent)
    : QWidget(parent)
{
    auto *titre = new QLabel(tr("Tableau de bord"), this);
    titre->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));

    m_erreur = new QLabel(this);
    m_erreur->setStyleSheet(QStringLiteral("color: #B42318;"));
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    auto *cartes = new QHBoxLayout;
    cartes->setSpacing(12);
    cartes->addWidget(creerCarte(this, tr("Solde total"), &m_total));
    cartes->addWidget(creerCarte(this, tr("Revenus du mois"), &m_revenus));
    cartes->addWidget(creerCarte(this, tr("Dépenses du mois"), &m_depenses));
    cartes->addWidget(creerCarte(this, tr("Bilan du mois"), &m_bilan));

    m_comptes = new QListWidget(this);
    m_comptes->setIconSize(QSize(14, 14));
    m_comptes->setSpacing(2);
    m_comptes->setSelectionMode(QAbstractItemView::NoSelection);

    m_dernieres = new QListWidget(this);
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
    m_revenus->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #0F766E;"));
    m_depenses->setText(Formatage::montant(depenses));
    m_depenses->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #B42318;"));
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

    erreur.clear();
    QList<Transaction> toutes = depotTransactions.findAll(&erreur);
    if (!erreur.isEmpty())
        erreurs << erreur;

    std::sort(toutes.begin(), toutes.end(), [](const Transaction &a, const Transaction &b) {
        if (a.date() != b.date())
            return a.date() > b.date();
        return a.time() > b.time();
    });

    m_dernieres->clear();
    const int nombre = qMin(5, toutes.size());
    for (int i = 0; i < nombre; ++i) {
        const Transaction &t = toutes.at(i);
        const Category categorie = parId.value(t.categoryId());
        const qint64 delta = t.montantDelta();

        auto *ligne = new QListWidgetItem(
            QStringLiteral("%1  ·  %2  ·  %3  ·  %4  ·  %5")
                .arg(t.date().toString(QStringLiteral("dd/MM")),
                     t.nom(),
                     categorie.nom(),
                     nomsComptes.value(t.accountId()),
                     Formatage::montantSigne(delta)),
            m_dernieres);
        ligne->setIcon(Formatage::pastille(categorie.couleur()));
        ligne->setForeground(QBrush(QColor(delta >= 0 ? "#0F766E" : "#B42318")));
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
