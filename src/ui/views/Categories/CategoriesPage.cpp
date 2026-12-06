#include "CategoriesPage.h"
#include "../../../core/services/DataNotifier.h"
#include "../../utils/Formatage.h"

#include <QDate>
#include <QFontMetrics>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

class ElidedLabel : public QLabel {
public:
    using QLabel::QLabel;

    void setFullText(const QString &text) {
        m_fullText = text;
        updateElidedText();
        setToolTip(text);
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QLabel::resizeEvent(event);
        updateElidedText();
    }

private:
    void updateElidedText() {
        const int availWidth = qMax(0, width() - 2);
        QFontMetrics fm(font());
        QLabel::setText(fm.elidedText(m_fullText, Qt::ElideRight, availWidth));
    }

    QString m_fullText;
};

QWidget *makeCategoryBadge(const QString &hexColor, const QString &name, QWidget *parent) {
    QWidget *container = new QWidget(parent);
    container->setObjectName(QStringLiteral("tableCellContainer"));
    container->setMinimumWidth(0);
    container->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    QHBoxLayout *layout = new QHBoxLayout(container);
    layout->setContentsMargins(10, 4, 10, 4);
    layout->setSpacing(8);

    QLabel *dot = new QLabel(container);
    dot->setFixedSize(12, 12);
    dot->setStyleSheet(QStringLiteral(
        "background-color: %1; border-radius: 6px; border: none;"
    ).arg(hexColor));

    auto *label = new ElidedLabel(container);
    label->setObjectName(QStringLiteral("tableBoldLabel"));
    label->setMinimumWidth(0);
    label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    label->setFullText(name);

    layout->addWidget(dot, 0, Qt::AlignVCenter);
    layout->addWidget(label, 1, Qt::AlignVCenter);

    return container;
}

} // namespace

CategoriesPage::CategoriesPage(QWidget *parent)
    : QWidget(parent) {
    buildUi();
    configureCategoriesColumns();
    connect(this, &CategoriesPage::editCategoryRequested,
            this, &CategoriesPage::modifierCategorie);
    connect(this, &CategoriesPage::deleteCategoryRequested,
            this, &CategoriesPage::supprimerCategorie);
    connect(this, &CategoriesPage::editTagRequested,
            this, &CategoriesPage::modifierEtiquette);
    connect(this, &CategoriesPage::deleteTagRequested,
            this, &CategoriesPage::supprimerEtiquette);
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &CategoriesPage::rafraichir);
    rafraichir();
}

void CategoriesPage::rafraichir()
{
    QString erreur;
    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les catégories :\n%1").arg(erreur));
        return;
    }

    const QList<Transaction> transactions = m_transactions.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les transactions :\n%1").arg(erreur));
        return;
    }

    const QList<Etiquette> etiquettes = m_etiquettes.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les étiquettes :\n%1").arg(erreur));
        return;
    }

    QHash<int, int> nombreParCategorie;
    QHash<int, qint64> totalMensuelParCategorie;
    const QDate aujourdhui = QDate::currentDate();
    for (const Transaction &transaction : transactions) {
        const int categoryId = transaction.categoryId();
        nombreParCategorie[categoryId] += 1;
        if (transaction.date().year() == aujourdhui.year()
            && transaction.date().month() == aujourdhui.month()) {
            totalMensuelParCategorie[categoryId] += transaction.montant();
        }
    }

    QVector<CategoryRow> categoryRows;
    for (const Category &category : categories) {
        if (!m_typeFiltre.isEmpty() && category.type() != m_typeFiltre) {
            continue;
        }

        CategoryRow row;
        row.id = category.id();
        row.name = category.nom();
        row.colorHex = category.couleur();
        row.transactionsCount = nombreParCategorie.value(category.id());
        const qint64 total = totalMensuelParCategorie.value(category.id());
        row.monthTotal = total > 0 ? Formatage::montant(total) : QStringLiteral("—");
        categoryRows.append(row);
    }

    QVector<TagRow> tagRows;
    for (const Etiquette &etiquette : etiquettes) {
        const int nombreTransactions = m_etiquettes.transactionCount(etiquette.id(), &erreur);
        if (nombreTransactions < 0 || !erreur.isEmpty()) {
            QMessageBox::warning(this, tr("Erreur"),
                                 tr("Impossible de charger le nombre de transactions de l'étiquette :\n%1")
                                     .arg(erreur));
            return;
        }
        tagRows.append(TagRow(etiquette.id(), etiquette.nom(), nombreTransactions));
    }

    setCategories(categoryRows);
    setTags(tagRows);
}

