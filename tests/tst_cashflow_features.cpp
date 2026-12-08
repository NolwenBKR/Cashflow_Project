#include "../src/core/models/Budget.h"
#include "../src/core/models/Category.h"
#include "../src/core/models/Transaction.h"
#include "../src/database/DatabaseManager.h"
#include "../src/database/repositories/BudgetRepository.h"
#include "../src/database/repositories/TransactionRepository.h"
#include "../src/ui/dialogs/BudgetDialog.h"

#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

class CashflowFeaturesTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void transactionTagsPersistAndUpdateAtomically();
    void budgetDialogCalculatesAllPeriodEnds();
    void budgetSpendIncludesCategoriesWithinItsDateRange();
    void repositoryRespectsOuterTransaction();
    void budgetPreservesExistingCustomDates();
    void cleanupTestCase();

private:
    QTemporaryDir m_temporaryDirectory;
    int m_accountId = 0;
    int m_expenseCategoryId = 0;
};

void CashflowFeaturesTest::initTestCase()
{
    QVERIFY(m_temporaryDirectory.isValid());
    DatabaseManager &database = DatabaseManager::instance();
    QVERIFY2(database.initDatabase(m_temporaryDirectory.filePath(QStringLiteral("cashflow.db"))),
             qPrintable(database.lastError()));

    QSqlQuery query(database.database());
    QVERIFY(query.exec(QStringLiteral(
        "INSERT INTO accounts (nom, type_de_compte, solde_initial) "
        "VALUES ('Test account', 'Espèces', 0);")));
    m_accountId = query.lastInsertId().toInt();

    QVERIFY(query.exec(QStringLiteral(
        "SELECT id FROM categories WHERE type = 'depense' ORDER BY id LIMIT 1;")));
    QVERIFY(query.next());
    m_expenseCategoryId = query.value(0).toInt();

    QVERIFY(query.exec(QStringLiteral(
        "INSERT INTO etiquettes (nom, couleur) VALUES ('courses', '#0F766E');")));
    QVERIFY(query.exec(QStringLiteral(
        "INSERT INTO etiquettes (nom, couleur) VALUES ('urgent', '#DC2626');")));
}

