#include "CategoryTagDialog.h"

#include <QButtonGroup>
#include <QColor>
#include <QColorDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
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
    setMinimumWidth(420);
    buildUi();
    setMode(initialMode);
    applyColorSelection(m_selectedColor);
}

CategoryTagDialog::CategoryTagDialog(const Category &category, QWidget *parent)
    : CategoryTagDialog(Mode::Category, parent) {
    m_isEditing = true;
    m_id = category.id();
    m_nameEdit->setText(category.nom());
    m_kind = category.type() == QStringLiteral("approvisionnement")
        ? TransactionKind::Income : TransactionKind::Expense;
    m_expenseBtn->setChecked(m_kind == TransactionKind::Expense);
    m_incomeBtn->setChecked(m_kind == TransactionKind::Income);
    m_tabCategoryBtn->hide();
    m_tabTagBtn->hide();
    if (!category.couleur().isEmpty()) {
        applyColorSelection(category.couleur());
    }
    setWindowTitle(QStringLiteral("Modifier la catégorie"));
    m_submitBtn->setText(QStringLiteral("Enregistrer"));
}

CategoryTagDialog::CategoryTagDialog(const Etiquette &etiquette, QWidget *parent)
    : CategoryTagDialog(Mode::Tag, parent) {
    m_isEditing = true;
    m_id = etiquette.id();
    m_nameEdit->setText(etiquette.nom());
    m_tabCategoryBtn->hide();
    m_tabTagBtn->hide();
    setWindowTitle(QStringLiteral("Modifier l'étiquette"));
    m_submitBtn->setText(QStringLiteral("Enregistrer"));
}

