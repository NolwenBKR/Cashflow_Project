#include "TransactionsPage.h"

#include "../../../core/router/AppRouter.h"
#include "../../components/CategoryBadge.h"
#include "../../components/Icon.h"
#include "../../components/IconButton.h"
#include "../../components/PageHeader.h"
#include "../../components/TagBadge.h"
#include "../../dialogs/TransactionDialog.h"
#include "../../utils/MessageBoxUtils.h"
#include "../../../core/services/DataNotifier.h"

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDate>
#include <QDateEdit>
#include <QEvent>
#include <QFrame>
#include <QFont>
#include <QFontMetrics>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPoint>
#include <QPushButton>
#include <QPair>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStyle>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <algorithm>

namespace {

constexpr int TransactionsPerPage = 10;

void setButtonIcon(QPushButton *button, const QString &iconName, const QSize &size = QSize(16, 16))
{
    Icon::setThemedButtonIcon(button, iconName, size);
}

QLabel *createFilterLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setProperty("role", QStringLiteral("muted"));
    return label;
}

QList<int> selectedFilterIds(const QMenu *menu)
{
    QList<int> ids;
    for (QAction *action : menu->actions()) {
        if (action->isCheckable() && action->isChecked()) {
            ids.append(action->data().toInt());
        }
    }
    return ids;
}

QVariantMap accountFilterParams(int accountId)
{
    QVariantMap params;
    params.insert(QStringLiteral("accountId"), accountId);
    return params;
}

void populateFilterMenu(QMenu *menu,
                        const QList<QPair<int, QString>> &options,
                        const QHash<int, QString> *colors = nullptr,
                        bool tags = false)
{
    const QList<int> selected = selectedFilterIds(menu);
    menu->clear();
    for (const QPair<int, QString> &option : options) {
        auto *action = new QWidgetAction(menu);
        action->setCheckable(true);
        action->setText(option.second);
        action->setData(option.first);
        action->setChecked(selected.contains(option.first));

        auto *row = new QWidget(menu);
        row->setProperty("role", QStringLiteral("filter-menu-option"));
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(8, 4, 8, 4);
        layout->setSpacing(8);
        auto *checkBox = new QCheckBox(row);
        checkBox->setChecked(action->isChecked());
        layout->addWidget(checkBox);
        if (!colors) {
            layout->addWidget(new QLabel(option.second, row), 1);
        } else if (tags) {
            layout->addWidget(new TagBadge(option.second, colors->value(option.first), row));
        } else {
            layout->addWidget(
                new CategoryBadge(option.second, colors->value(option.first), row));
            layout->addStretch();
        }
        action->setDefaultWidget(row);
        menu->addAction(action);

        QObject::connect(action, &QAction::toggled, checkBox, &QCheckBox::setChecked);
        QObject::connect(checkBox, &QCheckBox::toggled, action, &QAction::setChecked);
    }
}

void updateFilterButton(QPushButton *button,
                        const QMenu *menu,
                        const QString &allText)
{
    const QList<int> selected = selectedFilterIds(menu);
    if (selected.isEmpty()) {
        button->setText(allText);
        button->setToolTip(allText);
        return;
    }

    QStringList names;
    for (QAction *action : menu->actions()) {
        if (action->isCheckable() && action->isChecked()) {
            names.append(action->text());
        }
    }
    const QString fullNames = names.join(QStringLiteral(", "));
    const QString count = QStringLiteral(" (%1)").arg(selected.size());
    const int availableWidth = qMax(
        0, button->width() - button->fontMetrics().horizontalAdvance(count) - 32);
    button->setText(button->fontMetrics().elidedText(fullNames, Qt::ElideRight, availableWidth) + count);
    button->setToolTip(fullNames + count);
}

} // namespace

TransactionsPage::TransactionsPage(QWidget *parent)
    : TransactionsPage(QVariantMap(), parent)
{
}

