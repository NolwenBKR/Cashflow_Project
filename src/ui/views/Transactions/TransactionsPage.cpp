#include "TransactionsPage.h"

#include "../../dialogs/TransactionDialog.h"
#include "../../utils/Formatage.h"
#include "../../../core/services/DataNotifier.h"

#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

TransactionsPage::TransactionsPage(QWidget *parent)
    : QWidget(parent)
{
    // --- En-tete : titre + bouton "Nouvelle transaction"
    auto *titre = new QLabel(tr("Transactions"), this);
    titre->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));
    auto *boutonNouvelle = new QPushButton(tr("+ Nouvelle transaction"), this);

    auto *entete = new QHBoxLayout;
    entete->addWidget(titre);
    entete->addStretch();
    entete->addWidget(boutonNouvelle);

    // --- Filtres
    m_filtrePeriode = new QComboBox(this);
    m_filtrePeriode->addItem(tr("Toutes les dates"), 0);
    m_filtrePeriode->addItem(tr("Ce mois-ci"), 1);
    m_filtrePeriode->addItem(tr("Mois dernier"), 2);
    m_filtrePeriode->addItem(tr("Cette année"), 3);

    m_filtreCompte = new QComboBox(this);
    m_filtreCategorie = new QComboBox(this);

    m_filtreType = new QComboBox(this);
    m_filtreType->addItem(tr("Tous les types"), QString());
    m_filtreType->addItem(tr("Dépenses"), Transaction::typeToString(Transaction::Type::Depense));
    m_filtreType->addItem(tr("Revenus"), Transaction::typeToString(Transaction::Type::Approvisionnement));

    // 0 = pas de limite (le texte special s'affiche quand la valeur vaut 0)
    m_montantMin = new QSpinBox(this);
    m_montantMin->setRange(0, 2000000000);
    m_montantMin->setSpecialValueText(tr("Montant min"));
    m_montantMin->setSuffix(QStringLiteral(" FCFA"));
    m_montantMax = new QSpinBox(this);
    m_montantMax->setRange(0, 2000000000);
    m_montantMax->setSpecialValueText(tr("Montant max"));
    m_montantMax->setSuffix(QStringLiteral(" FCFA"));

    m_filtreTexte = new QLineEdit(this);
    m_filtreTexte->setPlaceholderText(tr("Rechercher (nom, description)"));
    m_filtreTexte->setClearButtonEnabled(true);

    auto *boutonEffacer = new QPushButton(tr("Effacer les filtres"), this);

    auto *filtres1 = new QHBoxLayout;
    filtres1->addWidget(m_filtrePeriode);
    filtres1->addWidget(m_filtreCompte);
    filtres1->addWidget(m_filtreCategorie);
    filtres1->addWidget(m_filtreType);

    auto *filtres2 = new QHBoxLayout;
    filtres2->addWidget(m_montantMin);
    filtres2->addWidget(m_montantMax);
    filtres2->addWidget(m_filtreTexte, 1);
    filtres2->addWidget(boutonEffacer);

    // --- Resume
    m_resume = new QLabel(this);
    m_resume->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));

    // --- Tableau
    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({tr("Date"), tr("Nom"), tr("Catégorie"), tr("Compte"), tr("Montant")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    m_boutonModifier = new QPushButton(tr("Modifier"), this);
    m_boutonSupprimer = new QPushButton(tr("Supprimer"), this);
    auto *boutons = new QHBoxLayout;
    boutons->addStretch();
    boutons->addWidget(m_boutonModifier);
    boutons->addWidget(m_boutonSupprimer);

    auto *page = new QVBoxLayout(this);
    page->addLayout(entete);
    page->addLayout(filtres1);
    page->addLayout(filtres2);
    page->addWidget(m_resume);
    page->addWidget(m_table);
    page->addLayout(boutons);

    // --- Connexions
    connect(boutonNouvelle, &QPushButton::clicked, this, &TransactionsPage::creerTransaction);
    connect(m_boutonModifier, &QPushButton::clicked, this, &TransactionsPage::modifierTransaction);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &TransactionsPage::supprimerTransaction);
    connect(boutonEffacer, &QPushButton::clicked, this, &TransactionsPage::effacerFiltres);
    connect(m_table, &QTableWidget::itemDoubleClicked, this, &TransactionsPage::modifierTransaction);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &TransactionsPage::mettreAJourBoutons);

    auto surFiltre = [this] {
        if (!m_chargementEnCours) {
            afficherTransactions();
        }
    };
    connect(m_filtrePeriode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreCompte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreCategorie, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_montantMin, QOverload<int>::of(&QSpinBox::valueChanged), this, surFiltre);
    connect(m_montantMax, QOverload<int>::of(&QSpinBox::valueChanged), this, surFiltre);
    connect(m_filtreTexte, &QLineEdit::textChanged, this, surFiltre);

    // Quand n'importe quel ecran modifie les donnees, on se recharge
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &TransactionsPage::rafraichir);

    rafraichir();
}

