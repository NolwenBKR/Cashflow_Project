#include "TransactionDialog.h"

#include "../../core/services/DataNotifier.h"
#include "../../database/repositories/AccountRepository.h"
#include "../../database/repositories/CategoryRepository.h"
#include "../../database/repositories/TransactionRepository.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

TransactionDialog::TransactionDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Nouvelle transaction");
    setModal(true);
    setMinimumWidth(380);

    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem("Dépense", Transaction::typeToString(Transaction::Type::Depense));
    m_typeCombo->addItem("Revenu", Transaction::typeToString(Transaction::Type::Approvisionnement));

    m_nomEdit = new QLineEdit(this);
    m_nomEdit->setPlaceholderText("Ex. Courses, Salaire...");

    m_montantSpin = new QSpinBox(this);
    m_montantSpin->setRange(1, 2000000000);
    m_montantSpin->setSuffix(" FCFA");
    m_montantSpin->setGroupSeparatorShown(true);

    m_dateEdit = new QDateEdit(QDate::currentDate(), this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat("dd/MM/yyyy");

    m_compteCombo = new QComboBox(this);
    m_categorieCombo = new QComboBox(this);

    m_descriptionEdit = new QPlainTextEdit(this);
    m_descriptionEdit->setFixedHeight(70);

    auto *formulaire = new QFormLayout;
    formulaire->addRow("Type", m_typeCombo);
    formulaire->addRow("Nom", m_nomEdit);
    formulaire->addRow("Montant", m_montantSpin);
    formulaire->addRow("Date", m_dateEdit);
    formulaire->addRow("Compte", m_compteCombo);
    formulaire->addRow("Catégorie", m_categorieCombo);
    formulaire->addRow("Description", m_descriptionEdit);

    auto *boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    boutons->button(QDialogButtonBox::Ok)->setText("Enregistrer");
    boutons->button(QDialogButtonBox::Cancel)->setText("Annuler");

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(formulaire);
    layout->addWidget(boutons);

    connect(boutons, &QDialogButtonBox::accepted, this, &TransactionDialog::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &TransactionDialog::reject);
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TransactionDialog::chargerCategories);

    chargerComptes();
    chargerCategories();
}

QString TransactionDialog::typeCourant() const
{
    return m_typeCombo->currentData().toString();
}

void TransactionDialog::chargerComptes()
{
    QString erreur;
    const QList<Compte> comptes = AccountRepository().findAll(&erreur);

    m_compteCombo->clear();
    for (const Compte &compte : comptes) {
        m_compteCombo->addItem(compte.nom(), compte.id());
    }
}

void TransactionDialog::chargerCategories()
{
    const int selection = m_categorieCombo->currentData().toInt();

    QString erreur;
    const QList<Category> categories = CategoryRepository().findByType(typeCourant(), &erreur);

    m_categorieCombo->clear();
    for (const Category &categorie : categories) {
        m_categorieCombo->addItem(categorie.nom(), categorie.id());
    }

    const int index = m_categorieCombo->findData(selection);
    if (index >= 0) {
        m_categorieCombo->setCurrentIndex(index);
    }
}

void TransactionDialog::setTransaction(const Transaction &transaction)
{
    m_modeModification = true;
    m_id = transaction.id();
    m_time = transaction.time();
    m_recurrenceId = transaction.recurrenceId();
    setWindowTitle("Modifier la transaction");

    const int indexType = m_typeCombo->findData(Transaction::typeToString(transaction.type()));
    if (indexType >= 0) {
        m_typeCombo->setCurrentIndex(indexType);
    }
    chargerCategories();

    m_nomEdit->setText(transaction.nom());
    m_montantSpin->setValue(int(qMin<qint64>(transaction.montant(), 2000000000)));
    m_dateEdit->setDate(transaction.date());
    m_descriptionEdit->setPlainText(transaction.description());

    const int indexCompte = m_compteCombo->findData(transaction.accountId());
    if (indexCompte >= 0) {
        m_compteCombo->setCurrentIndex(indexCompte);
    }

    const int indexCategorie = m_categorieCombo->findData(transaction.categoryId());
    if (indexCategorie >= 0) {
        m_categorieCombo->setCurrentIndex(indexCategorie);
    }
}

void TransactionDialog::accept()
{
    const QString nom = m_nomEdit->text().trimmed();
    if (nom.isEmpty()) {
        QMessageBox::warning(this, "Transaction", "Le nom est obligatoire.");
        m_nomEdit->setFocus();
        return;
    }
    if (m_compteCombo->currentIndex() < 0) {
        QMessageBox::warning(this, "Transaction", "Créez d'abord un compte.");
        return;
    }
    if (m_categorieCombo->currentIndex() < 0) {
        QMessageBox::warning(this, "Transaction", "Choisissez une catégorie.");
        return;
    }

    bool typeValide = false;
    const Transaction::Type type = Transaction::typeFromString(typeCourant(), &typeValide);
    if (!typeValide) {
        QMessageBox::warning(this, "Transaction", "Type de transaction invalide.");
        return;
    }

    Transaction transaction(m_id,
                            m_dateEdit->date(),
                            m_modeModification ? m_time : QTime::currentTime(),
                            nom,
                            m_descriptionEdit->toPlainText().trimmed(),
                            m_montantSpin->value(),
                            m_categorieCombo->currentData().toInt(),
                            m_compteCombo->currentData().toInt(),
                            type,
                            m_recurrenceId);

    QString erreur;
    TransactionRepository repository;
    const bool reussi = m_modeModification ? repository.update(transaction, &erreur)
                                           : repository.create(transaction, &erreur);
    if (!reussi) {
        QMessageBox::critical(this, "Transaction", erreur);
        return;
    }

    DataNotifier::instance().notifier();
    QDialog::accept();
}