TransactionsPage::TransactionsPage(int initialAccountId, QWidget *parent)
    : TransactionsPage(accountFilterParams(initialAccountId), parent)
{
}

TransactionsPage::TransactionsPage(const QVariantMap &initialFilters, QWidget *parent)
    : QWidget(parent)
    , m_initialAccountId(initialFilters.value(QStringLiteral("accountId")).toInt())
    , m_initialDateDebut(QDate::fromString(
          initialFilters.value(QStringLiteral("dateStart")).toString(), Qt::ISODate))
    , m_initialDateFin(QDate::fromString(
          initialFilters.value(QStringLiteral("dateEnd")).toString(), Qt::ISODate))
{
    const QVariantList categoryIds = initialFilters.value(QStringLiteral("categoryIds")).toList();
    for (const QVariant &categoryId : categoryIds) {
        const int id = categoryId.toInt();
        if (id > 0 && !m_initialCategoryIds.contains(id)) {
            m_initialCategoryIds.append(id);
        }
    }

    buildUi();
    if (initialFilters.value(QStringLiteral("depensesSeulement")).toBool())
        m_btnTypeDepenses->click();
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &TransactionsPage::rafraichir);
    rafraichir();
}

bool TransactionsPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize) {
        if (watched == m_filtreCompte) {
            updateFilterButton(m_filtreCompte, m_menuCompte, tr("Tous les comptes"));
        } else if (watched == m_filtreCategorie) {
            updateFilterButton(m_filtreCategorie, m_menuCategorie, tr("Toutes les catégories"));
        } else if (watched == m_filtreEtiquette) {
            updateFilterButton(m_filtreEtiquette, m_menuEtiquette, tr("Toutes les étiquettes"));
        }
    }
    return QWidget::eventFilter(watched, event);
}