void CategoriesPage::buildUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(16);

    // En-tête + groupe d'actions (même modale, deux points d'entrée)
    QLabel *title = new QLabel(QStringLiteral("Catégories & étiquettes"), this);
    title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));
    QLabel *subtitle = new QLabel(QStringLiteral("Classez vos transactions avec des couleurs."), this);
    subtitle->setWordWrap(true);
    QVBoxLayout *titleBox = new QVBoxLayout();
    titleBox->setSpacing(4);
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);

    QPushButton *addCategoryBtn = new QPushButton(QStringLiteral("+ Nouvelle catégorie / étiquette"), this);
    addCategoryBtn->setProperty("variant", QStringLiteral("primary"));

    QHBoxLayout *actionsGroup = new QHBoxLayout();
    actionsGroup->setSpacing(8);
    actionsGroup->addWidget(addCategoryBtn);

    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->addLayout(titleBox);
    topBar->addStretch();
    topBar->addLayout(actionsGroup);
    mainLayout->addLayout(topBar);

    connect(addCategoryBtn, &QPushButton::clicked, this, &CategoriesPage::onNewCategoryClicked);

    // Grille 2 colonnes : Catégories (~60%) / Étiquettes (~40% avec largeur max)
    QHBoxLayout *columnsLayout = new QHBoxLayout();
    columnsLayout->setSpacing(16);

    QWidget *catCard = buildCategoriesCard();
    QWidget *tagCard = buildTagsCard();
    catCard->setMinimumWidth(0);
    tagCard->setMinimumWidth(0);

    columnsLayout->addWidget(catCard, 6);
    columnsLayout->addWidget(tagCard, 4);
    mainLayout->addLayout(columnsLayout, 1);

    // Carte pleine largeur en bas : Palette de couleurs
    mainLayout->addWidget(buildColorPaletteCard(), 0);
}

QWidget *CategoriesPage::buildCategoriesCard() {
    QFrame *card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);

    QLabel *cardTitle = new QLabel(QStringLiteral("Catégories"), card);
    cardTitle->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700;"));
    layout->addWidget(cardTitle);

    m_expensesTabBtn = new QPushButton(QStringLiteral("Dépenses"), card);
    m_incomeTabBtn = new QPushButton(QStringLiteral("Revenus"), card);
    m_expensesTabBtn->setCheckable(true);
    m_incomeTabBtn->setCheckable(true);
    m_expensesTabBtn->setCursor(Qt::PointingHandCursor);
    m_incomeTabBtn->setCursor(Qt::PointingHandCursor);

    const QString filterButtonStyle = QStringLiteral(
        "QPushButton {"
        "  padding: 6px 14px;"
        "  border: 1px solid #D1D5DB;"
        "  border-radius: 6px;"
        "  background-color: #F3F4F6;"
        "  color: #4B5563;"
        "  font-weight: 500;"
        "}"
        "QPushButton:hover {"
        "  background-color: #E5E7EB;"
        "  color: #111827;"
        "}"
        "QPushButton:checked {"
        "  background-color: #0F766E;"
        "  border: 1px solid #0F766E;"
        "  color: #FFFFFF;"
        "  font-weight: 400;"
        "}"
    );
    m_expensesTabBtn->setStyleSheet(filterButtonStyle);
    m_incomeTabBtn->setStyleSheet(filterButtonStyle);

    m_searchEdit = new QLineEdit(card);
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setPlaceholderText(QStringLiteral("Rechercher une catégorie..."));

    QHBoxLayout *tabs = new QHBoxLayout();
    tabs->setSpacing(8);
    tabs->addWidget(m_expensesTabBtn);
    tabs->addWidget(m_incomeTabBtn);
    tabs->addWidget(m_searchEdit, 1);
    layout->addLayout(tabs);

    connect(m_expensesTabBtn, &QPushButton::clicked, this, &CategoriesPage::onFilterExpensesClicked);
    connect(m_incomeTabBtn, &QPushButton::clicked, this, &CategoriesPage::onFilterIncomeClicked);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this] {
        appliquerFiltresCategories();
    });

    m_categoriesTable = new QTableWidget(0, 5, card);
    m_categoriesTable->setProperty("role", QStringLiteral("headless-table"));
    m_categoriesTable->setShowGrid(false);
    m_categoriesTable->setWordWrap(false);
    m_categoriesTable->setTextElideMode(Qt::ElideRight);
    m_categoriesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_categoriesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_categoriesTable->setFocusPolicy(Qt::NoFocus);
    m_categoriesTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_categoriesTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_categoriesTable->verticalHeader()->setVisible(false);
    m_categoriesTable->horizontalHeader()->setVisible(true);
    m_categoriesTable->setStyleSheet(QStringLiteral(
        "QTableWidget { background: transparent; border: none; }"
        "QHeaderView::section { background: transparent; border: none;"
        "  border-bottom: 1px solid #E5E7EB; color: #6B7280;"
        "  font-size: 11px; font-weight: 600; padding: 8px 6px; }"
        "QTableWidget::item { border-bottom: 1px solid #F3F4F6; padding: 4px 6px; }"
        "QTableWidget::item:selected { background-color: #F0FDF4; color: inherit; }"
    ));

    connect(m_categoriesTable, &QTableWidget::cellClicked, this, [this](int row, int col) {
        if (row >= 0 && row < m_categoriesData.size() && col < 4) {
            emit categorySelected(m_categoriesData.at(row).id);
        }
    });

    layout->addWidget(m_categoriesTable, 1);

    return card;
}

