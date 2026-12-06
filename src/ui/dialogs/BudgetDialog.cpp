#include "BudgetDialog.h"

#include <QCheckBox>
#include <QDateEdit>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

BudgetDialog::BudgetDialog(const QList<Category> &categories,
                           const Budget &budget,
                           QWidget *parent)
    : QDialog(parent)
    , m_budgetInitial(budget)
{
    setModal(true);
    setMinimumWidth(520);
    const bool creation = budget.isNull();
    setWindowTitle(creation ? tr("Nouveau budget") : tr("Modifier le budget"));

    buildUi(categories);
    peuplerDepuisBudget(budget);
    mettreAJourEtatValidation();
}

void BudgetDialog::buildUi(const QList<Category> &categories)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 20, 24, 20);
    rootLayout->setSpacing(14);

    // 1. Nom du budget
    auto *nomLabel = new QLabel(tr("Nom du budget"), this);
    nomLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    rootLayout->addWidget(nomLabel);

    m_nomEdit = new QLineEdit(this);
    m_nomEdit->setPlaceholderText(tr("Ex. Maison & télécom, Alimentation..."));
    rootLayout->addWidget(m_nomEdit);

    // 2. Catégories concernées (grille 2 colonnes)
    auto *catsLabel = new QLabel(tr("Catégories concernées"), this);
    catsLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    rootLayout->addWidget(catsLabel);

    auto *catsFrame = new QFrame(this);
    catsFrame->setObjectName(QStringLiteral("categoriesBox"));
    catsFrame->setStyleSheet(QStringLiteral(
        "QFrame#categoriesBox { border: 1px solid #D1D5DB; border-radius: 10px; background: #FFFFFF; }"
        "QFrame#categoriesBox QLabel { border: none; background: transparent; }"
    ));
    auto *catsOuterLayout = new QVBoxLayout(catsFrame);
    catsOuterLayout->setContentsMargins(12, 10, 12, 10);

    auto *gridWidget = new QWidget(catsFrame);
    auto *gridLayout = new QGridLayout(gridWidget);
    gridLayout->setContentsMargins(0, 0, 0, 0);
    gridLayout->setHorizontalSpacing(16);
    gridLayout->setVerticalSpacing(10);

    int index = 0;
    for (const Category &cat : categories) {
        if (cat.type() == QStringLiteral("approvisionnement")) {
            continue;
        }

        auto *cellWidget = new QWidget(gridWidget);
        auto *cellLayout = new QHBoxLayout(cellWidget);
        cellLayout->setContentsMargins(0, 0, 0, 0);
        cellLayout->setSpacing(8);

        auto *chk = new QCheckBox(cat.nom(), cellWidget);
        chk->setCursor(Qt::PointingHandCursor);

        auto *dot = new QLabel(cellWidget);
        dot->setFixedSize(10, 10);
        const QString couleur = cat.couleur().isEmpty() ? QStringLiteral("#0F766E") : cat.couleur();
        dot->setStyleSheet(QStringLiteral(
            "background-color: %1; border-radius: 5px;"
        ).arg(couleur));

        connect(chk, &QCheckBox::toggled, this, &BudgetDialog::mettreAJourEtatValidation);

        cellLayout->addWidget(chk);
        cellLayout->addWidget(dot);
        cellLayout->addStretch();

        const int row = index / 2;
        const int col = index % 2;
        gridLayout->addWidget(cellWidget, row, col);
        m_casesCategories.insert(cat.id(), chk);
        ++index;
    }

    if (m_casesCategories.isEmpty()) {
        auto *emptyLbl = new QLabel(tr("Aucune catégorie de dépense disponible."), gridWidget);
        emptyLbl->setStyleSheet(QStringLiteral("color: #6B7280;"));
        gridLayout->addWidget(emptyLbl, 0, 0);
    }

    auto *scrollArea = new QScrollArea(catsFrame);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setMaximumHeight(175);
    scrollArea->setWidget(gridWidget);
    catsOuterLayout->addWidget(scrollArea);
    rootLayout->addWidget(catsFrame);

    // 3. Plafond + Date de début + Date de fin
    auto *rowDatesPlafond = new QHBoxLayout();
    rowDatesPlafond->setSpacing(12);

    auto *plafondCol = new QVBoxLayout();
    plafondCol->setSpacing(6);
    auto *plafondLabel = new QLabel(tr("Plafond"), this);
    plafondLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_plafondSpin = new QSpinBox(this);
    m_plafondSpin->setRange(100, 1999999999);
    m_plafondSpin->setSingleStep(5000);
    m_plafondSpin->setGroupSeparatorShown(true);
    m_plafondSpin->setSuffix(QStringLiteral(" FCFA"));
    plafondCol->addWidget(plafondLabel);
    plafondCol->addWidget(m_plafondSpin);

    auto *debutCol = new QVBoxLayout();
    debutCol->setSpacing(6);
    auto *debutLabel = new QLabel(tr("Date de début"), this);
    debutLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_dateDebutEdit = new QDateEdit(this);
    m_dateDebutEdit->setCalendarPopup(true);
    m_dateDebutEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    debutCol->addWidget(debutLabel);
    debutCol->addWidget(m_dateDebutEdit);

    auto *finCol = new QVBoxLayout();
    finCol->setSpacing(6);
    auto *finLabel = new QLabel(tr("Date de fin"), this);
    finLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_dateFinEdit = new QDateEdit(this);
    m_dateFinEdit->setCalendarPopup(true);
    m_dateFinEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    finCol->addWidget(finLabel);
    finCol->addWidget(m_dateFinEdit);

    rowDatesPlafond->addLayout(plafondCol, 2);
    rowDatesPlafond->addLayout(debutCol, 1);
    rowDatesPlafond->addLayout(finCol, 1);
    rootLayout->addLayout(rowDatesPlafond);

    connect(m_dateDebutEdit, &QDateEdit::dateChanged, this, &BudgetDialog::onDateDebutChanged);
    connect(m_dateFinEdit, &QDateEdit::dateChanged, this, &BudgetDialog::mettreAJourEtatValidation);

    // 4. Seuil d'alerte
    m_seuilLabel = new QLabel(this);
    m_seuilLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    rootLayout->addWidget(m_seuilLabel);

    m_seuilSlider = new QSlider(Qt::Horizontal, this);
    m_seuilSlider->setRange(10, 100);
    m_seuilSlider->setSingleStep(5);
    m_seuilSlider->setPageStep(10);
    m_seuilSlider->setStyleSheet(QStringLiteral(
        "QSlider::groove:horizontal { height: 6px; background: #E5E7EB; border-radius: 3px; }"
        "QSlider::sub-page:horizontal { background: #0F766E; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: #0F766E; width: 16px; height: 16px;"
        "  margin: -5px 0; border-radius: 8px; }"
    ));
    connect(m_seuilSlider, &QSlider::valueChanged, this, &BudgetDialog::onSeuilChanged);
    rootLayout->addWidget(m_seuilSlider);

    // 5. Pied de dialogue
    auto *footerLayout = new QHBoxLayout();
    footerLayout->setContentsMargins(0, 8, 0, 0);
    footerLayout->setSpacing(10);
    footerLayout->addStretch();

    auto *annulerBtn = new QPushButton(tr("Annuler"), this);
    annulerBtn->setProperty("variant", QStringLiteral("secondary"));
    connect(annulerBtn, &QPushButton::clicked, this, &QDialog::reject);

    m_boutonEnregistrer = new QPushButton(
        m_budgetInitial.isNull() ? tr("Créer le budget") : tr("Enregistrer"), this);
    m_boutonEnregistrer->setProperty("variant", QStringLiteral("primary"));
    m_boutonEnregistrer->setDefault(true);
    m_boutonEnregistrer->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #0F766E; color: #FFFFFF; border: none;"
        "  border-radius: 8px; padding: 8px 16px; font-weight: 600; }"
        "QPushButton:hover { background-color: #115E59; }"
        "QPushButton:disabled { background-color: #9CA3AF; }"
    ));
    connect(m_boutonEnregistrer, &QPushButton::clicked, this, &QDialog::accept);

    footerLayout->addWidget(annulerBtn);
    footerLayout->addWidget(m_boutonEnregistrer);
    rootLayout->addLayout(footerLayout);

    connect(m_nomEdit, &QLineEdit::textChanged, this, &BudgetDialog::mettreAJourEtatValidation);
    connect(m_plafondSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &BudgetDialog::mettreAJourEtatValidation);
}

