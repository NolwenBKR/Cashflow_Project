#include "TransactionsPage.h"

#include "../../../core/router/AppRouter.h"
#include "../../components/CategoryBadge.h"
#include "../../components/Icon.h"
#include "../../components/IconButton.h"
#include "../../components/PageHeader.h"
#include "../../components/TagBadge.h"
#include "../../dialogs/TransactionDialog.h"
#include "../../../core/services/DataNotifier.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QFrame>
#include <QFont>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPalette>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>

namespace {

constexpr int TransactionsPerPage = 10;

void setButtonIcon(QPushButton *button, const QString &iconName, const QSize &size = QSize(16, 16))
{
    button->setIcon(Icon::createQIcon(iconName, button->palette().color(QPalette::ButtonText), size));
    button->setIconSize(size);
}

QLabel *createFilterLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setProperty("role", QStringLiteral("muted"));
    return label;
}

} // namespace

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
    auto *entete = new PageHeader(
        tr("Transactions"),
        tr("Suivez vos revenus et dépenses. Utilisez les filtres pour retrouver une opération."),
        this);

    auto *btnImporter = new QPushButton(tr("Importer"), this);
    auto *btnExporter = new QPushButton(tr("Exporter"), this);
    auto *btnAjouter = new QPushButton(tr("Nouvelle transaction"), this);
    btnImporter->setProperty("variant", QStringLiteral("secondary"));
    btnExporter->setProperty("variant", QStringLiteral("secondary"));
    btnAjouter->setProperty("variant", QStringLiteral("primary"));
    setButtonIcon(btnImporter, QStringLiteral("arrow-down-to-line"));
    setButtonIcon(btnExporter, QStringLiteral("download"));
    setButtonIcon(btnAjouter, QStringLiteral("plus"));
    btnImporter->setCursor(Qt::PointingHandCursor);
    btnExporter->setCursor(Qt::PointingHandCursor);
    btnAjouter->setCursor(Qt::PointingHandCursor);
    entete->actionsLayout()->addWidget(btnImporter);
    entete->actionsLayout()->addWidget(btnExporter);
    entete->actionsLayout()->addWidget(btnAjouter);

    auto *filtres = new QFrame(this);
    filtres->setProperty("role", QStringLiteral("card"));
    auto *filtresLayout = new QGridLayout(filtres);
    filtresLayout->setContentsMargins(0, 0, 0, 0);
    filtresLayout->setHorizontalSpacing(12);
    filtresLayout->setVerticalSpacing(8);

    m_filtreTexte = new QLineEdit(filtres);
    m_filtreTexte->setPlaceholderText(tr("Rechercher une description..."));
    m_filtreTexte->setClearButtonEnabled(true);
    m_filtreTexte->addAction(
        Icon::createQIcon(QStringLiteral("search"), QColor(QStringLiteral("#9AA8A7")), QSize(16, 16)),
        QLineEdit::LeadingPosition);

    const QDate premierJourMoisCourant = QDate::currentDate().addDays(1 - QDate::currentDate().day());
    const QDate dernierJourMoisPrecedent = premierJourMoisCourant.addDays(-1);
    const QDate premierJourMoisPrecedent(
        dernierJourMoisPrecedent.year(), dernierJourMoisPrecedent.month(), 1);
    m_dateDebut = new QDateEdit(premierJourMoisPrecedent, filtres);
    m_dateFin = new QDateEdit(dernierJourMoisPrecedent, filtres);
    for (QDateEdit *d : {m_dateDebut, m_dateFin}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    }

    m_filtreCompte = new QComboBox(filtres);
    m_filtreCategorie = new QComboBox(filtres);
    m_filtreEtiquette = new QComboBox(filtres);

    filtresLayout->addWidget(createFilterLabel(tr("Recherche"), filtres), 0, 0);
    filtresLayout->addWidget(createFilterLabel(tr("Du"), filtres), 0, 1);
    filtresLayout->addWidget(createFilterLabel(tr("Au"), filtres), 0, 2);
    filtresLayout->addWidget(createFilterLabel(tr("Compte"), filtres), 0, 3);
    filtresLayout->addWidget(m_filtreTexte, 1, 0);
    filtresLayout->addWidget(m_dateDebut, 1, 1);
    filtresLayout->addWidget(m_dateFin, 1, 2);
    filtresLayout->addWidget(m_filtreCompte, 1, 3);

    filtresLayout->addWidget(createFilterLabel(tr("Catégorie"), filtres), 2, 0, 1, 4);
    filtresLayout->addWidget(m_filtreCategorie, 3, 0, 1, 4);

    m_groupeType = new QButtonGroup(this);
    m_groupeType->setExclusive(true);
    auto creerBoutonType = [this](const QString &texte) {
        auto *bouton = new QPushButton(texte);
        bouton->setCheckable(true);
        bouton->setProperty("role", QStringLiteral("filter-pill"));
        m_groupeType->addButton(bouton);
        return bouton;
    };
    m_btnTypeTous = creerBoutonType(tr("Tous"));
    m_btnTypeRevenus = creerBoutonType(tr("Revenus"));
    m_btnTypeDepenses = creerBoutonType(tr("Dépenses"));
    m_btnTypeTous->setChecked(true);

    auto *typeLayout = new QHBoxLayout;
    typeLayout->setContentsMargins(0, 0, 0, 0);
    typeLayout->setSpacing(0);
    typeLayout->addWidget(m_btnTypeTous);
    typeLayout->addWidget(m_btnTypeRevenus);
    typeLayout->addWidget(m_btnTypeDepenses);

    m_montantMin = new QSpinBox(filtres);
    m_montantMin->setRange(0, 2000000000);
    m_montantMin->setSpecialValueText(QStringLiteral("0"));
    m_montantMin->setSuffix(QStringLiteral(" FCFA"));
    m_montantMin->setGroupSeparatorShown(true);

    m_montantMax = new QSpinBox(filtres);
    m_montantMax->setRange(0, 2000000000);
    m_montantMax->setSpecialValueText(tr("Illimité"));
    m_montantMax->setSuffix(QStringLiteral(" FCFA"));
    m_montantMax->setGroupSeparatorShown(true);

    filtresLayout->addWidget(createFilterLabel(tr("Type"), filtres), 4, 0);
    filtresLayout->addWidget(createFilterLabel(tr("Montant min."), filtres), 4, 1);
    filtresLayout->addWidget(createFilterLabel(tr("Montant max."), filtres), 4, 2);
    filtresLayout->addWidget(createFilterLabel(tr("Étiquette"), filtres), 4, 3);
    filtresLayout->addLayout(typeLayout, 5, 0);
    filtresLayout->addWidget(m_montantMin, 5, 1);
    filtresLayout->addWidget(m_montantMax, 5, 2);
    filtresLayout->addWidget(m_filtreEtiquette, 5, 3);
    filtresLayout->setColumnStretch(0, 3);
    filtresLayout->setColumnStretch(1, 2);
    filtresLayout->setColumnStretch(2, 2);
    filtresLayout->setColumnStretch(3, 2);

    auto *btnResetFiltres = new QPushButton(tr("Effacer les filtres"), filtres);
    btnResetFiltres->setProperty("variant", QStringLiteral("secondary"));
    setButtonIcon(btnResetFiltres, QStringLiteral("rotate-ccw"));
    filtresLayout->addWidget(btnResetFiltres, 6, 0, 1, 4, Qt::AlignLeft);

    m_resumeCompte = new QLabel(this);
    QFont resumeFont = m_resumeCompte->font();
    resumeFont.setBold(true);
    m_resumeCompte->setFont(resumeFont);
    auto *labelRevenus = createFilterLabel(tr("Revenus"), this);
    m_resumeRevenus = new QLabel(this);
    m_resumeRevenus->setProperty("role", QStringLiteral("financial-positive"));
    auto *labelDepenses = createFilterLabel(tr("Dépenses"), this);
    m_resumeDepenses = new QLabel(this);
    m_resumeDepenses->setProperty("role", QStringLiteral("financial-negative"));
    auto *labelSolde = createFilterLabel(tr("Solde"), this);
    m_resumeSolde = new QLabel(this);

    m_table = new Table(this);
    m_table->setProperty("role", QStringLiteral("table"));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setFocusPolicy(Qt::StrongFocus);
    m_table->setAlternatingRowColors(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setDefaultSectionSize(44);
    m_table->verticalHeader()->setMinimumSectionSize(40);

    QVector<TableColumn<Transaction>> colonnes;

    TableColumn<Transaction> cDate;
    cDate.title = tr("DATE");
    cDate.resizeMode = QHeaderView::Fixed;
    cDate.fixedWidth = 94;
    cDate.textValue = [](const Transaction &t, int) {
        return t.date().toString(QStringLiteral("dd/MM/yyyy"));
    };
    colonnes.append(cDate);

    TableColumn<Transaction> cDescription;
    cDescription.title = tr("DESCRIPTION");
    cDescription.textValue = [](const Transaction &t, int) { return t.nom(); };
    colonnes.append(cDescription);

    TableColumn<Transaction> cCat;
    cCat.title = tr("CATÉGORIE");
    cCat.resizeMode = QHeaderView::Fixed;
    cCat.fixedWidth = 125;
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
    cEtiquettes.title = tr("ÉTIQUETTES");
    cEtiquettes.resizeMode = QHeaderView::Fixed;
    cEtiquettes.fixedWidth = 128;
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
    cCompte.title = tr("COMPTE");
    cCompte.resizeMode = QHeaderView::Fixed;
    cCompte.fixedWidth = 108;
    cCompte.textValue = [this](const Transaction &t, int) {
        return m_nomsComptes.value(t.accountId());
    };
    colonnes.append(cCompte);

    TableColumn<Transaction> cMontant;
    cMontant.title = tr("MONTANT");
    cMontant.resizeMode = QHeaderView::Fixed;
    cMontant.fixedWidth = 120;
    cMontant.renderCell = [this](const Transaction &t, int, QWidget *parent) -> QWidget * {
        auto *montant = new QLabel(formaterMontant(t), parent);
        montant->setProperty(
            "role", t.type() == Transaction::Type::Depense
                        ? QStringLiteral("financial-negative")
                        : QStringLiteral("financial-positive"));
        montant->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        montant->setContentsMargins(0, 0, 12, 0);
        return montant;
    };
    colonnes.append(cMontant);

    TableColumn<Transaction> cActions;
    cActions.title = QString();
    cActions.resizeMode = QHeaderView::Fixed;
    cActions.fixedWidth = 72;
    cActions.renderCell = [this](const Transaction &t, int, QWidget *parent) -> QWidget * {
        auto *actions = new QWidget(parent);
        auto *actionsLayout = new QHBoxLayout(actions);
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(4);
        actionsLayout->setAlignment(Qt::AlignCenter);

        auto *modifier = new IconButton(QStringLiteral("pencil"), tr("Modifier"), actions);
        auto *supprimer = new IconButton(QStringLiteral("trash"), tr("Supprimer"), actions);
        const int transactionId = t.id();
        connect(modifier, &QPushButton::clicked, this, [this, transactionId] {
            modifierTransaction(transactionId);
        });
        connect(supprimer, &QPushButton::clicked, this, [this, transactionId] {
            supprimerTransaction(transactionId);
        });

        actionsLayout->addWidget(modifier);
        actionsLayout->addWidget(supprimer);
        return actions;
    };
    colonnes.append(cActions);

    m_table->setColumns<Transaction>(colonnes);

    auto *resume = new QHBoxLayout;
    resume->setSpacing(12);
    resume->addWidget(m_resumeCompte);
    resume->addWidget(labelRevenus);
    resume->addWidget(m_resumeRevenus);
    resume->addWidget(labelDepenses);
    resume->addWidget(m_resumeDepenses);
    resume->addWidget(labelSolde);
    resume->addWidget(m_resumeSolde);
    resume->addStretch();

    m_info = new QLabel(this);
    m_info->setProperty("role", QStringLiteral("error-message"));
    m_info->setWordWrap(true);
    m_info->hide();

    auto *carteTableau = new QFrame(this);
    carteTableau->setProperty("role", QStringLiteral("card"));
    auto *tableauLayout = new QVBoxLayout(carteTableau);
    tableauLayout->setContentsMargins(0, 0, 0, 0);
    tableauLayout->setSpacing(8);
    tableauLayout->addWidget(m_table, 1);

    auto *pagination = new QHBoxLayout;
    m_infoPagination = new QLabel(this);
    m_infoPagination->setProperty("role", QStringLiteral("muted"));
    m_btnPrecedent = new QPushButton(tr("Précédent"), this);
    m_btnSuivant = new QPushButton(tr("Suivant"), this);
    m_btnPrecedent->setProperty("variant", QStringLiteral("secondary"));
    m_btnSuivant->setProperty("variant", QStringLiteral("secondary"));
    setButtonIcon(m_btnPrecedent, QStringLiteral("chevron-left"));
    setButtonIcon(m_btnSuivant, QStringLiteral("chevron-right"));
    pagination->addWidget(m_infoPagination);
    pagination->addStretch();
    pagination->addWidget(m_btnPrecedent);
    pagination->addWidget(m_btnSuivant);
    tableauLayout->addLayout(pagination);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);
    layout->addWidget(entete);
    layout->addWidget(filtres);
    layout->addLayout(resume);
    layout->addWidget(m_info);
    layout->addWidget(carteTableau, 1);

    connect(btnAjouter, &QPushButton::clicked, this, &TransactionsPage::onAjouter);
    connect(btnImporter, &QPushButton::clicked, this, [] {
        AppRouter::instance().navigateTo(QStringLiteral("import_export"));
    });
    connect(btnExporter, &QPushButton::clicked, this, [] {
        AppRouter::instance().navigateTo(QStringLiteral("import_export"));
    });
    connect(btnResetFiltres, &QPushButton::clicked, this, &TransactionsPage::reinitialiserFiltres);
    connect(m_table, &Table::rowDoubleClicked, this, &TransactionsPage::onModifier);
    connect(m_btnPrecedent, &QPushButton::clicked, this, [this] {
        if (m_pageCourante > 0) {
            --m_pageCourante;
            appliquerFiltres();
        }
    });
    connect(m_btnSuivant, &QPushButton::clicked, this, [this] {
        ++m_pageCourante;
        appliquerFiltres();
    });

    auto surFiltre = [this] {
        if (!m_chargementEnCours) {
            m_pageCourante = 0;
            appliquerFiltres();
        }
    };

    connect(m_filtreCompte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreCategorie, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_filtreEtiquette, QOverload<int>::of(&QComboBox::currentIndexChanged), this, surFiltre);
    connect(m_btnTypeTous, &QPushButton::clicked, this, [this] {
        m_typeFiltre = -1;
        if (!m_chargementEnCours) {
            m_pageCourante = 0;
            appliquerFiltres();
        }
    });
    connect(m_btnTypeRevenus, &QPushButton::clicked, this, [this] {
        m_typeFiltre = static_cast<int>(Transaction::Type::Approvisionnement);
        if (!m_chargementEnCours) {
            m_pageCourante = 0;
            appliquerFiltres();
        }
    });
    connect(m_btnTypeDepenses, &QPushButton::clicked, this, [this] {
        m_typeFiltre = static_cast<int>(Transaction::Type::Depense);
        if (!m_chargementEnCours) {
            m_pageCourante = 0;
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
    const int etiquetteCourante = m_filtreEtiquette->currentData().toInt();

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

    m_filtreEtiquette->blockSignals(true);
    m_filtreEtiquette->clear();
    m_filtreEtiquette->addItem(tr("Toutes les étiquettes"), 0);
    for (const Etiquette &etiquette : m_etiquettes) {
        m_filtreEtiquette->addItem(etiquette.nom(), etiquette.id());
    }
    m_filtreEtiquette->setCurrentIndex(qMax(0, m_filtreEtiquette->findData(etiquetteCourante)));
    m_filtreEtiquette->blockSignals(false);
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
    const int etiquetteId = m_filtreEtiquette->currentData().toInt();
    const QDate debut = m_dateDebut->date();
    const QDate fin = m_dateFin->date();
    const qint64 minUnites = static_cast<qint64>(m_montantMin->value()) * TransactionFormat::Diviseur;
    const qint64 maxUnites = static_cast<qint64>(m_montantMax->value()) * TransactionFormat::Diviseur;
    const QString texte = m_filtreTexte->text().trimmed();
    const bool bornesInvalides = debut > fin || (maxUnites > 0 && minUnites > maxUnites);

    qint64 totalEntrees = 0;
    qint64 totalSorties = 0;
    qint64 soldeSelection = 0;

    m_affichees.clear();
    if (!bornesInvalides) {
        for (const Transaction &t : m_toutes) {
            if (compteId != 0 && t.accountId() != compteId) continue;
            if (categorieId != 0 && t.categoryId() != categorieId) continue;
            if (etiquetteId != 0 && !t.etiquetteIds().contains(etiquetteId)) continue;
            if (m_typeFiltre != -1 && static_cast<int>(t.type()) != m_typeFiltre) continue;
            if (t.date() < debut || t.date() > fin) continue;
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
    }

    std::sort(m_affichees.begin(), m_affichees.end(),
              [](const Transaction &a, const Transaction &b) {
                  if (a.date() != b.date()) return a.date() > b.date();
                  if (a.time() != b.time()) return a.time() > b.time();
                  return a.id() > b.id();
              });

    const int nombrePages = qMax(1, (m_affichees.size() + TransactionsPerPage - 1) / TransactionsPerPage);
    m_pageCourante = qBound(0, m_pageCourante, nombrePages - 1);
    const int debutPage = m_pageCourante * TransactionsPerPage;
    const int finPage = qMin(debutPage + TransactionsPerPage, m_affichees.size());
    QVector<Transaction> transactionsPage;
    for (int i = debutPage; i < finPage; ++i) {
        transactionsPage.append(m_affichees.at(i));
    }

    m_table->setData<Transaction>(transactionsPage);
    m_table->clearSelection();

    m_resumeCompte->setText(
        m_affichees.size() == 1
            ? tr("1 transaction trouvée")
            : tr("%1 transactions trouvées").arg(m_affichees.size()));
    m_resumeRevenus->setText(formaterSomme(totalEntrees, QStringLiteral("+ ")));
    m_resumeDepenses->setText(formaterSomme(totalSorties, QStringLiteral("- ")));
    m_resumeSolde->setText(formaterSomme(
        soldeSelection, soldeSelection > 0 ? QStringLiteral("+ ") : QString()));
    const QString roleSolde = soldeSelection < 0
                                  ? QStringLiteral("financial-negative")
                                  : (soldeSelection > 0
                                         ? QStringLiteral("financial-positive")
                                         : QStringLiteral("muted"));
    m_resumeSolde->setProperty("role", roleSolde);
    m_resumeSolde->style()->unpolish(m_resumeSolde);
    m_resumeSolde->style()->polish(m_resumeSolde);

    if (bornesInvalides) {
        m_info->setText(tr("Filtres invalides : vérifiez les dates et les montants minimum/maximum."));
        m_info->show();
    } else {
        m_info->clear();
        m_info->hide();
    }

    const int nombreAffiche = finPage - debutPage;
    if (nombreAffiche == 0) {
        m_infoPagination->setText(tr("Aucune transaction à afficher"));
    } else {
        m_infoPagination->setText(
            tr("Affichage de %1 à %2 sur %3 · page %4 sur %5")
                .arg(debutPage + 1)
                .arg(finPage)
                .arg(m_affichees.size())
                .arg(m_pageCourante + 1)
                .arg(nombrePages));
    }
    m_btnPrecedent->setEnabled(m_pageCourante > 0);
    m_btnSuivant->setEnabled(m_pageCourante + 1 < nombrePages);
}

void TransactionsPage::reinitialiserFiltres()
{
    m_chargementEnCours = true;
    m_filtreCompte->setCurrentIndex(0);
    m_filtreCategorie->setCurrentIndex(0);
    m_filtreEtiquette->setCurrentIndex(0);
    m_typeFiltre = -1;
    m_btnTypeTous->setChecked(true);

    QDate dateDebut = QDate::currentDate();
    QDate dateFin = QDate::currentDate();
    if (!m_toutes.isEmpty()) {
        dateDebut = m_toutes.first().date();
        dateFin = dateDebut;
        for (const Transaction &t : m_toutes) {
            if (t.date() < dateDebut) dateDebut = t.date();
            if (t.date() > dateFin) dateFin = t.date();
        }
    }
    m_dateDebut->setDate(dateDebut);
    m_dateFin->setDate(dateFin);
    m_montantMin->setValue(0);
    m_montantMax->setValue(0);
    m_filtreTexte->clear();
    m_chargementEnCours = false;

    m_pageCourante = 0;
    appliquerFiltres();
}

QString TransactionsPage::formaterMontant(const Transaction &t) const
{
    const QString signe = t.type() == Transaction::Type::Depense
                              ? QStringLiteral("- ")
                              : QStringLiteral("+ ");
    return formaterSomme(t.montant(), signe);
}

QString TransactionsPage::formaterSomme(qint64 montant, const QString &signe) const
{
    const double montantAffichage = static_cast<double>(montant) / TransactionFormat::Diviseur;
    const QString valeur = (TransactionFormat::Diviseur == 1)
                               ? QLocale(QLocale::French).toString(qRound64(montantAffichage))
                               : QLocale(QLocale::French).toString(montantAffichage, 'f', 2);
    return signe + valeur + QStringLiteral(" FCFA");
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

    m_pageCourante = 0;
    DataNotifier::instance().notifier();
    const bool visible = std::any_of(m_affichees.cbegin(), m_affichees.cend(),
                                     [&t](const Transaction &item) { return item.id() == t.id(); });
    if (!visible) {
        reinitialiserFiltres();
    }
}

void TransactionsPage::onModifier(int rowIndex)
{
    const int index = m_pageCourante * TransactionsPerPage + rowIndex;
    if (rowIndex < 0 || rowIndex >= m_table->rowCount() || index >= m_affichees.size()) {
        QMessageBox::information(this, tr("Modifier"), tr("Sélectionnez d'abord une transaction."));
        return;
    }

    modifierTransaction(m_affichees.at(index).id());
}

void TransactionsPage::modifierTransaction(int transactionId)
{
    const auto transaction = std::find_if(m_toutes.cbegin(), m_toutes.cend(),
                                          [transactionId](const Transaction &t) {
        return t.id() == transactionId;
    });
    if (transaction == m_toutes.cend()) {
        QMessageBox::information(this, tr("Modifier"), tr("Cette transaction n'est plus disponible."));
        return;
    }

    TransactionDialog dlg(m_comptes, m_categories, m_etiquettes, *transaction, this);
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

void TransactionsPage::supprimerTransaction(int transactionId)
{
    const auto transaction = std::find_if(m_toutes.cbegin(), m_toutes.cend(),
                                          [transactionId](const Transaction &t) {
        return t.id() == transactionId;
    });
    if (transaction == m_toutes.cend()) {
        QMessageBox::information(this, tr("Supprimer"), tr("Cette transaction n'est plus disponible."));
        return;
    }

    if (QMessageBox::question(this, tr("Supprimer"),
                              tr("Supprimer la transaction « %1 » ?").arg(transaction->nom()))
        != QMessageBox::Yes) {
        return;
    }

    QString erreur;
    if (!m_transactionsRepo.remove(transactionId, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    DataNotifier::instance().notifier();
}
