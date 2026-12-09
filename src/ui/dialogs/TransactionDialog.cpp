#include "TransactionDialog.h"

#include "../components/TagBadge.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QtMath>

TransactionDialog::TransactionDialog(const QList<Compte> &comptes,
                                     const QList<Category> &categories,
                                     const QList<Etiquette> &etiquettes,
                                     const Transaction &transaction,
                                     QWidget *parent)
    : QDialog(parent), m_initiale(transaction), m_categories(categories)
{
    const bool edition = transaction.id() > 0;
    setWindowTitle(edition ? tr("Modifier la transaction") : tr("Nouvelle transaction"));
    setModal(true);
    setMinimumWidth(460);

    m_nom = new QLineEdit(this);
    m_nom->setPlaceholderText(tr("Ex. Courses, Approvisionnement caisse..."));

    m_description = new QPlainTextEdit(this);
    m_description->setFixedHeight(68);
    m_description->setPlaceholderText(tr("Détails optionnels..."));

    m_montant = new QDoubleSpinBox(this);
    m_montant->setRange(0.0, 2000000000.0);
    m_montant->setDecimals(TransactionFormat::Diviseur == 1 ? 0 : 2);
    m_montant->setSuffix(QStringLiteral(" FCFA"));
    m_montant->setGroupSeparatorShown(true);

    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_type = new QComboBox(this);
    m_type->addItem(tr("Dépense"), static_cast<int>(Transaction::Type::Depense));
    m_type->addItem(tr("Approvisionnement"), static_cast<int>(Transaction::Type::Approvisionnement));

    m_compte = new QComboBox(this);
    for (const Compte &c : comptes) {
        m_compte->addItem(c.nom(), c.id());
    }

    m_categorie = new QComboBox(this);
    m_etiquettes = new QListWidget(this);
    m_etiquettes->setSelectionMode(QAbstractItemView::NoSelection);
    m_etiquettes->setMaximumHeight(110);
    for (const Etiquette &etiquette : etiquettes) {
        auto *item = new QListWidgetItem(m_etiquettes);
        item->setFlags(Qt::NoItemFlags);
        auto *row = new QWidget(m_etiquettes);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(4, 2, 4, 2);

        auto *checkBox = new QCheckBox(row);
        checkBox->setAccessibleName(etiquette.nom());
        checkBox->setChecked(transaction.etiquetteIds().contains(etiquette.id()));
        rowLayout->addWidget(checkBox);
        rowLayout->addWidget(new TagBadge(etiquette.nom(), etiquette.couleur(), row));
        rowLayout->addStretch();

        item->setSizeHint(QSize(0, 34));
        m_etiquettes->setItemWidget(item, row);
        m_etiquetteCases.append(checkBox);
        m_etiquetteIds.append(etiquette.id());
    }
    if (etiquettes.isEmpty()) {
        auto *item = new QListWidgetItem(tr("Aucune étiquette disponible"), m_etiquettes);
        item->setFlags(Qt::NoItemFlags);
    }

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->addRow(tr("Type"), m_type);
    form->addRow(tr("Libellé"), m_nom);
    form->addRow(tr("Montant"), m_montant);
    form->addRow(tr("Date"), m_date);
    form->addRow(tr("Compte"), m_compte);
    form->addRow(tr("Catégorie"), m_categorie);
    form->addRow(tr("Étiquettes"), m_etiquettes);
    form->addRow(tr("Description"), m_description);

    auto *boutons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    boutons->button(QDialogButtonBox::Save)->setText(edition ? tr("Enregistrer") : tr("Créer la transaction"));
    boutons->button(QDialogButtonBox::Save)->setProperty("variant", QStringLiteral("primary"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);
    auto *titre = new QLabel(edition ? tr("Modifier une opération") : tr("Nouvelle opération"), this);
    titre->setProperty("role", QStringLiteral("page-title"));
    auto *aide = new QLabel(tr("Renseignez le montant en FCFA, le compte et la catégorie."), this);
    aide->setProperty("role", QStringLiteral("muted"));
    aide->setWordWrap(true);
    layout->addWidget(titre);
    layout->addWidget(aide);
    layout->addLayout(form);
    layout->addWidget(boutons);

    connect(m_type, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TransactionDialog::remplirCategories);
    connect(boutons, &QDialogButtonBox::accepted, this, &TransactionDialog::valider);
    connect(boutons, &QDialogButtonBox::rejected, this, &TransactionDialog::reject);

    const int typeIndex = m_type->findData(static_cast<int>(transaction.type()));
    if (typeIndex >= 0) {
        m_type->setCurrentIndex(typeIndex);
    }

    if (edition) {
        m_nom->setText(transaction.nom());
        m_description->setPlainText(transaction.description());
        m_montant->setValue(double(transaction.montant()) / TransactionFormat::Diviseur);
        m_date->setDate(transaction.date());
        m_compte->setCurrentIndex(qMax(0, m_compte->findData(transaction.accountId())));
    } else if (transaction.accountId() > 0) {
        const int accountIndex = m_compte->findData(transaction.accountId());
        if (accountIndex >= 0) {
            m_compte->setCurrentIndex(accountIndex);
        }
    }

    remplirCategories();

    if (transaction.categoryId() > 0) {
        const int categoryIndex = m_categorie->findData(transaction.categoryId());
        if (edition) {
            m_categorie->setCurrentIndex(qMax(0, categoryIndex));
        } else if (categoryIndex >= 0) {
            m_categorie->setCurrentIndex(categoryIndex);
        }
    }
}

void TransactionDialog::remplirCategories()
{
    const int categoriePrecedente = m_categorie->currentData().toInt();
    const bool depense = m_type->currentData().toInt()
                         == static_cast<int>(Transaction::Type::Depense);
    const QString type = depense ? QStringLiteral("depense")
                                 : QStringLiteral("approvisionnement");

    m_categorie->clear();
    for (const Category &c : m_categories) {
        if (c.type() == type) {
            m_categorie->addItem(c.nom(), c.id());
        }
    }

    const int index = m_categorie->findData(categoriePrecedente);
    if (index >= 0) {
        m_categorie->setCurrentIndex(index);
    }
}

void TransactionDialog::valider()
{
    if (m_nom->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, tr("Champ manquant"), tr("Le libellé est obligatoire."));
        m_nom->setFocus();
        return;
    }
    if (m_montant->value() <= 0.0) {
        QMessageBox::warning(this, tr("Montant invalide"), tr("Le montant doit être supérieur à 0."));
        m_montant->setFocus();
        return;
    }
    if (m_compte->currentIndex() < 0) {
        QMessageBox::warning(this, tr("Champ manquant"), tr("Créez d'abord un compte."));
        return;
    }
    if (m_categorie->currentIndex() < 0) {
        QMessageBox::warning(this, tr("Champ manquant"),
                             tr("Aucune catégorie de ce type : créez-en une d'abord."));
        return;
    }
    accept();
}

Transaction TransactionDialog::transaction() const
{
    Transaction t = m_initiale; // conserve l'id et la recurrence
    t.setNom(m_nom->text().trimmed());
    t.setDescription(m_description->toPlainText().trimmed());
    t.setMontant(qRound64(m_montant->value() * TransactionFormat::Diviseur));
    t.setDate(m_date->date());
    if (!m_initiale.time().isValid()) {
        t.setTime(QTime::currentTime());
    }
    t.setType(static_cast<Transaction::Type>(m_type->currentData().toInt()));
    t.setAccountId(m_compte->currentData().toInt());
    t.setCategoryId(m_categorie->currentData().toInt());
    QList<int> etiquetteIds;
    for (int i = 0; i < m_etiquetteCases.size(); ++i) {
        if (m_etiquetteCases.at(i)->isChecked()) {
            etiquetteIds.append(m_etiquetteIds.at(i));
        }
    }
    t.setEtiquetteIds(etiquetteIds);
    return t;
}