void BudgetDialog::peuplerDepuisBudget(const Budget &budget)
{
    const QDate aujourdhui = QDate::currentDate();
    const QDate debutDefaut(aujourdhui.year(), aujourdhui.month(), 1);
    const QDate finDefaut(aujourdhui.year(), aujourdhui.month(), aujourdhui.daysInMonth());

    if (budget.isNull()) {
        m_plafondSpin->setValue(50000);
        m_dateDebutEdit->setDate(debutDefaut);
        m_dateFinEdit->setDate(finDefaut);
        m_seuilSlider->setValue(80);
        onSeuilChanged(80);
        return;
    }

    m_nomEdit->setText(budget.nom());
    m_plafondSpin->setValue(static_cast<int>(budget.plafond()));

    const QDate debut = budget.dateDebut().isValid() ? budget.dateDebut() : debutDefaut;
    const QDate fin = budget.dateFin().isValid() ? budget.dateFin() : finDefaut;
    m_dateDebutEdit->setDate(debut);
    m_dateFinEdit->setDate(fin < debut ? debut : fin);

    const int seuil = qBound(10, budget.seuilAlerte(), 100);
    m_seuilSlider->setValue(seuil);
    onSeuilChanged(seuil);

    for (auto it = m_casesCategories.begin(); it != m_casesCategories.end(); ++it) {
        it.value()->setChecked(budget.categoryIds().contains(it.key()));
    }
}

