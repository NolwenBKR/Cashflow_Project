#include "TransactionsPage.h"

#include "../../dialogs/TransactionDialog.h"
#include "../../components/CategoryBadge.h"
#include "../../components/TagBadge.h"
#include "../../../core/services/DataNotifier.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>

TransactionsPage::TransactionsPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &TransactionsPage::rafraichir);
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

    auto *btnAjouter = new QPushButton(tr("+ Nouvelle transaction"), this);
    btnAjouter->setProperty("variant", QStringLiteral("primary"));
    btnAjouter->setCursor(Qt::PointingHandCursor);
    m_btnModifier = new QPushButton(tr("Modifier"), this);
    m_btnSupprimer = new QPushButton(tr("Supprimer"), this);
    m_btnModifier->setProperty("variant", QStringLiteral("secondary"));
    m_btnSupprimer->setProperty("variant", QStringLiteral("secondary"));
    m_btnModifier->setEnabled(false);
    m_btnSupprimer->setEnabled(false);

    auto *entete = new QHBoxLayout;
    entete->addWidget(titre);
    entete->addStretch();
    entete->addWidget(btnAjouter);
    entete->addWidget(m_btnModifier);
    entete->addWidget(m_btnSupprimer);

    // Ligne 1 de filtres : Compte, Catégorie, Type, Période
    m_filtreCompte = new QComboBox(this);
    m_filtreCategorie = new QComboBox(this);

    m_filtreType = new QComboBox(this);
    m_filtreType->addItem(tr("Tous les types"), -1);
    m_filtreType->addItem(tr("Dépenses"), static_cast<int>(Transaction::Type::Depense));
    m_filtreType->addItem(tr("Approvisionnements"), static_cast<int>(Transaction::Type::Approvisionnement));

    m_filtrePeriode = new QCheckBox(tr("Période"), this);
    m_dateFin = new QDateEdit(QDate::currentDate(), this);
    m_dateDebut = new QDateEdit(QDate::currentDate().addMonths(-1), this);
    for (QDateEdit *d : {m_dateDebut, m_dateFin}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        d->setEnabled(false);
    }

    auto *filtres1 = new QHBoxLayout;
    filtres1->addWidget(new QLabel(tr("Compte"), this));
    filtres1->addWidget(m_filtreCompte);
    filtres1->addWidget(new QLabel(tr("Catégorie"), this));
    filtres1->addWidget(m_filtreCategorie);
    filtres1->addWidget(new QLabel(tr("Type"), this));
    filtres1->addWidget(m_filtreType);
    filtres1->addWidget(m_filtrePeriode);
    filtres1->addWidget(m_dateDebut);
    filtres1->addWidget(new QLabel(tr("au"), this));
    filtres1->addWidget(m_dateFin);
    filtres1->addStretch();

    // Ligne 2 de filtres : Montants min/max, Recherche texte, Réinitialiser
    m_montantMin = new QSpinBox(this);
    m_montantMin->setRange(0, 2000000000);
    m_montantMin->setSpecialValueText(tr("Montant min"));
    m_montantMin->setSuffix(QStringLiteral(" FCFA"));
    m_montantMin->setGroupSeparatorShown(true);

    m_montantMax = new QSpinBox(this);
    m_montantMax->setRange(0, 2000000000);
    m_montantMax->setSpecialValueText(tr("Montant max"));
    m_montantMax->setSuffix(QStringLiteral(" FCFA"));
    m_montantMax->setGroupSeparatorShown(true);

    m_filtreTexte = new QLineEdit(this);
    m_filtreTexte->setPlaceholderText(tr("Rechercher (libellé, description)..."));
    m_filtreTexte->setClearButtonEnabled(true);

    auto *btnResetFiltres = new QPushButton(tr("Réinitialiser"), this);

    auto *filtres2 = new QHBoxLayout;
    filtres2->addWidget(m_montantMin);
    filtres2->addWidget(m_montantMax);
    filtres2->addWidget(m_filtreTexte, 1);
    filtres2->addWidget(btnResetFiltres);

    m_table = new Table(this);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setFocusPolicy(Qt::StrongFocus);
    m_table->setAlternatingRowColors(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QVector<TableColumn<Transaction>> colonnes;

    TableColumn<Transaction> cDate;
    cDate.title = tr("Date");
    cDate.resizeMode = QHeaderView::Fixed;
    cDate.fixedWidth = 105;
    cDate.textValue = [](const Transaction &t, int) {
        return t.date().toString(QStringLiteral("dd/MM/yyyy"));
    };
    colonnes.append(cDate);

    TableColumn<Transaction> cNom;
    cNom.title = tr("Libellé");
    cNom.textValue = [](const Transaction &t, int) { return t.nom(); };
    colonnes.append(cNom);

    TableColumn<Transaction> cMontant;
    cMontant.title = tr("Montant");
    cMontant.resizeMode = QHeaderView::Fixed;
    cMontant.fixedWidth = 135;
    cMontant.alignment = Qt::AlignRight | Qt::AlignVCenter;
    cMontant.textValue = [this](const Transaction &t, int) { return formaterMontant(t); };
    colonnes.append(cMontant);

    TableColumn<Transaction> cCat;
    cCat.title = tr("Catégorie");
    cCat.resizeMode = QHeaderView::Fixed;
    cCat.fixedWidth = 160;
    cCat.renderCell = [this](const Transaction &t, int, QWidget *parent) -> QWidget * {
        auto *cell = new QWidget(parent);
        cell->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *layout = new QHBoxLayout(cell);
        layout->setContentsMargins(4, 0, 4, 0);
        layout->addWidget(new CategoryBadge(m_nomsCategories.value(t.categoryId(), tr("Sans catégorie")),
                                            m_couleursCategories.value(t.categoryId()),
                                            cell));
        layout->addStretch();
        return cell;
    };
    colonnes.append(cCat);

    TableColumn<Transaction> cEtiquettes;
    cEtiquettes.title = tr("Étiquettes");
    cEtiquettes.resizeMode = QHeaderView::Stretch;
    cEtiquettes.renderCell = [this](const Transaction &t, int, QWidget *parent) -> QWidget * {
        auto *badges = new QWidget(parent);
        badges->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *layout = new QHBoxLayout(badges);
        layout->setContentsMargins(4, 0, 4, 0);
        layout->setSpacing(6);
        QStringList noms;
        int affichees = 0;
        for (int id : t.etiquetteIds()) {
            if (m_nomsEtiquettes.contains(id)) {
                noms.append(m_nomsEtiquettes.value(id));
                if (affichees >= 2)
                    continue;
                layout->addWidget(new TagBadge(m_nomsEtiquettes.value(id),
                                               m_couleursEtiquettes.value(id),
                                               badges));
                ++affichees;
            }
        }
        if (affichees == 0) {
            auto *sansEtiquette = new QLabel(QStringLiteral("—"), badges);
            sansEtiquette->setProperty("role", QStringLiteral("muted"));
            layout->addWidget(sansEtiquette);
        } else if (noms.size() > affichees) {
            auto *reste = new QLabel(QStringLiteral("+%1").arg(noms.size() - affichees), badges);
            reste->setProperty("role", QStringLiteral("muted"));
            layout->addWidget(reste);
        }
        badges->setToolTip(noms.join(QStringLiteral(", ")));
        layout->addStretch();
        return badges;
    };
    colonnes.append(cEtiquettes);

    TableColumn<Transaction> cCompte;
    cCompte.title = tr("Compte");
    cCompte.resizeMode = QHeaderView::Fixed;
    cCompte.fixedWidth = 140;
    cCompte.textValue = [this](const Transaction &t, int) {
        return m_nomsComptes.value(t.accountId());
    };
    colonnes.append(cCompte);

    m_table->setColumns<Transaction>(colonnes);

    m_info = new QLabel(this);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    layout->addLayout(entete);
    auto *sousTitre = new QLabel(tr("Suivez vos revenus et dépenses. Utilisez les filtres pour retrouver une opération."), this);
    sousTitre->setProperty("role", QStringLiteral("muted"));
    sousTitre->setWordWrap(true);
    layout->addWidget(sousTitre);
    layout->addLayout(filtres1);
    layout->addLayout(filtres2);
    layout->addWidget(m_table, 1);
    layout->addWidget(m_info);

    connect(btnAjouter, &QPushButton::clicked, this, &TransactionsPage::onAjouter);
    connect(m_btnModifier, &QPushButton::clicked, this, &TransactionsPage::onModifier);
    connect(m_btnSupprimer, &QPushButton::clicked, this, &TransactionsPage::onSupprimer);
    connect(btnResetFiltres, &QPushButton::clicked, this, &TransactionsPage::reinitialiserFiltres);
    connect(m_table, &Table::rowDoubleClicked, this, [this](int) { onModifier(); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this] {
        const bool selection = !m_table->selectedItems().isEmpty();
        m_btnModifier->setEnabled(selection);
        m_btnSupprimer->setEnabled(selection);
    });

    auto surFiltre = [this] {
        if (!m_chargementEnCours) {
            appliquerFiltres();
        }
    };

    connect(m_filtreCompte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreCategorie, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtrePeriode, &QCheckBox::toggled, this, [this](bool actif) {
        m_dateDebut->setEnabled(actif);
        m_dateFin->setEnabled(actif);
        if (!m_chargementEnCours) {
            appliquerFiltres();
        }
    });
    connect(m_dateDebut, &QDateEdit::dateChanged, this, surFiltre);
    connect(m_dateFin, &QDateEdit::dateChanged, this, surFiltre);
    connect(m_montantMin, QOverload<int>::of(&QSpinBox::valueChanged), this, surFiltre);
    connect(m_montantMax, QOverload<int>::of(&QSpinBox::valueChanged), this, surFiltre);
    connect(m_filtreTexte, &QLineEdit::textChanged, this, surFiltre);
}