void TransactionsPage::buildUi()
{
    auto *entete = new PageHeader(
        tr("Transactions"),
        tr("Suivez vos revenus et dépenses. Utilisez les filtres pour retrouver une opération."),
        this);

    auto *btnExporter = new QPushButton(tr("Importer / Exporter"), this);
    auto *btnAjouter = new QPushButton(tr("Nouvelle transaction"), this);
    btnExporter->setProperty("variant", QStringLiteral("secondary"));
    btnAjouter->setProperty("variant", QStringLiteral("primary"));
    setButtonIcon(btnExporter, QStringLiteral("download"));
    setButtonIcon(btnAjouter, QStringLiteral("plus"));
    btnExporter->setCursor(Qt::PointingHandCursor);
    btnAjouter->setCursor(Qt::PointingHandCursor);
    entete->actionsLayout()->addWidget(btnExporter);
    entete->actionsLayout()->addWidget(btnAjouter);

    auto *filtres = new QFrame(this);
    filtres->setProperty("role", QStringLiteral("card"));
    auto *filtresLayout = new QVBoxLayout(filtres);
    filtresLayout->setContentsMargins(0, 0, 0, 0);
    filtresLayout->setSpacing(8);

    m_filtreTexte = new QLineEdit(filtres);
    m_filtreTexte->setObjectName(QStringLiteral("txTexte"));
    m_filtreTexte->setPlaceholderText(tr("Rechercher une description..."));
    m_filtreTexte->setClearButtonEnabled(true);
    auto *iconeRecherche = new QAction(m_filtreTexte);
    m_filtreTexte->addAction(iconeRecherche, QLineEdit::LeadingPosition);
    Icon::setThemedActionIcon(iconeRecherche, m_filtreTexte,
                              QStringLiteral("search"), QSize(16, 16), true);

    m_dateDebutActive = new QCheckBox(tr("Du"), filtres);
    m_dateDebutActive->setObjectName(QStringLiteral("txDebutActif"));
    m_dateFinActive = new QCheckBox(tr("Au"), filtres);
    m_dateFinActive->setObjectName(QStringLiteral("txFinActive"));
    m_dateDebutActive->setToolTip(tr("Activer la date de début"));
    m_dateFinActive->setToolTip(tr("Activer la date de fin"));
    m_dateDebut = new QDateEdit(QDate::currentDate(), filtres);
    m_dateDebut->setObjectName(QStringLiteral("txDebut"));
    m_dateFin = new QDateEdit(QDate::currentDate(), filtres);
    m_dateFin->setObjectName(QStringLiteral("txFin"));
    for (QDateEdit *d : {m_dateDebut, m_dateFin}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        d->setEnabled(false);
    }

    auto *dateDebut = new QWidget(filtres);
    auto *dateDebutLayout = new QHBoxLayout(dateDebut);
    dateDebutLayout->setContentsMargins(0, 0, 0, 0);
    dateDebutLayout->setSpacing(6);
    dateDebutLayout->addWidget(m_dateDebutActive);
    dateDebutLayout->addWidget(m_dateDebut, 1);

    auto *dateFin = new QWidget(filtres);
    auto *dateFinLayout = new QHBoxLayout(dateFin);
    dateFinLayout->setContentsMargins(0, 0, 0, 0);
    dateFinLayout->setSpacing(6);
    dateFinLayout->addWidget(m_dateFinActive);
    dateFinLayout->addWidget(m_dateFin, 1);

    auto *rechercheDates = new QGridLayout;
    rechercheDates->setContentsMargins(0, 0, 0, 0);
    rechercheDates->setHorizontalSpacing(12);
    rechercheDates->addWidget(m_filtreTexte, 0, 0, 1, 2);
    rechercheDates->addWidget(dateDebut, 0, 2);
    rechercheDates->addWidget(dateFin, 0, 3);
    for (int colonne = 0; colonne < 4; ++colonne) {
        rechercheDates->setColumnStretch(colonne, 1);
    }
    filtresLayout->addLayout(rechercheDates);

    auto *actionsFiltres = new QHBoxLayout;
    m_btnFiltresAvances = new QPushButton(tr("Plus de filtres"), filtres);
    m_btnFiltresAvances->setCheckable(true);
    m_btnFiltresAvances->setProperty("variant", QStringLiteral("secondary"));
    auto *btnResetFiltres = new QPushButton(tr("Effacer les filtres"), filtres);
    btnResetFiltres->setProperty("variant", QStringLiteral("secondary"));
    setButtonIcon(btnResetFiltres, QStringLiteral("rotate-ccw"));
    actionsFiltres->addWidget(m_btnFiltresAvances);
    actionsFiltres->addWidget(btnResetFiltres);
    actionsFiltres->addStretch();

    m_filtresAvances = new QWidget(filtres);
    auto *filtresAvancesLayout = new QVBoxLayout(m_filtresAvances);
    filtresAvancesLayout->setContentsMargins(0, 0, 0, 0);
    filtresAvancesLayout->setSpacing(8);

    auto *boutonsSelection = new QGridLayout;
    boutonsSelection->setContentsMargins(0, 0, 0, 0);
    boutonsSelection->setHorizontalSpacing(12);
    m_filtreCompte = new QPushButton(tr("Tous les comptes"), m_filtresAvances);
    m_filtreCategorie = new QPushButton(tr("Toutes les catégories"), m_filtresAvances);
    m_filtreEtiquette = new QPushButton(tr("Toutes les étiquettes"), m_filtresAvances);
    m_menuCompte = new QMenu(m_filtreCompte);
    m_menuCompte->setObjectName(QStringLiteral("txComptes"));
    m_menuCategorie = new QMenu(m_filtreCategorie);
    m_menuCategorie->setObjectName(QStringLiteral("txCategories"));
    m_menuEtiquette = new QMenu(m_filtreEtiquette);
    m_menuEtiquette->setObjectName(QStringLiteral("txEtiquettes"));
    for (QMenu *menu : {m_menuCompte, m_menuCategorie, m_menuEtiquette}) {
        menu->setProperty("role", QStringLiteral("filter-menu"));
    }
    for (QPushButton *button : {m_filtreCompte, m_filtreCategorie, m_filtreEtiquette}) {
        button->setProperty("variant", QStringLiteral("secondary"));
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->installEventFilter(this);
    }
    boutonsSelection->addWidget(m_filtreCompte, 0, 0);
    boutonsSelection->addWidget(m_filtreCategorie, 0, 1);
    boutonsSelection->addWidget(m_filtreEtiquette, 0, 2);
    boutonsSelection->setColumnStretch(0, 1);
    boutonsSelection->setColumnStretch(1, 1);
    boutonsSelection->setColumnStretch(2, 1);
    filtresAvancesLayout->addLayout(boutonsSelection);

    m_groupeType = new QButtonGroup(this);
    m_groupeType->setExclusive(true);
    auto creerBoutonType = [this](const QString &texte) {
        auto *bouton = new QPushButton(texte, m_filtresAvances);
        bouton->setCheckable(true);
        bouton->setProperty("role", QStringLiteral("filter-pill"));
        m_groupeType->addButton(bouton);
        return bouton;
    };
    m_btnTypeTous = creerBoutonType(tr("Tous"));
    m_btnTypeRevenus = creerBoutonType(tr("Revenus"));
    m_btnTypeDepenses = creerBoutonType(tr("Dépenses"));
    m_btnTypeTous->setObjectName(QStringLiteral("txTous"));
    m_btnTypeRevenus->setObjectName(QStringLiteral("txRevenus"));
    m_btnTypeDepenses->setObjectName(QStringLiteral("txDepenses"));
    m_btnTypeTous->setChecked(true);

    auto *typeLayout = new QHBoxLayout;
    typeLayout->setContentsMargins(0, 0, 0, 0);
    typeLayout->setSpacing(6);
    typeLayout->addWidget(m_btnTypeTous);
    typeLayout->addWidget(m_btnTypeRevenus);
    typeLayout->addWidget(m_btnTypeDepenses);

    m_montantMin = new QSpinBox(m_filtresAvances);
    m_montantMin->setObjectName(QStringLiteral("txMin"));
    m_montantMin->setRange(0, 2000000000);
    m_montantMin->setSpecialValueText(QStringLiteral("0"));
    m_montantMin->setSuffix(tr(" FCFA"));
    m_montantMin->setGroupSeparatorShown(true);

    m_montantMax = new QSpinBox(m_filtresAvances);
    m_montantMax->setObjectName(QStringLiteral("txMax"));
    m_montantMax->setRange(0, 2000000000);
    m_montantMax->setSpecialValueText(tr("Illimité"));
    m_montantMax->setSuffix(tr(" FCFA"));
    m_montantMax->setGroupSeparatorShown(true);

    auto *typesEtMontants = new QGridLayout;
    typesEtMontants->setContentsMargins(0, 0, 0, 0);
    typesEtMontants->setHorizontalSpacing(12);
    typesEtMontants->setVerticalSpacing(6);
    typesEtMontants->addWidget(createFilterLabel(tr("Type"), m_filtresAvances), 0, 0);
    typesEtMontants->addWidget(createFilterLabel(tr("Montant min."), m_filtresAvances), 0, 1);
    typesEtMontants->addWidget(createFilterLabel(tr("Montant max."), m_filtresAvances), 0, 2);
    typesEtMontants->addLayout(typeLayout, 1, 0);
    typesEtMontants->addWidget(m_montantMin, 1, 1);
    typesEtMontants->addWidget(m_montantMax, 1, 2);
    typesEtMontants->setColumnStretch(0, 1);
    typesEtMontants->setColumnStretch(1, 1);
    typesEtMontants->setColumnStretch(2, 1);
    filtresAvancesLayout->addLayout(typesEtMontants);
    m_filtresAvances->hide();
    filtresLayout->addWidget(m_filtresAvances);
    filtresLayout->addLayout(actionsFiltres);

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
    cDate.fixedWidth = 118;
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
    cCat.fixedWidth = 175;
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
    m_infoPagination->setObjectName(QStringLiteral("txPagination"));
    m_infoPagination->setProperty("role", QStringLiteral("muted"));
    m_btnPrecedent = new QPushButton(tr("Précédent"), this);
    m_btnPrecedent->setObjectName(QStringLiteral("txPrecedent"));
    m_btnSuivant = new QPushButton(tr("Suivant"), this);
    m_btnSuivant->setObjectName(QStringLiteral("txSuivant"));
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
    connect(btnExporter, &QPushButton::clicked, this, [] {
        AppRouter::instance().navigateTo(QStringLiteral("import_export"));
    });
    connect(btnResetFiltres, &QPushButton::clicked, this, &TransactionsPage::reinitialiserFiltres);
    connect(m_table, &Table::rowDoubleClicked, this, &TransactionsPage::onModifier);
    connect(m_btnFiltresAvances, &QPushButton::toggled, this, [this](bool ouvert) {
        m_filtresAvances->setVisible(ouvert);
        m_btnFiltresAvances->setText(ouvert ? tr("Moins de filtres") : tr("Plus de filtres"));
    });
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

    auto ouvrirMenuFiltre = [](QPushButton *button, QMenu *menu) {
        menu->exec(button->mapToGlobal(QPoint(0, button->height())));
    };
    connect(m_filtreCompte, &QPushButton::clicked, this, [this, ouvrirMenuFiltre] {
        ouvrirMenuFiltre(m_filtreCompte, m_menuCompte);
    });
    connect(m_filtreCategorie, &QPushButton::clicked, this, [this, ouvrirMenuFiltre] {
        ouvrirMenuFiltre(m_filtreCategorie, m_menuCategorie);
    });
    connect(m_filtreEtiquette, &QPushButton::clicked, this, [this, ouvrirMenuFiltre] {
        ouvrirMenuFiltre(m_filtreEtiquette, m_menuEtiquette);
    });

    connect(m_btnTypeTous, &QPushButton::clicked, this, [this] {
        m_typeFiltre = -1;
        if (!m_chargementEnCours) {
            m_pageCourante = 0;
            appliquerFiltres();
        }
    });
    connect(m_btnTypeRevenus, &QPushButton::clicked, this, [this] {
        m_typeFiltre = static_cast<int>(Transaction::Type::Revenu);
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
    connect(m_dateDebutActive, &QCheckBox::toggled, this, [this](bool active) {
        m_dateDebut->setEnabled(active);
        if (!m_chargementEnCours) {
            m_pageCourante = 0;
            appliquerFiltres();
        }
    });
    connect(m_dateFinActive, &QCheckBox::toggled, this, [this](bool active) {
        m_dateFin->setEnabled(active);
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

    QList<QPair<int, QString>> optionsComptes;
    for (const Compte &c : m_comptes) {
        optionsComptes.append(qMakePair(c.id(), c.nom()));
    }
    populateFilterMenu(m_menuCompte, optionsComptes);
    updateFilterButton(m_filtreCompte, m_menuCompte, tr("Tous les comptes"));

    QList<QPair<int, QString>> optionsCategories;
    for (const Category &c : m_categories) {
        optionsCategories.append(qMakePair(c.id(), c.nom()));
    }
    populateFilterMenu(m_menuCategorie, optionsCategories, &m_couleursCategories);
    updateFilterButton(m_filtreCategorie, m_menuCategorie, tr("Toutes les catégories"));

    QList<QPair<int, QString>> optionsEtiquettes;
    for (const Etiquette &etiquette : m_etiquettes) {
        optionsEtiquettes.append(qMakePair(etiquette.id(), etiquette.nom()));
    }
    populateFilterMenu(m_menuEtiquette, optionsEtiquettes, &m_couleursEtiquettes, true);
    updateFilterButton(m_filtreEtiquette, m_menuEtiquette, tr("Toutes les étiquettes"));

    auto connecterActions = [this](QMenu *menu, QPushButton *button, const QString &allText) {
        for (QAction *action : menu->actions()) {
            connect(action, &QAction::toggled, this, [this, menu, button, allText](bool) {
                updateFilterButton(button, menu, allText);
                if (!m_chargementEnCours) {
                    m_pageCourante = 0;
                    appliquerFiltres();
                }
            });
        }
    };
    connecterActions(m_menuCompte, m_filtreCompte, tr("Tous les comptes"));
    connecterActions(m_menuCategorie, m_filtreCategorie, tr("Toutes les catégories"));
    connecterActions(m_menuEtiquette, m_filtreEtiquette, tr("Toutes les étiquettes"));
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

    bool filtreInitialApplique = false;
    if (m_initialAccountId > 0) {
        bool compteTrouve = false;
        for (QAction *action : m_menuCompte->actions()) {
            if (action->data().toInt() == m_initialAccountId) {
                action->setChecked(true);
                compteTrouve = true;
                break;
            }
        }
        if (compteTrouve) {
            filtreInitialApplique = true;
        }
        m_initialAccountId = 0;
    }

    for (QAction *action : m_menuCategorie->actions()) {
        if (m_initialCategoryIds.contains(action->data().toInt())) {
            action->setChecked(true);
            filtreInitialApplique = true;
        }
    }
    m_initialCategoryIds.clear();

    if (m_initialDateDebut.isValid()) {
        m_dateDebut->setDate(m_initialDateDebut);
        m_dateDebutActive->setChecked(true);
        filtreInitialApplique = true;
    }
    if (m_initialDateFin.isValid()) {
        m_dateFin->setDate(m_initialDateFin);
        m_dateFinActive->setChecked(true);
        filtreInitialApplique = true;
    }
    m_initialDateDebut = QDate();
    m_initialDateFin = QDate();

    if (filtreInitialApplique) {
        m_btnFiltresAvances->setChecked(true);
    }

    m_chargementEnCours = false;
    appliquerFiltres();
}

void TransactionsPage::appliquerFiltres()
{
    const QList<int> comptesSelectionnes = selectedFilterIds(m_menuCompte);
    const QList<int> categoriesSelectionnees = selectedFilterIds(m_menuCategorie);
    const QList<int> etiquettesSelectionnees = selectedFilterIds(m_menuEtiquette);
    const bool filtrerDateDebut = m_dateDebutActive->isChecked();
    const bool filtrerDateFin = m_dateFinActive->isChecked();
    const QDate debut = m_dateDebut->date();
    const QDate fin = m_dateFin->date();
    const qint64 minUnites = static_cast<qint64>(m_montantMin->value()) * TransactionFormat::Diviseur;
    const qint64 maxUnites = static_cast<qint64>(m_montantMax->value()) * TransactionFormat::Diviseur;
    const QString texte = m_filtreTexte->text().trimmed();
    const bool bornesInvalides = (filtrerDateDebut && filtrerDateFin && debut > fin)
                                 || (maxUnites > 0 && minUnites > maxUnites);

    qint64 totalEntrees = 0;
    qint64 totalSorties = 0;
    qint64 soldeSelection = 0;

    m_affichees.clear();
    if (!bornesInvalides) {
        for (const Transaction &t : m_toutes) {
            if (!comptesSelectionnes.isEmpty() && !comptesSelectionnes.contains(t.accountId())) continue;
            if (!categoriesSelectionnees.isEmpty()
                && !categoriesSelectionnees.contains(t.categoryId())) continue;
            if (!etiquettesSelectionnees.isEmpty()) {
                bool correspond = false;
                for (int id : t.etiquetteIds()) {
                    if (etiquettesSelectionnees.contains(id)) {
                        correspond = true;
                        break;
                    }
                }
                if (!correspond) continue;
            }
            if (m_typeFiltre != -1 && static_cast<int>(t.type()) != m_typeFiltre) continue;
            if (filtrerDateDebut && t.date() < debut) continue;
            if (filtrerDateFin && t.date() > fin) continue;
            if (minUnites > 0 && t.montant() < minUnites) continue;
            if (maxUnites > 0 && t.montant() > maxUnites) continue;
            if (!texte.isEmpty()
                && !t.nom().contains(texte, Qt::CaseInsensitive)
                && !t.description().contains(texte, Qt::CaseInsensitive)) {
                continue;
            }

            m_affichees.append(t);
            soldeSelection += t.montantDelta();
            if (t.type() == Transaction::Type::Revenu) {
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
                  // There is no created_at column; the auto-increment id tracks insertion order.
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
    for (QMenu *menu : {m_menuCompte, m_menuCategorie, m_menuEtiquette}) {
        for (QAction *action : menu->actions()) {
            action->setChecked(false);
        }
    }
    updateFilterButton(m_filtreCompte, m_menuCompte, tr("Tous les comptes"));
    updateFilterButton(m_filtreCategorie, m_menuCategorie, tr("Toutes les catégories"));
    updateFilterButton(m_filtreEtiquette, m_menuEtiquette, tr("Toutes les étiquettes"));
    m_typeFiltre = -1;
    m_btnTypeTous->setChecked(true);
    m_dateDebutActive->setChecked(false);
    m_dateFinActive->setChecked(false);
    m_dateDebut->setDate(QDate::currentDate());
    m_dateFin->setDate(QDate::currentDate());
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
    return signe + valeur + tr(" FCFA");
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
        const QMessageBox::StandardButton reponse = MessageBoxUtils::question(
            this, tr("Aucun compte"),
            tr("Aucun compte n'est disponible. Voulez-vous ouvrir la rubrique Comptes pour en créer un ?"));
        if (reponse == QMessageBox::Yes) {
            AppRouter::instance().navigateTo(QStringLiteral("accounts"));
        }
        return;
    }
    if (m_categories.isEmpty()) {
        QMessageBox::information(this, tr("Aucune catégorie"),
                                 tr("Créez d’abord une catégorie dans la rubrique Catégories."));
        return;
    }
    Transaction nouvelleTransaction;
    if (m_typeFiltre != -1) {
        nouvelleTransaction.setType(static_cast<Transaction::Type>(m_typeFiltre));
    }

    const QList<int> comptesSelectionnes = selectedFilterIds(m_menuCompte);
    if (comptesSelectionnes.size() == 1) {
        nouvelleTransaction.setAccountId(comptesSelectionnes.first());
    }

    const QList<int> etiquettesSelectionnees = selectedFilterIds(m_menuEtiquette);
    nouvelleTransaction.setEtiquetteIds(etiquettesSelectionnees);

    const QList<int> categoriesSelectionnees = selectedFilterIds(m_menuCategorie);
    if (categoriesSelectionnees.size() == 1) {
        for (const Category &categorie : m_categories) {
            if (categorie.id() != categoriesSelectionnees.first()) {
                continue;
            }

            if (categorie.type() == QStringLiteral("depense")) {
                if (m_typeFiltre == -1) {
                    nouvelleTransaction.setType(Transaction::Type::Depense);
                }
                if (nouvelleTransaction.type() == Transaction::Type::Depense) {
                    nouvelleTransaction.setCategoryId(categorie.id());
                }
            } else if (categorie.type() == QStringLiteral("revenu")) {
                if (m_typeFiltre == -1) {
                    nouvelleTransaction.setType(Transaction::Type::Revenu);
                }
                if (nouvelleTransaction.type() == Transaction::Type::Revenu) {
                    nouvelleTransaction.setCategoryId(categorie.id());
                }
            }
            break;
        }
    }

    TransactionDialog dlg(m_comptes, m_categories, m_etiquettes, nouvelleTransaction, this);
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

    if (MessageBoxUtils::question(this, tr("Supprimer"),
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