void BudgetDialog::onDateDebutChanged(const QDate &date)
{
    if (m_dateFinEdit && m_dateFinEdit->date() < date) {
        m_dateFinEdit->setDate(date);
    }
    mettreAJourEtatValidation();
}

void BudgetDialog::onSeuilChanged(int valeur)
{
    m_seuilLabel->setText(tr("M'alerter à partir de : %1 %").arg(valeur));
}

void BudgetDialog::mettreAJourEtatValidation()
{
    bool hasCategory = false;
    for (QCheckBox *chk : m_casesCategories) {
        if (chk && chk->isChecked()) {
            hasCategory = true;
            break;
        }
    }

    const bool datesValides = m_dateDebutEdit->date().isValid()
                              && m_dateFinEdit->date().isValid()
                              && m_dateFinEdit->date() >= m_dateDebutEdit->date();

    const bool valid = !m_nomEdit->text().trimmed().isEmpty()
                       && m_plafondSpin->value() > 0
                       && hasCategory
                       && datesValides;
    m_boutonEnregistrer->setEnabled(valid);
}

Budget BudgetDialog::budget() const
{
    Budget resultat = m_budgetInitial;
    resultat.setNom(m_nomEdit->text().trimmed());
    resultat.setPlafond(static_cast<qint64>(m_plafondSpin->value()));
    resultat.setDateDebut(m_dateDebutEdit->date());
    resultat.setDateFin(m_dateFinEdit->date());
    resultat.setSeuilAlerte(m_seuilSlider->value());

    if (resultat.periode().isEmpty()) {
        resultat.setPeriode(QStringLiteral("mensuelle"));
    }

    QList<int> selectedIds;
    for (auto it = m_casesCategories.begin(); it != m_casesCategories.end(); ++it) {
        if (it.value() && it.value()->isChecked()) {
            selectedIds.append(it.key());
        }
    }
    resultat.setCategoryIds(selectedIds);

    return resultat;
}