bool TransactionsPage::chargerReferences(QString *errorMessage)
{
    m_comptes = m_comptesRepo.findAll(errorMessage);
    if (errorMessage && !errorMessage->isEmpty()) return false;
    m_categories = m_categoriesRepo.findAll(errorMessage);
    if (errorMessage && !errorMessage->isEmpty()) return false;
    m_etiquettes = m_etiquettesRepo.findAll(errorMessage);
    if (errorMessage && !errorMessage->isEmpty()) return false;

    m_nomsComptes.clear();
    for (const Compte &c : m_comptes) {
        m_nomsComptes.insert(c.id(), c.nom());
    }

    m_nomsCategories.clear();
    m_couleursCategories.clear();
    for (const Category &c : m_categories) {
        m_nomsCategories.insert(c.id(), c.nom());
        m_couleursCategories.insert(c.id(), c.couleur());
    }
    m_nomsEtiquettes.clear();
    m_couleursEtiquettes.clear();
    for (const Etiquette &etiquette : m_etiquettes) {
        m_nomsEtiquettes.insert(etiquette.id(), etiquette.nom());
        m_couleursEtiquettes.insert(etiquette.id(), etiquette.couleur());
    }

    const int compteCourant = m_filtreCompte->currentData().toInt();
    const int categorieCourante = m_filtreCategorie->currentData().toInt();

    m_filtreCompte->blockSignals(true);
    m_filtreCompte->clear();
    m_filtreCompte->addItem(tr("Tous les comptes"), 0);
    for (const Compte &c : m_comptes) {
        m_filtreCompte->addItem(c.nom(), c.id());
    }
    m_filtreCompte->setCurrentIndex(qMax(0, m_filtreCompte->findData(compteCourant)));
    m_filtreCompte->blockSignals(false);

    m_filtreCategorie->blockSignals(true);
    m_filtreCategorie->clear();
    m_filtreCategorie->addItem(tr("Toutes les catégories"), 0);
    for (const Category &c : m_categories) {
        m_filtreCategorie->addItem(c.nom(), c.id());
    }
    m_filtreCategorie->setCurrentIndex(qMax(0, m_filtreCategorie->findData(categorieCourante)));
    m_filtreCategorie->blockSignals(false);
    return true;
}

