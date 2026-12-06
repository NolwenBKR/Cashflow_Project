#include "CategoriesPage.h"
#include "../../dialogs/CategoryTagDialog.h"

#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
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
    loadSampleCategories();
    loadSampleTags();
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
    m_expensesTabBtn->setChecked(true);

    QHBoxLayout *tabs = new QHBoxLayout();
    tabs->setSpacing(8);
    tabs->addWidget(m_expensesTabBtn);
    tabs->addWidget(m_incomeTabBtn);
    tabs->addStretch();
    layout->addLayout(tabs);

    connect(m_expensesTabBtn, &QPushButton::clicked, this, &CategoriesPage::onFilterExpensesClicked);
    connect(m_incomeTabBtn, &QPushButton::clicked, this, &CategoriesPage::onFilterIncomeClicked);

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
    header->setSectionResizeMode(4, QHeaderView::Fixed);            // Action
    header->resizeSection(4, 40);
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
    m_categoriesData = rows;
    if (!m_categoriesTable) {
        return;
    }

    m_categoriesTable->clearContents();
    m_categoriesTable->setRowCount(rows.size());

    for (int i = 0; i < rows.size(); ++i) {
        const CategoryRow &row = rows.at(i);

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
        actionLayout->setSpacing(0);
        actionLayout->setAlignment(Qt::AlignCenter);

        auto *editBtn = new QPushButton(QStringLiteral("✎"), actionWrap);
        editBtn->setFixedSize(28, 28);
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setToolTip(QStringLiteral("Modifier la catégorie"));
        connect(editBtn, &QPushButton::clicked, this, [this, i]() {
            if (i >= 0 && i < m_categoriesData.size()) {
                emit editCategoryRequested(m_categoriesData.at(i).id);
            }
        });

        actionLayout->addWidget(editBtn);
        m_categoriesTable->setCellWidget(i, 4, actionWrap);

        m_categoriesTable->setRowHeight(i, 44);
    }
}

void CategoriesPage::loadSampleCategories() {
    QVector<CategoryRow> rows;
    rows.reserve(7);

    auto makeRow = [](int id, const QString &name, const QString &hex,
                      int count, const QString &total) {
        CategoryRow r;
        r.id = id;
        r.name = name;
        r.colorHex = hex;
        r.transactionsCount = count;
        r.monthTotal = total;
        return r;
    };

    rows.append(makeRow(1, QStringLiteral("Alimentation"),  QStringLiteral("#0F766E"), 14, QStringLiteral("98 500 FCFA")));
    rows.append(makeRow(2, QStringLiteral("Logement"),      QStringLiteral("#1D4ED8"),  1, QStringLiteral("85 000 FCFA")));
    rows.append(makeRow(3, QStringLiteral("Transport"),     QStringLiteral("#D97706"),  9, QStringLiteral("46 250 FCFA")));
    rows.append(makeRow(4, QStringLiteral("Factures"),      QStringLiteral("#7C3AED"),  3, QStringLiteral("38 000 FCFA")));
    rows.append(makeRow(5, QStringLiteral("Loisirs"),       QStringLiteral("#65A30D"),  4, QStringLiteral("25 000 FCFA")));
    rows.append(makeRow(6, QStringLiteral("Communication"), QStringLiteral("#DB2777"),  2, QStringLiteral("20 000 FCFA")));
    rows.append(makeRow(7, QStringLiteral("Santé"),         QStringLiteral("#DC2626"),  0, QStringLiteral("—")));

    setCategories(rows);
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

        const QString txLabel = tag.transactionsCount <= 1
            ? QStringLiteral("%1 transaction").arg(tag.transactionsCount)
            : QStringLiteral("%1 transactions").arg(tag.transactionsCount);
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
        connect(editBtn, &QPushButton::clicked, this, [this, i]() {
            if (i >= 0 && i < m_tagsData.size()) {
                emit editTagRequested(m_tagsData.at(i).id);
            }
        });

        auto *delBtn = new QPushButton(QStringLiteral("🗑"), actionsWidget);
        delBtn->setFixedSize(26, 26);
        delBtn->setCursor(Qt::PointingHandCursor);
        delBtn->setStyleSheet(iconBtnStyle);
        delBtn->setToolTip(QStringLiteral("Supprimer l'étiquette"));
        connect(delBtn, &QPushButton::clicked, this, [this, i]() {
            if (i >= 0 && i < m_tagsData.size()) {
                emit deleteTagRequested(m_tagsData.at(i).id);
            }
        });

        actionsLayout->addWidget(editBtn);
        actionsLayout->addWidget(delBtn);
        m_tagsTable->setCellWidget(i, 2, actionsWidget);

        m_tagsTable->setRowHeight(i, 44);
    }
}

