#include "CategoryTagDialog.h"

#include <QButtonGroup>
#include <QColor>
#include <QColorDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
const char *kDefaultColors[] = {
    "#D97706", "#0F766E", "#1D4ED8", "#7C3AED",
    "#DB2777", "#047857", "#0284C7", "#DC2626"
};
} // namespace

CategoryTagDialog::CategoryTagDialog(Mode initialMode, QWidget *parent)
    : QDialog(parent) {
    setModal(true);
    buildUi();
    setMode(initialMode);
}

void CategoryTagDialog::buildUi() {
    QVBoxLayout *rootLayout = new QVBoxLayout(this);

    m_titleLabel = new QLabel(this);
    QPushButton *closeBtn = new QPushButton(QStringLiteral("✕"), this);
    closeBtn->setFlat(true);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(closeBtn);
    rootLayout->addLayout(headerLayout);

    // Sélecteur Catégorie / Étiquette
    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->setExclusive(true);
    m_tabCategoryBtn = new QPushButton(QStringLiteral("Catégorie"), this);
    m_tabTagBtn = new QPushButton(QStringLiteral("Étiquette"), this);
    m_tabCategoryBtn->setCheckable(true);
    m_tabTagBtn->setCheckable(true);
    m_modeGroup->addButton(m_tabCategoryBtn, static_cast<int>(Mode::Category));
    m_modeGroup->addButton(m_tabTagBtn, static_cast<int>(Mode::Tag));

    QHBoxLayout *modeLayout = new QHBoxLayout();
    modeLayout->addWidget(m_tabCategoryBtn);
    modeLayout->addWidget(m_tabTagBtn);
    modeLayout->addStretch();
    rootLayout->addLayout(modeLayout);

    connect(m_modeGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &CategoryTagDialog::onModeChanged);

    // Champ Nom
    rootLayout->addWidget(new QLabel(QStringLiteral("Nom"), this));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("Ex. Santé, #courses..."));
    rootLayout->addWidget(m_nameEdit);

    // Bloc spécifique Catégorie (Type + Couleur)
    m_categoryFieldsContainer = new QWidget(this);
    QVBoxLayout *catLayout = new QVBoxLayout(m_categoryFieldsContainer);
    catLayout->setContentsMargins(0, 0, 0, 0);

    catLayout->addWidget(new QLabel(QStringLiteral("Type"), this));
    m_kindGroup = new QButtonGroup(this);
    m_kindGroup->setExclusive(true);
    m_expenseBtn = new QPushButton(QStringLiteral("Dépense"), this);
    m_incomeBtn = new QPushButton(QStringLiteral("Revenu"), this);
    m_expenseBtn->setCheckable(true);
    m_incomeBtn->setCheckable(true);
    m_expenseBtn->setChecked(true);
    m_kindGroup->addButton(m_expenseBtn, static_cast<int>(TransactionKind::Expense));
    m_kindGroup->addButton(m_incomeBtn, static_cast<int>(TransactionKind::Income));

    QHBoxLayout *kindLayout = new QHBoxLayout();
    kindLayout->addWidget(m_expenseBtn);
    kindLayout->addWidget(m_incomeBtn);
    catLayout->addLayout(kindLayout);

    connect(m_kindGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &CategoryTagDialog::onKindChanged);

    catLayout->addWidget(new QLabel(QStringLiteral("Couleur"), this));
    m_swatchesContainer = new QWidget(this);
    QHBoxLayout *swatchLayout = new QHBoxLayout(m_swatchesContainer);
    swatchLayout->setContentsMargins(0, 0, 0, 0);

    for (const char *hex : kDefaultColors) {
        QPushButton *swatch = new QPushButton(this);
        swatch->setFixedSize(32, 32);
        swatch->setProperty("hexColor", QString::fromLatin1(hex));
        swatch->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 8px;").arg(hex));
        connect(swatch, &QPushButton::clicked, this, &CategoryTagDialog::onSwatchClicked);
        swatchLayout->addWidget(swatch);
    }
    catLayout->addWidget(m_swatchesContainer);

    QPushButton *customColorBtn = new QPushButton(QStringLiteral("Personnaliser..."), this);
    customColorBtn->setProperty("variant", QStringLiteral("secondary"));
    connect(customColorBtn, &QPushButton::clicked, this, &CategoryTagDialog::onCustomColorClicked);
    catLayout->addWidget(customColorBtn, 0, Qt::AlignLeft);

    rootLayout->addWidget(m_categoryFieldsContainer);
}

void CategoryTagDialog::setMode(Mode mode) {
    m_mode = mode;
    const bool isCategory = (mode == Mode::Category);
    m_tabCategoryBtn->setChecked(isCategory);
    m_tabTagBtn->setChecked(!isCategory);
    m_categoryFieldsContainer->setVisible(isCategory);
    m_titleLabel->setText(isCategory
        ? QStringLiteral("Nouvelle catégorie")
        : QStringLiteral("Nouvelle étiquette"));
}

void CategoryTagDialog::onModeChanged(int id) {
    setMode(static_cast<Mode>(id));
}

void CategoryTagDialog::onKindChanged(int id) {
    m_kind = static_cast<TransactionKind>(id);
}

void CategoryTagDialog::onSwatchClicked() {
    QPushButton *btn = qobject_cast<QPushButton *>(sender());
    if (!btn) {
        return;
    }
    applyColorSelection(btn->property("hexColor").toString());
}

void CategoryTagDialog::onCustomColorClicked() {
    const QColor chosen = QColorDialog::getColor(QColor(m_selectedColor), this,
        QStringLiteral("Choisir une couleur"));
    if (chosen.isValid()) {
        applyColorSelection(chosen.name(QColor::HexRgb).toUpper());
    }
}

void CategoryTagDialog::applyColorSelection(const QString &hexColor) {
    m_selectedColor = hexColor;
}

CategoryTagDialog::Result CategoryTagDialog::resultData() const {
    Result res;
    res.mode = m_mode;
    res.name = m_nameEdit->text().trimmed();
    res.kind = m_kind;
    res.colorHex = m_selectedColor;
    return res;
}
