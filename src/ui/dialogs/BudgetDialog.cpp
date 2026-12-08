#include "BudgetDialog.h"

#include "../components/CategoryBadge.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {

class CategorySelectionRow : public QWidget
{
public:
    explicit CategorySelectionRow(QWidget *parent = nullptr)
        : QWidget(parent)
    {
    }

    void setCheckBox(QCheckBox *checkBox)
    {
        m_checkBox = checkBox;
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_checkBox) {
            m_checkBox->setChecked(!m_checkBox->isChecked());
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

private:
    QCheckBox *m_checkBox = nullptr;
};

} // namespace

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
    nomLabel->setProperty("role", QStringLiteral("field-label"));
    rootLayout->addWidget(nomLabel);

    m_nomEdit = new QLineEdit(this);
    m_nomEdit->setPlaceholderText(tr("Ex. Maison & télécom, Alimentation..."));
    rootLayout->addWidget(m_nomEdit);

    // 2. Catégories concernées (grille 2 colonnes)
    auto *catsLabel = new QLabel(tr("Catégories concernées"), this);
    catsLabel->setProperty("role", QStringLiteral("field-label"));
    rootLayout->addWidget(catsLabel);

    auto *catsFrame = new QFrame(this);
    catsFrame->setObjectName(QStringLiteral("categoriesBox"));
    auto *catsOuterLayout = new QVBoxLayout(catsFrame);
    catsOuterLayout->setContentsMargins(12, 10, 12, 10);

    auto *gridWidget = new QWidget(catsFrame);
    gridWidget->setStyleSheet(QStringLiteral("background: transparent;"));
    auto *gridLayout = new QGridLayout(gridWidget);
    gridLayout->setContentsMargins(0, 0, 0, 0);
    gridLayout->setHorizontalSpacing(16);
    gridLayout->setVerticalSpacing(10);

    int index = 0;
    for (const Category &cat : categories) {
        if (cat.type() == QStringLiteral("approvisionnement")) {
            continue;
        }

        auto *cellWidget = new CategorySelectionRow(gridWidget);
        auto *cellLayout = new QHBoxLayout(cellWidget);
        cellLayout->setContentsMargins(0, 0, 0, 0);
        cellLayout->setSpacing(8);

        auto *chk = new QCheckBox(cellWidget);
        chk->setCursor(Qt::PointingHandCursor);
        chk->setAccessibleName(cat.nom());
        chk->setFixedWidth(20);
        static_cast<CategorySelectionRow *>(cellWidget)->setCheckBox(chk);

        connect(chk, &QCheckBox::toggled, this, &BudgetDialog::mettreAJourEtatValidation);

        cellLayout->addWidget(chk);
        cellLayout->addWidget(new CategoryBadge(cat.nom(), cat.couleur(), cellWidget));
        cellLayout->addStretch();

        const int row = index / 2;
        const int col = index % 2;
        gridLayout->addWidget(cellWidget, row, col);
        m_casesCategories.insert(cat.id(), chk);
        ++index;
    }

    if (m_casesCategories.isEmpty()) {
        auto *emptyLbl = new QLabel(tr("Aucune catégorie de dépense disponible."), gridWidget);
        emptyLbl->setProperty("role", QStringLiteral("muted"));
        gridLayout->addWidget(emptyLbl, 0, 0);
    }

    auto *scrollArea = new QScrollArea(catsFrame);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setMaximumHeight(175);
    scrollArea->setWidget(gridWidget);
    catsOuterLayout->addWidget(scrollArea);
    rootLayout->addWidget(catsFrame);

    // 3. Plafond + période
    auto *rowPlafondPeriode = new QHBoxLayout();
    rowPlafondPeriode->setSpacing(12);

    auto *plafondCol = new QVBoxLayout();
    plafondCol->setSpacing(6);
    auto *plafondLabel = new QLabel(tr("Plafond"), this);
    plafondLabel->setProperty("role", QStringLiteral("field-label"));
    m_plafondSpin = new QSpinBox(this);
    m_plafondSpin->setRange(100, 1999999999);
    m_plafondSpin->setSingleStep(5000);
    m_plafondSpin->setGroupSeparatorShown(true);
    m_plafondSpin->setSuffix(QStringLiteral(" FCFA"));
    plafondCol->addWidget(plafondLabel);
    plafondCol->addWidget(m_plafondSpin);

    auto *periodeCol = new QVBoxLayout();
    periodeCol->setSpacing(6);
    auto *periodeLabel = new QLabel(tr("Période"), this);
    periodeLabel->setProperty("role", QStringLiteral("field-label"));
    m_periodeCombo = new QComboBox(this);
    m_periodeCombo->setObjectName(QStringLiteral("budgetPeriod"));
    m_periodeCombo->addItem(tr("Hebdomadaire"), QStringLiteral("hebdomadaire"));
    m_periodeCombo->addItem(tr("Mensuelle"), QStringLiteral("mensuelle"));
    m_periodeCombo->addItem(tr("Annuelle"), QStringLiteral("annuelle"));
    periodeCol->addWidget(periodeLabel);
    periodeCol->addWidget(m_periodeCombo);

    rowPlafondPeriode->addLayout(plafondCol, 1);
    rowPlafondPeriode->addLayout(periodeCol, 1);
    rootLayout->addLayout(rowPlafondPeriode);

    // 4. Période couverte, calculée depuis sa date de début
    auto *rowDates = new QHBoxLayout();
    rowDates->setSpacing(12);

    auto *debutCol = new QVBoxLayout();
    debutCol->setSpacing(6);
    auto *debutLabel = new QLabel(tr("Date de début"), this);
    debutLabel->setProperty("role", QStringLiteral("field-label"));
    m_dateDebutEdit = new QDateEdit(this);
    m_dateDebutEdit->setObjectName(QStringLiteral("budgetStartDate"));
    m_dateDebutEdit->setCalendarPopup(true);
    m_dateDebutEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    debutCol->addWidget(debutLabel);
    debutCol->addWidget(m_dateDebutEdit);

    auto *finCol = new QVBoxLayout();
    finCol->setSpacing(6);
    auto *finLabel = new QLabel(tr("Date de fin (modifiable)"), this);
    finLabel->setProperty("role", QStringLiteral("field-label"));
    m_dateFinEdit = new QDateEdit(this);
    m_dateFinEdit->setCalendarPopup(true);
    m_dateFinEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateFinEdit->setObjectName(QStringLiteral("budgetEndDate"));
    m_dateFinEdit->setToolTip(tr("Date suggérée selon la période, modifiable pour un budget personnalisé."));
    finCol->addWidget(finLabel);
    finCol->addWidget(m_dateFinEdit);

    rowDates->addLayout(debutCol, 1);
    rowDates->addLayout(finCol, 1);
    rootLayout->addLayout(rowDates);

    connect(m_dateDebutEdit, &QDateEdit::dateChanged, this, &BudgetDialog::onDateDebutChanged);
    connect(m_dateFinEdit, &QDateEdit::dateChanged, this, &BudgetDialog::mettreAJourEtatValidation);
    connect(m_periodeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BudgetDialog::onPeriodeChanged);

    // 4. Seuil d'alerte
    m_seuilLabel = new QLabel(this);
    m_seuilLabel->setProperty("role", QStringLiteral("field-label"));
    rootLayout->addWidget(m_seuilLabel);

    m_seuilSlider = new QSlider(Qt::Horizontal, this);
    m_seuilSlider->setRange(10, 100);
    m_seuilSlider->setSingleStep(5);
    m_seuilSlider->setPageStep(10);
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

    if (budget.isNull()) {
        m_plafondSpin->setValue(50000);
        m_dateDebutEdit->setDate(debutDefaut);
        m_periodeCombo->setCurrentIndex(m_periodeCombo->findData(QStringLiteral("mensuelle")));
        mettreAJourDateFin();
        m_seuilSlider->setValue(80);
        onSeuilChanged(80);
        return;
    }

    m_nomEdit->setText(budget.nom());
    m_plafondSpin->setValue(static_cast<int>(budget.plafond()));
    const int periodeIndex = m_periodeCombo->findData(budget.periode());
    m_periodeCombo->setCurrentIndex(periodeIndex >= 0
                                        ? periodeIndex
                                        : m_periodeCombo->findData(QStringLiteral("mensuelle")));

    const QDate debut = budget.dateDebut().isValid() ? budget.dateDebut() : debutDefaut;
    m_dateDebutEdit->setDate(debut);
    // Les anciens budgets pouvaient avoir des dates libres : ne pas les reecrire.
    if (budget.dateFin().isValid() && budget.dateFin() >= debut) {
        m_dateFinEdit->setDate(budget.dateFin());
    } else {
        mettreAJourDateFin();
    }

    const int seuil = qBound(10, budget.seuilAlerte(), 100);
    m_seuilSlider->setValue(seuil);
    onSeuilChanged(seuil);

    for (auto it = m_casesCategories.begin(); it != m_casesCategories.end(); ++it) {
        it.value()->setChecked(budget.categoryIds().contains(it.key()));
    }
}