void TransactionsPage::rafraichir()
{
    m_chargementEnCours = true;
    QString erreur;
    if (!chargerReferences(&erreur)) {
        m_chargementEnCours = false;
        QMessageBox::warning(this, tr("Erreur"),
                             tr("Impossible de charger les références :\n%1").arg(erreur));
        return;
    }

    m_toutes = m_transactionsRepo.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
    }

    m_chargementEnCours = false;
    appliquerFiltres();
}

void TransactionsPage::appliquerFiltres()
{
    const int compteId = m_filtreCompte->currentData().toInt();
    const int categorieId = m_filtreCategorie->currentData().toInt();
    const int typeFiltre = m_filtreType->currentData().toInt();
    const bool periode = m_filtrePeriode->isChecked();
    const QDate debut = m_dateDebut->date();
    const QDate fin = m_dateFin->date();
    const qint64 minUnites = static_cast<qint64>(m_montantMin->value()) * TransactionFormat::Diviseur;
    const qint64 maxUnites = static_cast<qint64>(m_montantMax->value()) * TransactionFormat::Diviseur;
    const QString texte = m_filtreTexte->text().trimmed();
    const bool bornesInvalides = (periode && debut > fin) || (maxUnites > 0 && minUnites > maxUnites);

    qint64 totalEntrees = 0;
    qint64 totalSorties = 0;
    qint64 soldeSelection = 0;

    m_affichees.clear();
    for (const Transaction &t : m_toutes) {
        if (bornesInvalides) break;
        if (compteId != 0 && t.accountId() != compteId) continue;
        if (categorieId != 0 && t.categoryId() != categorieId) continue;
        if (typeFiltre != -1 && static_cast<int>(t.type()) != typeFiltre) continue;
        if (periode && (t.date() < debut || t.date() > fin)) continue;
        if (minUnites > 0 && t.montant() < minUnites) continue;
        if (maxUnites > 0 && t.montant() > maxUnites) continue;
        if (!texte.isEmpty()
            && !t.nom().contains(texte, Qt::CaseInsensitive)
            && !t.description().contains(texte, Qt::CaseInsensitive)) {
            continue;
        }

        m_affichees.append(t);
        soldeSelection += t.montantDelta();
        if (t.type() == Transaction::Type::Approvisionnement) {
            totalEntrees += t.montant();
        } else {
            totalSorties += t.montant();
        }
    }

    std::sort(m_affichees.begin(), m_affichees.end(),
              [](const Transaction &a, const Transaction &b) {
                  if (a.date() != b.date()) return a.date() > b.date();
                  if (a.time() != b.time()) return a.time() > b.time();
                  return a.id() > b.id();
              });

    m_table->clearSelection();
    m_table->setData<Transaction>(QVector<Transaction>::fromList(m_affichees));
    m_table->clearSelection();
    m_btnModifier->setEnabled(false);
    m_btnSupprimer->setEnabled(false);

    const QLocale fr(QLocale::French);
    if (bornesInvalides) { m_info->setText(tr("Filtres invalides : vérifiez les dates et les montants minimum/maximum.")); return; }
    m_info->setText(
        tr("%1 transaction(s) — Entrées : +%2 FCFA · Dépenses : -%3 FCFA · Solde sélection : %4 FCFA")
            .arg(m_affichees.size())
            .arg(fr.toString(totalEntrees / TransactionFormat::Diviseur))
            .arg(fr.toString(totalSorties / TransactionFormat::Diviseur))
            .arg(fr.toString(soldeSelection / TransactionFormat::Diviseur)));
}