void TransactionsPage::rafraichir()
{
    m_chargementEnCours = true;

    QStringList erreurs;
    QString erreur;

    const QList<Compte> comptes = m_comptes.findAll(&erreur);
    if (!erreur.isEmpty()) {
        erreurs << erreur;
    }
    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        erreurs << erreur;
    }
    m_toutes = m_transactions.findAll(&erreur);
    if (!erreur.isEmpty()) {
        erreurs << erreur;
    }
    if (!erreurs.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreurs.join(QStringLiteral("\n")));
    }

    m_comptesParId.clear();
    for (const Compte &compte : comptes) {
        m_comptesParId.insert(compte.id(), compte);
    }
    m_categoriesParId.clear();
    for (const Category &categorie : categories) {
        m_categoriesParId.insert(categorie.id(), categorie);
    }

    // On remplit les listes de filtres en gardant le choix de l'utilisateur
    const int idCompte = m_filtreCompte->currentData().toInt();
    m_filtreCompte->clear();
    m_filtreCompte->addItem(tr("Tous les comptes"), 0);
    for (const Compte &compte : comptes) {
        m_filtreCompte->addItem(Formatage::pastille(compte.couleur()), compte.nom(), compte.id());
    }
    m_filtreCompte->setCurrentIndex(qMax(0, m_filtreCompte->findData(idCompte)));

    const int idCategorie = m_filtreCategorie->currentData().toInt();
    m_filtreCategorie->clear();
    m_filtreCategorie->addItem(tr("Toutes les catégories"), 0);
    for (const Category &categorie : categories) {
        m_filtreCategorie->addItem(Formatage::pastille(categorie.couleur()), categorie.nom(), categorie.id());
    }
    m_filtreCategorie->setCurrentIndex(qMax(0, m_filtreCategorie->findData(idCategorie)));

    m_chargementEnCours = false;
    afficherTransactions();
}