void BudgetDialog::onDateDebutChanged(const QDate &date)
{
    Q_UNUSED(date);
    mettreAJourDateFin();
    mettreAJourEtatValidation();
}

void BudgetDialog::onPeriodeChanged(int index)
{
    Q_UNUSED(index);
    mettreAJourDateFin();
    mettreAJourEtatValidation();
}

void BudgetDialog::mettreAJourDateFin()
{
    if (!m_dateDebutEdit || !m_dateFinEdit || !m_periodeCombo) {
        return;
    }

    const QDate debut = m_dateDebutEdit->date();
    const QString periode = m_periodeCombo->currentData().toString();
    QDate fin = debut;
    if (periode == QStringLiteral("hebdomadaire")) {
        fin = debut.addDays(6);
    } else if (periode == QStringLiteral("annuelle")) {
        fin = debut.addYears(1).addDays(-1);
    } else {
        fin = debut.addMonths(1).addDays(-1);
    }
    m_dateFinEdit->setDate(fin);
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
    resultat.setPeriode(m_periodeCombo->currentData().toString());

    QList<int> selectedIds;
    for (auto it = m_casesCategories.begin(); it != m_casesCategories.end(); ++it) {
        if (it.value() && it.value()->isChecked()) {
            selectedIds.append(it.key());
        }
    }
    resultat.setCategoryIds(selectedIds);

    return resultat;
}