void CategoriesPage::configureCategoriesColumns() {
    if (!m_categoriesTable) {
        return;
    }

    m_categoriesTable->setColumnCount(5);
    m_categoriesTable->setHorizontalHeaderLabels({
        QStringLiteral("CATÉGORIE"),
        QStringLiteral("COULEUR"),
        QStringLiteral("TRANSACTIONS"),
        QStringLiteral("TOTAL DU MOIS"),
        QString()
    });

    auto *header = m_categoriesTable->horizontalHeader();
    header->setVisible(true);
    header->show();
    header->setMinimumSectionSize(36);
    header->setSectionResizeMode(0, QHeaderView::Stretch);          // CATÉGORIE extensible
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents); // COULEUR (#0F766E)
    header->setSectionResizeMode(2, QHeaderView::Fixed);            // TRANSACTIONS
    header->resizeSection(2, 96);
    header->setSectionResizeMode(3, QHeaderView::Fixed);            // TOTAL DU MOIS
    header->resizeSection(3, 118);
    header->setSectionResizeMode(4, QHeaderView::Fixed);            // Actions
    header->resizeSection(4, 68);
    header->setFixedHeight(34);

    if (auto *item0 = m_categoriesTable->horizontalHeaderItem(0)) {
        item0->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }
    if (auto *item1 = m_categoriesTable->horizontalHeaderItem(1)) {
        item1->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }
    if (auto *item2 = m_categoriesTable->horizontalHeaderItem(2)) {
        item2->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
    if (auto *item3 = m_categoriesTable->horizontalHeaderItem(3)) {
        item3->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
}

void CategoriesPage::setCategories(const QVector<CategoryRow> &rows) {
    m_categoriesDisponibles = rows;
    appliquerFiltresCategories();
}

void CategoriesPage::appliquerFiltresCategories() {
    const QString recherche = m_searchEdit ? m_searchEdit->text().trimmed() : QString();
    m_categoriesData.clear();
    for (const CategoryRow &row : qAsConst(m_categoriesDisponibles)) {
        if (recherche.isEmpty() || row.name.contains(recherche, Qt::CaseInsensitive)) {
            m_categoriesData.append(row);
        }
    }

    if (!m_categoriesTable) {
        return;
    }

    m_categoriesTable->clearContents();
    m_categoriesTable->setRowCount(m_categoriesData.size());

    for (int i = 0; i < m_categoriesData.size(); ++i) {
        const CategoryRow &row = m_categoriesData.at(i);

        // Colonne 0 : pastille couleur + nom (extensible avec éllision)
        QWidget *badge = makeCategoryBadge(row.colorHex, row.name, m_categoriesTable);
        m_categoriesTable->setCellWidget(i, 0, badge);

        // Colonne 1 : code hex
        auto *colorItem = new QTableWidgetItem(row.colorHex);
        colorItem->setFlags((colorItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        colorItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        colorItem->setForeground(QBrush(QColor(QStringLiteral("#6B7280"))));
        m_categoriesTable->setItem(i, 1, colorItem);

        // Colonne 2 : nombre de transactions
        auto *txItem = new QTableWidgetItem(QString::number(row.transactionsCount));
        txItem->setFlags((txItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        txItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_categoriesTable->setItem(i, 2, txItem);

        // Colonne 3 : total du mois
        auto *totalItem = new QTableWidgetItem(row.monthTotal);
        totalItem->setFlags((totalItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        totalItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_categoriesTable->setItem(i, 3, totalItem);

        // Colonne 4 : bouton d'édition
        auto *actionWrap = new QWidget(m_categoriesTable);
        auto *actionLayout = new QHBoxLayout(actionWrap);
        actionLayout->setContentsMargins(0, 0, 0, 0);
        actionLayout->setSpacing(2);
        actionLayout->setAlignment(Qt::AlignCenter);

        const int categoryId = row.id;
        auto *editBtn = new QPushButton(QStringLiteral("✎"), actionWrap);
        editBtn->setFixedSize(26, 26);
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setToolTip(QStringLiteral("Modifier la catégorie"));
        connect(editBtn, &QPushButton::clicked, this, [this, categoryId]() {
            emit editCategoryRequested(categoryId);
        });

        auto *deleteBtn = new QPushButton(QStringLiteral("🗑"), actionWrap);
        deleteBtn->setFixedSize(26, 26);
        deleteBtn->setCursor(Qt::PointingHandCursor);
        deleteBtn->setToolTip(QStringLiteral("Supprimer la catégorie"));
        connect(deleteBtn, &QPushButton::clicked, this, [this, categoryId]() {
            emit deleteCategoryRequested(categoryId);
        });

        actionLayout->addWidget(editBtn);
        actionLayout->addWidget(deleteBtn);
        m_categoriesTable->setCellWidget(i, 4, actionWrap);

        m_categoriesTable->setRowHeight(i, 44);
    }
}

QWidget *CategoriesPage::buildTagsCard() {
    QFrame *card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));
    card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    card->setMinimumWidth(0);
    card->setMaximumWidth(460);

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);

    QLabel *cardTitle = new QLabel(QStringLiteral("Étiquettes"), card);
    cardTitle->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700;"));
    layout->addWidget(cardTitle);

    QLabel *description = new QLabel(
        QStringLiteral("Une transaction peut porter plusieurs étiquettes. Cliquez sur une étiquette pour voir ses transactions."),
        card);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color: #6B7280; font-size: 13px;"));
    layout->addWidget(description);

    m_tagsTable = new QTableWidget(0, 3, card);
    m_tagsTable->setProperty("role", QStringLiteral("headless-table"));
    m_tagsTable->setShowGrid(false);
    m_tagsTable->setWordWrap(false);
    m_tagsTable->setTextElideMode(Qt::ElideRight);
    m_tagsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tagsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tagsTable->setFocusPolicy(Qt::NoFocus);
    m_tagsTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_tagsTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_tagsTable->verticalHeader()->setVisible(false);
    m_tagsTable->horizontalHeader()->setVisible(false);
    m_tagsTable->setStyleSheet(QStringLiteral(
        "QTableWidget { background: transparent; border: none; }"
        "QTableWidget::item { border-bottom: 1px solid #F3F4F6; padding: 6px 4px; }"
        "QTableWidget::item:selected { background-color: #F0FDF4; color: inherit; }"
    ));

    connect(m_tagsTable, &QTableWidget::cellClicked, this, [this](int row, int col) {
        Q_UNUSED(col);
        if (row >= 0 && row < m_tagsData.size()) {
            emit tagSelected(m_tagsData.at(row).id);
        }
    });

    layout->addWidget(m_tagsTable, 1);

    return card;
}

void CategoriesPage::setTags(const QVector<TagRow> &rows) {
    m_tagsData = rows;
    m_tagsTable->clearContents();
    m_tagsTable->setColumnCount(3);
    m_tagsTable->setRowCount(rows.size());

    auto *header = m_tagsTable->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::Fixed);
    header->resizeSection(2, 68);

    for (int i = 0; i < rows.size(); ++i) {
        const TagRow &tag = rows.at(i);

        auto *pillWrap = new QWidget(m_tagsTable);
        auto *pillLayout = new QHBoxLayout(pillWrap);
        pillLayout->setContentsMargins(0, 0, 10, 0);
        pillLayout->setSpacing(0);

        auto *pill = new QLabel(QStringLiteral("#%1").arg(tag.name), pillWrap);
        pill->setStyleSheet(QStringLiteral(
            "padding: 3px 9px; border: 1px solid #E5E7EB; border-radius: 6px;"
            "background-color: #F9FAFB; color: #374151; font-size: 12px; font-weight: 500;"
        ));
        pillLayout->addWidget(pill);
        m_tagsTable->setCellWidget(i, 0, pillWrap);

        const QString txLabel = tr("%n transaction(s)", nullptr, tag.transactionsCount);
        auto *countItem = new QTableWidgetItem(txLabel);
        countItem->setFlags((countItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        countItem->setForeground(QBrush(QColor(QStringLiteral("#6B7280"))));
        m_tagsTable->setItem(i, 1, countItem);

        auto *actionsWidget = new QWidget(m_tagsTable);
        auto *actionsLayout = new QHBoxLayout(actionsWidget);
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(4);
        actionsLayout->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        const QString iconBtnStyle = QStringLiteral(
            "QPushButton { border: none; background: transparent; color: #6B7280; padding: 4px; }"
            "QPushButton:hover { color: #111827; background: #F3F4F6; border-radius: 4px; }"
        );

        auto *editBtn = new QPushButton(QStringLiteral("✎"), actionsWidget);
        editBtn->setFixedSize(26, 26);
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setStyleSheet(iconBtnStyle);
        editBtn->setToolTip(QStringLiteral("Modifier l'étiquette"));
        const int tagId = tag.id;
        connect(editBtn, &QPushButton::clicked, this, [this, tagId]() {
            emit editTagRequested(tagId);
        });

        auto *delBtn = new QPushButton(QStringLiteral("🗑"), actionsWidget);
        delBtn->setFixedSize(26, 26);
        delBtn->setCursor(Qt::PointingHandCursor);
        delBtn->setStyleSheet(iconBtnStyle);
        delBtn->setToolTip(QStringLiteral("Supprimer l'étiquette"));
        connect(delBtn, &QPushButton::clicked, this, [this, tagId]() {
            emit deleteTagRequested(tagId);
        });

        actionsLayout->addWidget(editBtn);
        actionsLayout->addWidget(delBtn);
        m_tagsTable->setCellWidget(i, 2, actionsWidget);

        m_tagsTable->setRowHeight(i, 44);
    }
}

void CategoriesPage::onNewCategoryClicked() {
    CategoryTagDialog dlg(CategoryTagDialog::Mode::Category, this);
    if (dlg.exec() == QDialog::Accepted) {
        enregistrerCreation(dlg.resultData());
    }
}

void CategoriesPage::onNewTagClicked() {
    CategoryTagDialog dlg(CategoryTagDialog::Mode::Tag, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    enregistrerCreation(dlg.resultData());
}

void CategoriesPage::onFilterExpensesClicked() {
    if (m_expensesTabBtn->isChecked()) {
        m_incomeTabBtn->setChecked(false);
        m_typeFiltre = QStringLiteral("depense");
    } else {
        m_typeFiltre.clear();
    }
    rafraichir();
}

void CategoriesPage::onFilterIncomeClicked() {
    if (m_incomeTabBtn->isChecked()) {
        m_expensesTabBtn->setChecked(false);
        m_typeFiltre = QStringLiteral("approvisionnement");
    } else {
        m_typeFiltre.clear();
    }
    rafraichir();
}

void CategoriesPage::enregistrerCreation(const CategoryTagDialog::Result &result)
{
    if (result.name.isEmpty()) {
        return;
    }

    QString erreur;
    if (result.mode == CategoryTagDialog::Mode::Category) {
        const bool exists = m_categories.existsByName(result.name, &erreur);
        if (!erreur.isEmpty()) {
            QMessageBox::warning(this, tr("Erreur"),
                                 tr("Impossible de vérifier la catégorie :\n%1").arg(erreur));
            return;
        }
        if (exists) {
            QMessageBox::warning(this, tr("Doublon"),
                                 tr("Une catégorie portant le nom « %1 » existe déjà.").arg(result.name));
            return;
        }

        const QString type = result.kind == CategoryTagDialog::TransactionKind::Income
            ? QStringLiteral("approvisionnement") : QStringLiteral("depense");
        Category category(-1, result.name, result.colorHex, type);
        if (!m_categories.create(category, &erreur)) {
            QMessageBox::warning(this, tr("Erreur"), tr("Impossible de créer la catégorie :\n%1").arg(erreur));
            return;
        }
    } else {
        Etiquette etiquette(-1, result.name);
        if (!m_etiquettes.create(etiquette, &erreur)) {
            QMessageBox::warning(this, tr("Erreur"), tr("Impossible de créer l'étiquette :\n%1").arg(erreur));
            return;
        }
    }

    DataNotifier::instance().notifier();
}

void CategoriesPage::modifierCategorie(int categoryId)
{
    QString erreur;
    const Category category = m_categories.findById(categoryId, &erreur);
    if (!erreur.isEmpty() || category.isNull()) {
        const QString detail = erreur.isEmpty() ? tr("La catégorie n'existe plus.") : erreur;
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger la catégorie :\n%1").arg(detail));
        return;
    }

    CategoryTagDialog dialogue(category, this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    const CategoryTagDialog::Result result = dialogue.resultData();
    if (result.name.isEmpty()) {
        return;
    }

    const bool nameChanged =
        result.name.trimmed().compare(category.nom().trimmed(), Qt::CaseInsensitive) != 0;

    if (nameChanged) {
        const bool exists = m_categories.existsByName(result.name, &erreur);
        if (!erreur.isEmpty()) {
            QMessageBox::warning(this, tr("Erreur"),
                                 tr("Impossible de vérifier la catégorie :\n%1").arg(erreur));
            return;
        }
        if (exists) {
            QMessageBox::warning(this, tr("Doublon"),
                                 tr("Une catégorie portant le nom « %1 » existe déjà.").arg(result.name));
            return;
        }
    }

    Category modifiee = category;
    modifiee.setNom(result.name);
    modifiee.setCouleur(result.colorHex);
    modifiee.setType(result.kind == CategoryTagDialog::TransactionKind::Income
                         ? QStringLiteral("approvisionnement") : QStringLiteral("depense"));
    if (!m_categories.update(modifiee, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de modifier la catégorie :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void CategoriesPage::supprimerCategorie(int categoryId)
{
    QString erreur;
    const Category category = m_categories.findById(categoryId, &erreur);
    if (!erreur.isEmpty() || category.isNull()) {
        const QString detail = erreur.isEmpty() ? tr("La catégorie n'existe plus.") : erreur;
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger la catégorie :\n%1").arg(detail));
        return;
    }

    const QList<Transaction> transactions = m_transactions.findByCategoryId(categoryId, &erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de vérifier la catégorie :\n%1").arg(erreur));
        return;
    }
    if (!transactions.isEmpty()) {
        QMessageBox::information(this, tr("Catégorie utilisée"),
                                 tr("Cette catégorie est utilisée par %n transaction(s) et ne peut pas être supprimée.",
                                    nullptr, transactions.size()));
        return;
    }

    const QString message = tr("Supprimer la catégorie « %1 » ?").arg(category.nom())
        + QStringLiteral("\n\n")
        + tr("Les récurrences qui l'utilisent peuvent empêcher sa suppression.")
        + QStringLiteral("\n")
        + tr("Cette action est irréversible.");
    if (QMessageBox::question(this, tr("Supprimer la catégorie"), message,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    if (!m_categories.remove(categoryId, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de supprimer la catégorie :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void CategoriesPage::modifierEtiquette(int tagId)
{
    QString erreur;
    const Etiquette etiquette = m_etiquettes.findById(tagId, &erreur);
    if (!erreur.isEmpty() || etiquette.isNull()) {
        const QString detail = erreur.isEmpty() ? tr("L'étiquette n'existe plus.") : erreur;
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger l'étiquette :\n%1").arg(detail));
        return;
    }

    CategoryTagDialog dialogue(etiquette, this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    Etiquette modifiee = etiquette;
    modifiee.setNom(dialogue.resultData().name);
    if (!m_etiquettes.update(modifiee, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de modifier l'étiquette :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void CategoriesPage::supprimerEtiquette(int tagId)
{
    QString erreur;
    const Etiquette etiquette = m_etiquettes.findById(tagId, &erreur);
    if (!erreur.isEmpty() || etiquette.isNull()) {
        const QString detail = erreur.isEmpty() ? tr("L'étiquette n'existe plus.") : erreur;
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger l'étiquette :\n%1").arg(detail));
        return;
    }

    const int nombreTransactions = m_etiquettes.transactionCount(tagId, &erreur);
    if (!erreur.isEmpty() || nombreTransactions < 0) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de vérifier l'étiquette :\n%1").arg(erreur));
        return;
    }

    QString message = tr("Supprimer l'étiquette « %1 » ?").arg(etiquette.nom());
    if (nombreTransactions > 0) {
        message += QStringLiteral("\n\n")
            + tr("Elle sera retirée de ses %n transaction(s), sans supprimer ces transactions.",
                 nullptr, nombreTransactions);
    }
    message += QStringLiteral("\n") + tr("Cette action est irréversible.");
    if (QMessageBox::question(this, tr("Supprimer l'étiquette"), message,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    if (!m_etiquettes.remove(tagId, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de supprimer l'étiquette :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

QWidget *CategoriesPage::buildColorPaletteCard() {
    QFrame *card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(10);

    QLabel *cardTitle = new QLabel(QStringLiteral("Palette de couleurs"), card);
    cardTitle->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700;"));
    layout->addWidget(cardTitle);

    QLabel *description = new QLabel(
        QStringLiteral("Couleurs proposées par défaut, lisibles en thème clair et sombre. « Personnaliser... » ouvre le sélecteur de couleur."),
        card);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color: #6B7280; font-size: 13px;"));
    layout->addWidget(description);

    const QStringList paletteHex = {
        QStringLiteral("#0F766E"), // Sarcelle / Alimentation
        QStringLiteral("#1D4ED8"), // Bleu / Logement
        QStringLiteral("#D97706"), // Ambre / Transport
        QStringLiteral("#7C3AED"), // Violet / Factures
        QStringLiteral("#65A30D"), // Vert lime / Loisirs
        QStringLiteral("#DB2777"), // Rose / Communication
        QStringLiteral("#DC2626"), // Rouge / Santé
        QStringLiteral("#0D9488"), // Turquoise
        QStringLiteral("#2563EB"), // Bleu royal
        QStringLiteral("#EA580C"), // Orange vif
        QStringLiteral("#9333EA")  // Violet profond
    };

    QHBoxLayout *swatches = new QHBoxLayout();
    swatches->setContentsMargins(0, 4, 0, 0);
    swatches->setSpacing(10);

    for (const QString &hex : paletteHex) {
        auto *swatchBtn = new QPushButton(card);
        swatchBtn->setFixedSize(28, 28);
        swatchBtn->setCursor(Qt::PointingHandCursor);
        swatchBtn->setToolTip(hex);
        swatchBtn->setStyleSheet(QStringLiteral(
            "QPushButton {"
            "  background-color: %1;"
            "  border: 2px solid transparent;"
            "  border-radius: 6px;"
            "}"
            "QPushButton:hover {"
            "  border: 2px solid #111827;"
            "}"
        ).arg(hex));

        connect(swatchBtn, &QPushButton::clicked, this, [this, hex]() {
            emit paletteColorSelected(hex);
        });

        swatches->addWidget(swatchBtn);
    }

    swatches->addStretch();
    layout->addLayout(swatches);

    return card;
}