void TransactionsPage::reinitialiserFiltres()
{
    m_chargementEnCours = true;
    m_filtreCompte->setCurrentIndex(0);
    m_filtreCategorie->setCurrentIndex(0);
    m_filtreType->setCurrentIndex(0);
    m_filtrePeriode->setChecked(false);
    m_dateDebut->setDate(QDate::currentDate().addMonths(-1));
    m_dateFin->setDate(QDate::currentDate());
    m_montantMin->setValue(0);
    m_montantMax->setValue(0);
    m_filtreTexte->clear();
    m_chargementEnCours = false;

    appliquerFiltres();
}

QString TransactionsPage::formaterMontant(const Transaction &t) const
{
    const double montantAffichage = double(t.montant()) / TransactionFormat::Diviseur;
    const QString valeur = (TransactionFormat::Diviseur == 1)
                               ? QLocale(QLocale::French).toString(qRound64(montantAffichage))
                               : QLocale(QLocale::French).toString(montantAffichage, 'f', 2);
    return (t.type() == Transaction::Type::Depense ? QStringLiteral("- ") : QStringLiteral("+ "))
           + valeur + QStringLiteral(" FCFA");
}

void TransactionsPage::onAjouter()
{
    QString erreur;
    if (!chargerReferences(&erreur)) {
        QMessageBox::warning(this, tr("Erreur"),
                             tr("Impossible de charger les références :\n%1").arg(erreur));
        return;
    }
    if (m_comptes.isEmpty()) {
        QMessageBox::information(this, tr("Aucun compte"),
                                 tr("Créez d’abord un compte dans la rubrique Comptes."));
        return;
    }
    if (m_categories.isEmpty()) {
        QMessageBox::information(this, tr("Aucune catégorie"),
                                 tr("Créez d’abord une catégorie dans la rubrique Catégories."));
        return;
    }
    TransactionDialog dlg(m_comptes, m_categories, m_etiquettes, Transaction(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Transaction t = dlg.transaction();
    if (!m_transactionsRepo.create(t, &erreur)) {
        QMessageBox::warning(this, tr("Enregistrement impossible"),
                             tr("La transaction n’a pas été créée :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
    const bool visible = std::any_of(m_affichees.cbegin(), m_affichees.cend(),
                                     [&t](const Transaction &item) { return item.id() == t.id(); });
    if (!visible) {
        reinitialiserFiltres();
    }
}

void TransactionsPage::onModifier()
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || ligne >= m_affichees.size()) {
        QMessageBox::information(this, tr("Modifier"), tr("Sélectionnez d'abord une transaction."));
        return;
    }

    TransactionDialog dlg(m_comptes, m_categories, m_etiquettes, m_affichees.at(ligne), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    QString erreur;
    if (!m_transactionsRepo.update(dlg.transaction(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    DataNotifier::instance().notifier();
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
        != QMessageBox::Yes) {
        return;
    }

    QString erreur;
    if (!m_transactionsRepo.remove(t.id(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    DataNotifier::instance().notifier();
}