void CategoryTagDialog::buildUi() {
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 18, 20, 18);
    rootLayout->setSpacing(14);
    rootLayout->setSizeConstraint(QLayout::SetFixedSize);

    // 1. Les deux boutons Catégorie / Étiquette en tête
    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->setExclusive(true);

    m_tabCategoryBtn = new QPushButton(QStringLiteral("Catégorie"), this);
    m_tabTagBtn = new QPushButton(QStringLiteral("Étiquette"), this);
    m_tabCategoryBtn->setCheckable(true);
    m_tabTagBtn->setCheckable(true);
    m_tabCategoryBtn->setCursor(Qt::PointingHandCursor);
    m_tabTagBtn->setCursor(Qt::PointingHandCursor);

    m_modeGroup->addButton(m_tabCategoryBtn, static_cast<int>(Mode::Category));
    m_modeGroup->addButton(m_tabTagBtn, static_cast<int>(Mode::Tag));

    QHBoxLayout *modeLayout = new QHBoxLayout();
    modeLayout->setContentsMargins(0, 0, 0, 0);
    modeLayout->setSpacing(8);
    modeLayout->addWidget(m_tabCategoryBtn);
    modeLayout->addWidget(m_tabTagBtn);
    modeLayout->addStretch();
    rootLayout->addLayout(modeLayout);

    connect(m_modeGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &CategoryTagDialog::onModeChanged);

    // 2. Champ Nom
    QLabel *nameLabel = new QLabel(QStringLiteral("Nom"), this);
    nameLabel->setStyleSheet(QStringLiteral("font-weight: 400;"));
    rootLayout->addWidget(nameLabel);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("Ex. Santé, Alimentation..."));
    rootLayout->addWidget(m_nameEdit);

    // 3. Bloc spécifique Catégorie (Type + Couleur)
    m_categoryFieldsContainer = new QWidget(this);
    QVBoxLayout *catLayout = new QVBoxLayout(m_categoryFieldsContainer);
    catLayout->setContentsMargins(0, 0, 0, 0);
    catLayout->setSpacing(12);

    QLabel *typeLabel = new QLabel(QStringLiteral("Type"), m_categoryFieldsContainer);
    typeLabel->setStyleSheet(QStringLiteral("font-weight: 400;"));
    catLayout->addWidget(typeLabel);

    m_kindGroup = new QButtonGroup(m_categoryFieldsContainer);
    m_kindGroup->setExclusive(true);

    m_expenseBtn = new QPushButton(QStringLiteral("Dépense"), m_categoryFieldsContainer);
    m_incomeBtn = new QPushButton(QStringLiteral("Revenu"), m_categoryFieldsContainer);
    m_expenseBtn->setCheckable(true);
    m_incomeBtn->setCheckable(true);
    m_expenseBtn->setChecked(true);
    m_expenseBtn->setCursor(Qt::PointingHandCursor);
    m_incomeBtn->setCursor(Qt::PointingHandCursor);

    m_kindGroup->addButton(m_expenseBtn, static_cast<int>(TransactionKind::Expense));
    m_kindGroup->addButton(m_incomeBtn, static_cast<int>(TransactionKind::Income));

    QHBoxLayout *kindLayout = new QHBoxLayout();
    kindLayout->setContentsMargins(0, 0, 0, 0);
    kindLayout->setSpacing(8);
    kindLayout->addWidget(m_expenseBtn);
    kindLayout->addWidget(m_incomeBtn);
    catLayout->addLayout(kindLayout);

    connect(m_kindGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &CategoryTagDialog::onKindChanged);

    QLabel *colorLabel = new QLabel(QStringLiteral("Couleur"), m_categoryFieldsContainer);
    colorLabel->setStyleSheet(QStringLiteral("font-weight: 400;"));
    catLayout->addWidget(colorLabel);

    m_swatchesContainer = new QWidget(m_categoryFieldsContainer);
    QHBoxLayout *swatchLayout = new QHBoxLayout(m_swatchesContainer);
    swatchLayout->setContentsMargins(0, 0, 0, 0);
    swatchLayout->setSpacing(8);

    m_swatchButtons.clear();
    for (const char *hex : kDefaultColors) {
        auto *swatch = new QPushButton(m_swatchesContainer);
        swatch->setFixedSize(32, 32);
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setToolTip(QString::fromLatin1(hex));
        swatch->setProperty("hexColor", QString::fromLatin1(hex));
        connect(swatch, &QPushButton::clicked, this, &CategoryTagDialog::onSwatchClicked);
        swatchLayout->addWidget(swatch);
        m_swatchButtons.append(swatch);
    }
    swatchLayout->addStretch();
    catLayout->addWidget(m_swatchesContainer);

    QPushButton *customColorBtn = new QPushButton(QStringLiteral("Personnaliser..."), m_categoryFieldsContainer);
    customColorBtn->setProperty("variant", QStringLiteral("secondary"));
    customColorBtn->setCursor(Qt::PointingHandCursor);
    connect(customColorBtn, &QPushButton::clicked, this, &CategoryTagDialog::onCustomColorClicked);

    m_customColorPreview = new QLabel(m_categoryFieldsContainer);
    m_customColorPreview->setFixedSize(24, 24);

    m_customColorHexLabel = new QLabel(m_categoryFieldsContainer);
    m_customColorHexLabel->setStyleSheet(QStringLiteral("font-family: monospace; font-weight: 400; color: #374151;"));

    auto *customRowLayout = new QHBoxLayout();
    customRowLayout->setContentsMargins(0, 0, 0, 0);
    customRowLayout->setSpacing(10);
    customRowLayout->addWidget(customColorBtn);
    customRowLayout->addWidget(m_customColorPreview);
    customRowLayout->addWidget(m_customColorHexLabel);
    customRowLayout->addStretch();
    catLayout->addLayout(customRowLayout);

    rootLayout->addWidget(m_categoryFieldsContainer);

    // 4. Actions de validation
    QHBoxLayout *footerLayout = new QHBoxLayout();
    footerLayout->setContentsMargins(0, 6, 0, 0);
    footerLayout->setSpacing(8);
    footerLayout->addStretch();

    auto *cancelBtn = new QPushButton(QStringLiteral("Annuler"), this);
    cancelBtn->setProperty("variant", QStringLiteral("secondary"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    m_submitBtn = new QPushButton(QStringLiteral("Créer"), this);
    m_submitBtn->setProperty("variant", QStringLiteral("primary"));
    m_submitBtn->setDefault(true);
    m_submitBtn->setCursor(Qt::PointingHandCursor);
    connect(m_submitBtn, &QPushButton::clicked, this, &CategoryTagDialog::onAcceptClicked);

    footerLayout->addWidget(cancelBtn);
    footerLayout->addWidget(m_submitBtn);
    rootLayout->addLayout(footerLayout);

    const QString toggleBtnStyle = QStringLiteral(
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

    m_tabCategoryBtn->setStyleSheet(toggleBtnStyle);
    m_tabTagBtn->setStyleSheet(toggleBtnStyle);
    m_expenseBtn->setStyleSheet(toggleBtnStyle);
    m_incomeBtn->setStyleSheet(toggleBtnStyle);
}

void CategoryTagDialog::setMode(Mode mode) {
    m_mode = mode;
    const bool isCategory = (mode == Mode::Category);

    m_tabCategoryBtn->setChecked(isCategory);
    m_tabTagBtn->setChecked(!isCategory);
    m_categoryFieldsContainer->setVisible(isCategory);

    if (isCategory) {
        setWindowTitle(m_isEditing ? QStringLiteral("Modifier la catégorie")
                                   : QStringLiteral("Nouvelle catégorie"));
        m_nameEdit->setPlaceholderText(QStringLiteral("Ex. Santé, Alimentation..."));
    } else {
        setWindowTitle(m_isEditing ? QStringLiteral("Modifier l'étiquette")
                                   : QStringLiteral("Nouvelle étiquette"));
        m_nameEdit->setPlaceholderText(QStringLiteral("Ex. courses, pro, urgent..."));
    }

    updateWindowSizeToContent();
}

void CategoryTagDialog::updateWindowSizeToContent() {
    if (layout()) {
        layout()->invalidate();
        layout()->activate();
    }
    QTimer::singleShot(0, this, [this]() {
        adjustSize();
    });
}

void CategoryTagDialog::onModeChanged(int id) {
    setMode(static_cast<Mode>(id));
}

void CategoryTagDialog::onKindChanged(int id) {
    m_kind = static_cast<TransactionKind>(id);
}

void CategoryTagDialog::onSwatchClicked() {
    auto *btn = qobject_cast<QPushButton *>(sender());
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
    m_selectedColor = hexColor.toUpper();

    for (QPushButton *btn : m_swatchButtons) {
        const QString btnHex = btn->property("hexColor").toString();
        const bool isSelected = (btnHex.compare(m_selectedColor, Qt::CaseInsensitive) == 0);
        btn->setStyleSheet(QStringLiteral(
            "QPushButton {"
            "  background-color: %1;"
            "  border: %2;"
            "  border-radius: 8px;"
            "}"
        ).arg(
            btnHex,
            isSelected ? QStringLiteral("3px solid #111827") : QStringLiteral("2px solid transparent")
        ));
    }

    if (m_customColorPreview) {
        m_customColorPreview->setStyleSheet(QStringLiteral(
            "background-color: %1;"
            "border-radius: 6px;"
        ).arg(m_selectedColor));
    }

    if (m_customColorHexLabel) {
        m_customColorHexLabel->setText(m_selectedColor);
    }
}

void CategoryTagDialog::onAcceptClicked() {
    if (m_nameEdit->text().trimmed().isEmpty()) {
        m_nameEdit->setFocus();
        return;
    }
    if (m_isEditing && m_mode == Mode::Tag && m_nameEdit->text().trimmed().startsWith(QLatin1Char('#'))) {
        QString cleanName = m_nameEdit->text().trimmed();
        cleanName.remove(0, 1);
        m_nameEdit->setText(cleanName.trimmed());
    }
    accept();
}

CategoryTagDialog::Result CategoryTagDialog::resultData() const {
    Result res;
    res.id = m_id;
    res.mode = m_mode;
    QString cleanName = m_nameEdit->text().trimmed();
    if (m_mode == Mode::Tag && cleanName.startsWith(QLatin1Char('#'))) {
        cleanName.remove(0, 1);
        cleanName = cleanName.trimmed();
    }
    res.name = cleanName;
    res.kind = m_kind;
    res.colorHex = m_selectedColor;
    return res;
}