void TransactionsPage::afficherTransactions()
{
    const int idAvant = idSelectionne();

    // --- Periode choisie
    const QDate aujourdhui = QDate::currentDate();
    const QDate premierDuMois(aujourdhui.year(), aujourdhui.month(), 1);
    QDate debut;
    QDate fin;
    switch (m_filtrePeriode->currentData().toInt()) {
    case 1:
        debut = premierDuMois;
        fin = premierDuMois.addMonths(1).addDays(-1);
        break;
    case 2:
        debut = premierDuMois.addMonths(-1);
        fin = premierDuMois.addDays(-1);
        break;
    case 3:
        debut = QDate(aujourdhui.year(), 1, 1);
        fin = QDate(aujourdhui.year(), 12, 31);
        break;
    default:
        break;
    }

    const int idCompte = m_filtreCompte->currentData().toInt();
    const int idCategorie = m_filtreCategorie->currentData().toInt();
    const QString type = m_filtreType->currentData().toString();
    const qint64 montantMin = m_montantMin->value();
    const qint64 montantMax = m_montantMax->value();
    const QString texte = m_filtreTexte->text().trimmed();

    // --- On garde les transactions qui passent tous les filtres
    QList<Transaction> visibles;
    qint64 entrees = 0;
    qint64 sorties = 0;
    for (const Transaction &t : m_toutes) {
        if (debut.isValid() && t.date() < debut) continue;
        if (fin.isValid() && t.date() > fin) continue;
        if (idCompte > 0 && t.accountId() != idCompte) continue;
        if (idCategorie > 0 && t.categoryId() != idCategorie) continue;
        if (!type.isEmpty() && Transaction::typeToString(t.type()) != type) continue;
        if (montantMin > 0 && t.montant() < montantMin) continue;
        if (montantMax > 0 && t.montant() > montantMax) continue;
        if (!texte.isEmpty()
            && !t.nom().contains(texte, Qt::CaseInsensitive)
            && !t.description().contains(texte, Qt::CaseInsensitive)) {
            continue;
        }

        visibles.append(t);
        if (t.type() == Transaction::Type::Approvisionnement) {
            entrees += t.montant();
        } else {
            sorties += t.montant();
        }
    }

    // --- Remplissage du tableau
    m_table->setRowCount(visibles.size());
    int ligneASelectionner = -1;
    for (int ligne = 0; ligne < visibles.size(); ++ligne) {
        const Transaction &t = visibles.at(ligne);
        const Category categorie = m_categoriesParId.value(t.categoryId());
        const Compte compte = m_comptesParId.value(t.accountId());

        auto *itemDate = new QTableWidgetItem(t.date().toString(QStringLiteral("dd/MM/yyyy")));
        itemDate->setData(Qt::UserRole, t.id());

        auto *itemCategorie = new QTableWidgetItem(Formatage::pastille(categorie.couleur()), categorie.nom());

        auto *itemMontant = new QTableWidgetItem(Formatage::montantSigne(t.montantDelta()));
        itemMontant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        itemMontant->setForeground(QColor(t.type() == Transaction::Type::Approvisionnement
                                              ? QStringLiteral("#047857")
                                              : QStringLiteral("#DC2626")));

        m_table->setItem(ligne, 0, itemDate);
        m_table->setItem(ligne, 1, new QTableWidgetItem(t.nom()));
        m_table->setItem(ligne, 2, itemCategorie);
        m_table->setItem(ligne, 3, new QTableWidgetItem(compte.nom()));
        m_table->setItem(ligne, 4, itemMontant);

        if (t.id() == idAvant) {
            ligneASelectionner = ligne;
        }
    }
    if (ligneASelectionner >= 0) {
        m_table->selectRow(ligneASelectionner);
    }

    m_resume->setText(tr("%n transaction(s)", nullptr, visibles.size())
                      + QStringLiteral("  ·  ") + tr("Revenus : %1").arg(Formatage::montantSigne(entrees))
                      + QStringLiteral("  ·  ") + tr("Dépenses : %1").arg(Formatage::montantSigne(-sorties)));

    mettreAJourBoutons();
}

void TransactionsPage::creerTransaction()
{
    // Le dialogue enregistre lui-meme et previent DataNotifier : la page se recharge toute seule
    TransactionDialog dialogue(this);
    dialogue.exec();
}

void TransactionsPage::modifierTransaction()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }

    QString erreur;
    const Transaction transaction = m_transactions.findById(id, &erreur);
    if (transaction.id() <= 0) {
        QMessageBox::warning(this, tr("Erreur"),
                             erreur.isEmpty() ? tr("Transaction introuvable.") : erreur);
        return;
    }

    TransactionDialog dialogue(this);
    dialogue.setTransaction(transaction);
    dialogue.exec();
}

void TransactionsPage::supprimerTransaction()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }

    const QTableWidgetItem *itemNom = m_table->item(m_table->currentRow(), 1);
    const QString nom = itemNom ? itemNom->text() : QString();

    const auto reponse = QMessageBox::question(
        this, tr("Supprimer la transaction"),
        tr("Supprimer la transaction « %1 » ?\n\nCette action est irréversible.").arg(nom),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }

    QString erreur;
    if (!m_transactions.remove(id, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"),
                             tr("Impossible de supprimer la transaction :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void TransactionsPage::effacerFiltres()
{
    m_chargementEnCours = true;
    m_filtrePeriode->setCurrentIndex(0);
    m_filtreCompte->setCurrentIndex(0);
    m_filtreCategorie->setCurrentIndex(0);
    m_filtreType->setCurrentIndex(0);
    m_montantMin->setValue(0);
    m_montantMax->setValue(0);
    m_filtreTexte->clear();
    m_chargementEnCours = false;

    afficherTransactions();
}

void TransactionsPage::mettreAJourBoutons()
{
    const bool selection = idSelectionne() > 0;
    m_boutonModifier->setEnabled(selection);
    m_boutonSupprimer->setEnabled(selection);
}

int TransactionsPage::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0) {
        return -1;
    }
    const QTableWidgetItem *item = m_table->item(ligne, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}
