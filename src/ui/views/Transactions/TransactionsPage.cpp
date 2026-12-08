#include "TransactionsPage.h"

#include "../../dialogs/TransactionDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLocale>
#include <algorithm>

TransactionsPage::TransactionsPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    rafraichir();
}

void TransactionsPage::buildUi()
{
    auto *titre = new QLabel(tr("Transactions"), this);
    titre->setObjectName("pageTitle");
    QFont f = titre->font();
    f.setPointSize(f.pointSize() + 6);
    f.setBold(true);
    titre->setFont(f);

    auto *btnAjouter = new QPushButton(tr("+ Ajouter"), this);
    m_btnModifier = new QPushButton(tr("Modifier"), this);
    m_btnSupprimer = new QPushButton(tr("Supprimer"), this);

    auto *entete = new QHBoxLayout;
    entete->addWidget(titre);
    entete->addStretch();
    entete->addWidget(btnAjouter);
    entete->addWidget(m_btnModifier);
    entete->addWidget(m_btnSupprimer);

    m_filtreCompte = new QComboBox(this);
    m_filtreCategorie = new QComboBox(this);
    m_filtrePeriode = new QCheckBox(tr("Période"), this);
    m_dateFin = new QDateEdit(QDate::currentDate(), this);
    m_dateDebut = new QDateEdit(QDate::currentDate().addMonths(-1), this);
    for (QDateEdit *d : {m_dateDebut, m_dateFin}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        d->setEnabled(false);
    }

    auto *filtres = new QHBoxLayout;
    filtres->addWidget(new QLabel(tr("Compte"), this));
    filtres->addWidget(m_filtreCompte);
    filtres->addWidget(new QLabel(tr("Catégorie"), this));
    filtres->addWidget(m_filtreCategorie);
    filtres->addWidget(m_filtrePeriode);
    filtres->addWidget(m_dateDebut);
    filtres->addWidget(new QLabel(tr("au"), this));
    filtres->addWidget(m_dateFin);
    filtres->addStretch();

    m_table = new Table(this);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QVector<TableColumn<Transaction>> colonnes;

    TableColumn<Transaction> cDate;
    cDate.title = tr("Date");
    cDate.textValue = [](const Transaction &t, int) { return t.date().toString(QStringLiteral("dd/MM/yyyy")); };
    colonnes.append(cDate);

    TableColumn<Transaction> cNom;
    cNom.title = tr("Libellé");
    cNom.textValue = [](const Transaction &t, int) { return t.nom(); };
    colonnes.append(cNom);

    TableColumn<Transaction> cMontant;
    cMontant.title = tr("Montant");
    cMontant.alignment = Qt::AlignRight | Qt::AlignVCenter;
    cMontant.textValue = [this](const Transaction &t, int) { return formaterMontant(t); };
    colonnes.append(cMontant);

    TableColumn<Transaction> cCat;
    cCat.title = tr("Catégorie");
    cCat.textValue = [this](const Transaction &t, int) { return m_nomsCategories.value(t.categoryId()); };
    colonnes.append(cCat);

    TableColumn<Transaction> cCompte;
    cCompte.title = tr("Compte");
    cCompte.textValue = [this](const Transaction &t, int) { return m_nomsComptes.value(t.accountId()); };
    colonnes.append(cCompte);

    m_table->setColumns<Transaction>(colonnes);

    m_info = new QLabel(this);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    layout->addLayout(entete);
    layout->addLayout(filtres);
    layout->addWidget(m_table, 1);
    layout->addWidget(m_info);

    connect(btnAjouter, &QPushButton::clicked, this, &TransactionsPage::onAjouter);
    connect(m_btnModifier, &QPushButton::clicked, this, &TransactionsPage::onModifier);
    connect(m_btnSupprimer, &QPushButton::clicked, this, &TransactionsPage::onSupprimer);
    connect(m_table, &Table::rowDoubleClicked, this, [this](int) { onModifier(); });
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onModifier(); });

    connect(m_filtreCompte, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TransactionsPage::appliquerFiltres);
    connect(m_filtreCategorie, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TransactionsPage::appliquerFiltres);
    connect(m_filtrePeriode, &QCheckBox::toggled, this, [this](bool actif) {
        m_dateDebut->setEnabled(actif);
        m_dateFin->setEnabled(actif);
        appliquerFiltres();
    });
    connect(m_dateDebut, &QDateEdit::dateChanged, this, &TransactionsPage::appliquerFiltres);
    connect(m_dateFin, &QDateEdit::dateChanged, this, &TransactionsPage::appliquerFiltres);
}

