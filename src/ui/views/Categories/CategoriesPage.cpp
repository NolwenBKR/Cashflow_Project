// src/ui/views/Categories/CategoriesPage.cpp
#include "CategoriesPage.h"
#include "../../dialogs/CategoryTagDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

CategoriesPage::CategoriesPage(QWidget *parent)
    : QWidget(parent) {
    buildUi();
}

void CategoriesPage::buildUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // En-tête + groupe d'actions (même modale, deux points d'entrée)
    QLabel *title = new QLabel(QStringLiteral("Catégories & étiquettes"), this);
    QLabel *subtitle = new QLabel(QStringLiteral("Classez vos transactions avec des couleurs."), this);
    QVBoxLayout *titleBox = new QVBoxLayout();
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);

    QPushButton *addCategoryBtn = new QPushButton(QStringLiteral("+ Nouvelle catégorie"), this);
    addCategoryBtn->setProperty("variant", QStringLiteral("primary"));

    QPushButton *addTagBtn = new QPushButton(QStringLiteral("+ Nouvelle étiquette"), this);
    addTagBtn->setProperty("variant", QStringLiteral("secondary"));

    QHBoxLayout *actionsGroup = new QHBoxLayout();
    actionsGroup->setSpacing(8);
    actionsGroup->addWidget(addCategoryBtn);
    actionsGroup->addWidget(addTagBtn);

    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->addLayout(titleBox);
    topBar->addStretch();
    topBar->addLayout(actionsGroup);
    mainLayout->addLayout(topBar);

    connect(addCategoryBtn, &QPushButton::clicked, this, &CategoriesPage::onNewCategoryClicked);
    connect(addTagBtn, &QPushButton::clicked, this, &CategoriesPage::onNewTagClicked);

    // Grille 2 colonnes : Catégories (gauche) / Étiquettes (droite)
    QHBoxLayout *columnsLayout = new QHBoxLayout();
    columnsLayout->addWidget(buildCategoriesCard(), 3);
    columnsLayout->addWidget(buildTagsCard(), 2);
    mainLayout->addLayout(columnsLayout);

    // Carte pleine largeur en bas : Palette de couleurs
    mainLayout->addWidget(buildColorPaletteCard());
}

QWidget *CategoriesPage::buildCategoriesCard() {
    QFrame *card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));
    QVBoxLayout *layout = new QVBoxLayout(card);

    layout->addWidget(new QLabel(QStringLiteral("Catégories"), card));

    m_expensesTabBtn = new QPushButton(QStringLiteral("Dépenses"), card);
    m_incomeTabBtn = new QPushButton(QStringLiteral("Revenus"), card);
    m_expensesTabBtn->setCheckable(true);
    m_incomeTabBtn->setCheckable(true);
    m_expensesTabBtn->setChecked(true);

    QHBoxLayout *tabs = new QHBoxLayout();
    tabs->addWidget(m_expensesTabBtn);
    tabs->addWidget(m_incomeTabBtn);
    tabs->addStretch();
    layout->addLayout(tabs);

    connect(m_expensesTabBtn, &QPushButton::clicked, this, &CategoriesPage::onFilterExpensesClicked);
    connect(m_incomeTabBtn, &QPushButton::clicked, this, &CategoriesPage::onFilterIncomeClicked);

    m_categoriesTable = new QTableWidget(0, 5, card);
    m_categoriesTable->setProperty("role", QStringLiteral("table"));
    m_categoriesTable->setHorizontalHeaderLabels({
        QStringLiteral("CATÉGORIE"),
        QStringLiteral("COULEUR"),
        QStringLiteral("TRANSACTIONS"),
        QStringLiteral("TOTAL DU MOIS"),
        QString()
    });
    layout->addWidget(m_categoriesTable);

    return card;
}

QWidget *CategoriesPage::buildTagsCard() {
    QFrame *card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));
    QVBoxLayout *layout = new QVBoxLayout(card);

    layout->addWidget(new QLabel(QStringLiteral("Étiquettes"), card));
    layout->addWidget(new QLabel(
        QStringLiteral("Une transaction peut porter plusieurs étiquettes. Cliquez sur une étiquette pour voir ses transactions."),
        card));

    m_tagsTable = new QTableWidget(0, 4, card);
    m_tagsTable->setProperty("role", QStringLiteral("headless-table"));
    m_tagsTable->verticalHeader()->setVisible(false);
    m_tagsTable->horizontalHeader()->setVisible(false);
    layout->addWidget(m_tagsTable);

    return card;
}

QWidget *CategoriesPage::buildColorPaletteCard() {
    QFrame *card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));
    QVBoxLayout *layout = new QVBoxLayout(card);

    layout->addWidget(new QLabel(QStringLiteral("Palette de couleurs"), card));
    layout->addWidget(new QLabel(
        QStringLiteral("Couleurs proposées par défaut, lisibles en thème clair et sombre. « Personnaliser... » ouvre le sélecteur de couleur."),
        card));

    QHBoxLayout *swatches = new QHBoxLayout();
    swatches->addStretch();
    layout->addLayout(swatches);

    return card;
}

void CategoriesPage::onNewCategoryClicked() {
    CategoryTagDialog dlg(CategoryTagDialog::Mode::Category, this);
    if (dlg.exec() == QDialog::Accepted) {
        const CategoryTagDialog::Result res = dlg.resultData();
        Q_UNUSED(res);
        // Persister via ICategoryRepository puis rafraîchir la table
    }
}

void CategoriesPage::onNewTagClicked() {
    CategoryTagDialog dlg(CategoryTagDialog::Mode::Tag, this);
    if (dlg.exec() == QDialog::Accepted) {
        const CategoryTagDialog::Result res = dlg.resultData();
        Q_UNUSED(res);
        // Persister l'étiquette puis rafraîchir la liste
    }
}

void CategoriesPage::onFilterExpensesClicked() {
    m_expensesTabBtn->setChecked(true);
    m_incomeTabBtn->setChecked(false);
    // Recharger les catégories de type Dépense
}

void CategoriesPage::onFilterIncomeClicked() {
    m_expensesTabBtn->setChecked(false);
    m_incomeTabBtn->setChecked(true);
    // Recharger les catégories de type Revenu
}