void CashflowFeaturesTest::transactionTagsPersistAndUpdateAtomically()
{
    QSqlQuery query(DatabaseManager::instance().database());
    QVERIFY(query.exec(QStringLiteral("SELECT id FROM etiquettes WHERE nom = 'courses';")));
    QVERIFY(query.next());
    const int coursesId = query.value(0).toInt();
    QVERIFY(query.exec(QStringLiteral("SELECT id FROM etiquettes WHERE nom = 'urgent';")));
    QVERIFY(query.next());
    const int urgentId = query.value(0).toInt();

    Transaction transaction(0, QDate(2026, 11, 21), QTime(10, 0),
                            QStringLiteral("Marché"), QString(), 18500,
                            m_expenseCategoryId, m_accountId, Transaction::Type::Depense);
    transaction.setEtiquetteIds(QList<int>() << coursesId << urgentId);

    TransactionRepository repository;
    QString error;
    QVERIFY2(repository.create(transaction, &error), qPrintable(error));
    QVERIFY(transaction.id() > 0);

    Transaction loaded = repository.findById(transaction.id(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(loaded.etiquetteIds(), (QList<int>() << coursesId << urgentId));

    const QList<Transaction> allTransactions = repository.findAll(&error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(allTransactions.size(), 1);
    QCOMPARE(allTransactions.first().etiquetteIds(), loaded.etiquetteIds());

    Transaction invalidUpdate = loaded;
    invalidUpdate.setNom(QStringLiteral("Should roll back"));
    invalidUpdate.setEtiquetteIds(QList<int>() << 999999);
    QVERIFY(!repository.update(invalidUpdate, &error));
    QVERIFY(!error.isEmpty());

    loaded = repository.findById(transaction.id(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(loaded.nom(), QStringLiteral("Marché"));
    QCOMPARE(loaded.etiquetteIds(), (QList<int>() << coursesId << urgentId));

    loaded.setEtiquetteIds(QList<int>() << urgentId);
    QVERIFY2(repository.update(loaded, &error), qPrintable(error));
    loaded = repository.findById(transaction.id(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(loaded.etiquetteIds(), (QList<int>() << urgentId));
}

void CashflowFeaturesTest::budgetDialogCalculatesAllPeriodEnds()
{
    const QList<Category> categories;
    BudgetDialog dialog(categories);
    QComboBox *period = dialog.findChild<QComboBox *>(QStringLiteral("budgetPeriod"));
    QDateEdit *startDate = dialog.findChild<QDateEdit *>(QStringLiteral("budgetStartDate"));
    QVERIFY(period);
    QVERIFY(startDate);

    startDate->setDate(QDate(2026, 11, 23));
    period->setCurrentIndex(period->findData(QStringLiteral("hebdomadaire")));
    QCOMPARE(dialog.budget().dateFin(), QDate(2026, 11, 29));

    startDate->setDate(QDate(2026, 1, 31));
    period->setCurrentIndex(period->findData(QStringLiteral("mensuelle")));
    QCOMPARE(dialog.budget().dateFin(), QDate(2026, 2, 27));

    startDate->setDate(QDate(2024, 2, 29));
    period->setCurrentIndex(period->findData(QStringLiteral("annuelle")));
    QCOMPARE(dialog.budget().dateFin(), QDate(2025, 2, 27));
}

void CashflowFeaturesTest::budgetSpendIncludesCategoriesWithinItsDateRange()
{
    QSqlQuery query(DatabaseManager::instance().database());
    QVERIFY(query.exec(QStringLiteral(
        "SELECT id FROM categories WHERE type = 'depense' ORDER BY id LIMIT 1 OFFSET 2;")));
    QVERIFY(query.next());
    const int secondCategoryId = query.value(0).toInt();

    TransactionRepository transactions;
    QString error;
    const QList<Transaction> expenses = {
        Transaction(0, QDate(2026, 11, 1), QTime(), QStringLiteral("A"), QString(), 1000,
                    m_expenseCategoryId, m_accountId, Transaction::Type::Depense),
        Transaction(0, QDate(2026, 11, 4), QTime(), QStringLiteral("B"), QString(), 2500,
                    secondCategoryId, m_accountId, Transaction::Type::Depense),
        Transaction(0, QDate(2026, 11, 7), QTime(), QStringLiteral("C"), QString(), 500,
                    m_expenseCategoryId, m_accountId, Transaction::Type::Depense),
        Transaction(0, QDate(2026, 11, 8), QTime(), QStringLiteral("Outside"), QString(), 999,
                    m_expenseCategoryId, m_accountId, Transaction::Type::Depense),
        Transaction(0, QDate(2026, 11, 4), QTime(), QStringLiteral("Income"), QString(), 7000,
                    m_expenseCategoryId, m_accountId, Transaction::Type::Approvisionnement)
    };
    for (Transaction transaction : expenses) {
        QVERIFY2(transactions.create(transaction, &error), qPrintable(error));
    }

    Budget budget(0, QStringLiteral("Weekly"), 10000, QStringLiteral("hebdomadaire"),
                  QDate(2026, 11, 1), QDate(2026, 11, 7), 80,
                  QList<int>() << m_expenseCategoryId << secondCategoryId);
    BudgetRepository budgets;
    QVERIFY2(budgets.create(budget, &error), qPrintable(error));
    QCOMPARE(budgets.montantDepense(budget.id(), &error), qint64(4000));
    QVERIFY2(error.isEmpty(), qPrintable(error));
}

void CashflowFeaturesTest::repositoryRespectsOuterTransaction()
{
    DatabaseManager &db = DatabaseManager::instance();
    TransactionRepository repo;
    QString error;
    const int initialCount = repo.findAll(&error).size();
    QVERIFY2(error.isEmpty(), qPrintable(error));
    Transaction tx(0, QDate(2026, 12, 8), QTime(), QStringLiteral("Outer transaction"),
                   QString(), 100, m_expenseCategoryId, m_accountId, Transaction::Type::Depense);

    QVERIFY2(db.beginTransaction(), qPrintable(db.lastError()));
    const bool created = repo.create(tx, &error);
    const QString createError = error;
    const bool rolledBack = db.rollbackTransaction();
    QVERIFY2(created, qPrintable(createError));
    QVERIFY(rolledBack);
    QCOMPARE(repo.findAll(&error).size(), initialCount);
    QVERIFY2(error.isEmpty(), qPrintable(error));

    QVERIFY2(db.beginTransaction(), qPrintable(db.lastError()));
    tx.setId(0);
    const bool createdAgain = repo.create(tx, &error);
    const QString createAgainError = error;
    if (!createdAgain) db.rollbackTransaction();
    QVERIFY2(createdAgain, qPrintable(createAgainError));

    Transaction invalid = tx;
    invalid.setNom(QStringLiteral("Must not persist"));
    invalid.setEtiquetteIds(QList<int>() << 999999);
    const bool invalidAccepted = repo.update(invalid, &error);
    const QString invalidError = error;
    // Le rollback interne ne doit ni annuler ni valider la transaction externe.
    Transaction loaded = repo.findById(tx.id(), &error);
    const QString readError = error;
    const bool committed = db.commitTransaction();
    if (!committed) db.rollbackTransaction();
    QVERIFY(!invalidAccepted);
    QVERIFY(!invalidError.isEmpty());
    QVERIFY2(readError.isEmpty(), qPrintable(readError));
    QVERIFY(committed);
    QCOMPARE(loaded.nom(), tx.nom());
    QVERIFY(loaded.etiquetteIds().isEmpty());
    QCOMPARE(repo.findAll(&error).size(), initialCount + 1);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QVERIFY2(repo.remove(tx.id(), &error), qPrintable(error));
}

void CashflowFeaturesTest::budgetPreservesExistingCustomDates()
{
    const QList<Category> categories;
    const Budget existing(42, QStringLiteral("Budget existant"), 10000,
                          QStringLiteral("mensuelle"), QDate(2026, 12, 10),
                          QDate(2026, 12, 31), 80, QList<int>() << m_expenseCategoryId);
    BudgetDialog dialog(categories, existing);
    QCOMPARE(dialog.budget().dateDebut(), existing.dateDebut());
    QCOMPARE(dialog.budget().dateFin(), existing.dateFin());
    QDateEdit *endDate = dialog.findChild<QDateEdit *>(QStringLiteral("budgetEndDate"));
    QVERIFY(endDate);
    QVERIFY(endDate->isEnabled());
    endDate->setDate(QDate(2027, 1, 15));
    QCOMPARE(dialog.budget().dateFin(), QDate(2027, 1, 15));
    QComboBox *period = dialog.findChild<QComboBox *>(QStringLiteral("budgetPeriod"));
    QVERIFY(period);
    period->setCurrentIndex(period->findData(QStringLiteral("hebdomadaire")));
    QCOMPARE(dialog.budget().dateFin(), QDate(2026, 12, 16));
}

void CashflowFeaturesTest::cleanupTestCase()
{
    DatabaseManager::instance().database().close();
}

QTEST_MAIN(CashflowFeaturesTest)

#include "tst_cashflow_features.moc"