void TransactionsPage::chargerReferences()
{
    m_comptes = m_comptesRepo.findAll();
    m_categories = m_categoriesRepo.findAll();

    m_nomsComptes.clear();
    for (const Compte &c : m_comptes)
        m_nomsComptes.insert(c.id(), c.nom());
    m_nomsCategories.clear();
    for (const Category &c : m_categories)
        m_nomsCategories.insert(c.id(), c.nom());

    const int compteCourant = m_filtreCompte->currentData().toInt();
    const int categorieCourante = m_filtreCategorie->currentData().toInt();

    m_filtreCompte->blockSignals(true);
    m_filtreCompte->clear();
    m_filtreCompte->addItem(tr("Tous les comptes"), 0);
    for (const Compte &c : m_comptes)
        m_filtreCompte->addItem(c.nom(), c.id());
    m_filtreCompte->setCurrentIndex(qMax(0, m_filtreCompte->findData(compteCourant)));
    m_filtreCompte->blockSignals(false);

    m_filtreCategorie->blockSignals(true);
    m_filtreCategorie->clear();
    m_filtreCategorie->addItem(tr("Toutes les catégories"), 0);
    for (const Category &c : m_categories)
        m_filtreCategorie->addItem(c.nom(), c.id());
    m_filtreCategorie->setCurrentIndex(qMax(0, m_filtreCategorie->findData(categorieCourante)));
    m_filtreCategorie->blockSignals(false);
}

void TransactionsPage::rafraichir()
{
    chargerReferences();
    appliquerFiltres();
}

void TransactionsPage::appliquerFiltres()
{
    QString erreur;
    QList<Transaction> toutes = m_transactionsRepo.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    const int compteId = m_filtreCompte->currentData().toInt();
    const int categorieId = m_filtreCategorie->currentData().toInt();
    const bool periode = m_filtrePeriode->isChecked();
    const QDate debut = m_dateDebut->date();
    const QDate fin = m_dateFin->date();

    m_affichees.clear();
    for (const Transaction &t : toutes) {
        if (compteId != 0 && t.accountId() != compteId) continue;
        if (categorieId != 0 && t.categoryId() != categorieId) continue;
        if (periode && (t.date() < debut || t.date() > fin)) continue;
        m_affichees.append(t);
    }
    std::sort(m_affichees.begin(), m_affichees.end(),
              [](const Transaction &a, const Transaction &b) {
                  if (a.date() != b.date()) return a.date() > b.date();
                  return a.time() > b.time();
              });

    m_table->setData<Transaction>(QVector<Transaction>::fromList(m_affichees));

    qint64 total = 0;
    for (const Transaction &t : m_affichees)
        total += t.montantDelta();
    m_info->setText(tr("%1 transaction(s) — solde de la sélection : %2 FCFA")
                        .arg(m_affichees.size())
                        .arg(QLocale(QLocale::French).toString(total)));

}

QString TransactionsPage::formaterMontant(const Transaction &t) const
{
    const QString valeur = QLocale(QLocale::French).toString(t.montant());
    return (t.type() == Transaction::Type::Depense ? QStringLiteral("- ") : QStringLiteral("+ "))
           + valeur + QStringLiteral(" FCFA");
}

void TransactionsPage::onAjouter()
{
    TransactionDialog dlg(m_comptes, m_categories, Transaction(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    Transaction t = dlg.transaction();
    QString erreur;
    if (!m_transactionsRepo.create(t, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    rafraichir();
}

void TransactionsPage::onModifier()
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || ligne >= m_affichees.size()) {
        QMessageBox::information(this, tr("Modifier"), tr("Sélectionnez d'abord une transaction."));
        return;
    }
    TransactionDialog dlg(m_comptes, m_categories, m_affichees.at(ligne), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    QString erreur;
    if (!m_transactionsRepo.update(dlg.transaction(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    rafraichir();
}

void TransactionsPage::onSupprimer()
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || ligne >= m_affichees.size()) {
        QMessageBox::information(this, tr("Supprimer"), tr("Sélectionnez d'abord une transaction."));
        return;
    }
    const Transaction &t = m_affichees.at(ligne);
    if (QMessageBox::question(this, tr("Supprimer"),
                              tr("Supprimer la transaction « %1 » ?").arg(t.nom()))
        != QMessageBox::Yes)
        return;
    QString erreur;
    if (!m_transactionsRepo.remove(t.id(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    rafraichir();
}