void CategoriesPage::loadSampleTags() {
    QVector<TagRow> tags;
    tags.reserve(6);
    tags.append(TagRow(1, QStringLiteral("courses"),   14));
    tags.append(TagRow(2, QStringLiteral("pro"),        6));
    tags.append(TagRow(3, QStringLiteral("maison"),     5));
    tags.append(TagRow(4, QStringLiteral("récurrent"),  8));
    tags.append(TagRow(5, QStringLiteral("sorties"),    4));
    tags.append(TagRow(6, QStringLiteral("urgent"),     1));
    setTags(tags);
}

void CategoriesPage::onNewCategoryClicked() {
    CategoryTagDialog dlg(CategoryTagDialog::Mode::Category, this);
    if (dlg.exec() == QDialog::Accepted) {
        const CategoryTagDialog::Result res = dlg.resultData();
        Q_UNUSED(res);
        // Persister via ICategoryRepository puis appeler setCategories(...)
    }
}

void CategoriesPage::onNewTagClicked() {
    CategoryTagDialog dlg(CategoryTagDialog::Mode::Tag, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    const CategoryTagDialog::Result res = dlg.resultData();
    if (res.name.isEmpty()) {
        return;
    }

    // Si l'utilisateur a basculé sur "Catégorie" dans la modale
    if (res.mode == CategoryTagDialog::Mode::Category) {
        int nextId = 1;
        for (const CategoryRow &row : m_categoriesData) {
            if (row.id >= nextId) {
                nextId = row.id + 1;
            }
        }

        CategoryRow newCat;
        newCat.id = nextId;
        newCat.name = res.name;
        newCat.colorHex = res.colorHex;
        newCat.transactionsCount = 0;
        newCat.monthTotal = QStringLiteral("—");

        QVector<CategoryRow> updated = m_categoriesData;
        updated.append(newCat);
        setCategories(updated);
        return;
    }

    // Cas "Étiquette" : vérifier si elle existe déjà (insensible à la casse)
    for (const TagRow &existing : qAsConst(m_tagsData)) {
        if (existing.name.compare(res.name, Qt::CaseInsensitive) == 0) {
            return;
        }
    }

    int nextTagId = 1;
    for (const TagRow &tag : qAsConst(m_tagsData)) {
        if (tag.id >= nextTagId) {
            nextTagId = tag.id + 1;
        }
    }

    TagRow newTag;
    newTag.id = nextTagId;
    newTag.name = res.name;
    newTag.transactionsCount = 0;

    QVector<TagRow> updatedTags = m_tagsData;
    updatedTags.append(newTag);
    setTags(updatedTags);
}

void CategoriesPage::onFilterExpensesClicked() {
    m_expensesTabBtn->setChecked(true);
    m_incomeTabBtn->setChecked(false);
    // Recharger les catégories de type Dépense puis appeler setCategories(...)
}

void CategoriesPage::onFilterIncomeClicked() {
    m_expensesTabBtn->setChecked(false);
    m_incomeTabBtn->setChecked(true);
    // Recharger les catégories de type Revenu puis appeler setCategories(...)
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
