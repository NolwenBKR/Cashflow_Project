#include "TransactionRepository.h"
#include "../DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage) {
        *errorMessage = message;
    }
}

const QString SELECT_TRANSACTIONS = R"(
    SELECT id, date, time, nom, description, montant,
           category_id, account_id, type, recurrence_id
    FROM transactions
)";

Transaction transactionVide()
{
    return Transaction(0, QDate(), QTime(), QString(), QString(), 0, 0, 0,
                       Transaction::Type::Depense, 0);
}

Transaction hydrateTransaction(const QSqlQuery &query)
{
    return Transaction(query.value(0).toInt(),
                       QDate::fromString(query.value(1).toString(), "yyyy-MM-dd"),
                       QTime::fromString(query.value(2).toString(), "HH:mm"),
                       query.value(3).toString(),
                       query.value(4).toString(),
                       query.value(5).toLongLong(),
                       query.value(6).toInt(),
                       query.value(7).toInt(),
                       Transaction::typeFromString(query.value(8).toString()),
                       query.value(9).toInt());
}

void bindTransaction(QSqlQuery &query, const Transaction &t)
{
    query.bindValue(":date", t.date().toString("yyyy-MM-dd"));
    query.bindValue(":time", t.time().isValid() ? QVariant(t.time().toString("HH:mm")) : QVariant());
    query.bindValue(":nom", t.nom());
    query.bindValue(":description", t.description().isEmpty() ? QVariant() : QVariant(t.description()));
    query.bindValue(":montant", t.montant());
    query.bindValue(":category_id", t.categoryId());
    query.bindValue(":account_id", t.accountId());
    query.bindValue(":type", Transaction::typeToString(t.type()));
    query.bindValue(":recurrence_id", t.recurrenceId() > 0 ? QVariant(t.recurrenceId()) : QVariant());
}
} // namespace

bool TransactionRepository::create(Transaction &transaction, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(R"(
        INSERT INTO transactions (date, time, nom, description, montant,
                                  category_id, account_id, type, recurrence_id)
        VALUES (:date, :time, :nom, :description, :montant,
                :category_id, :account_id, :type, :recurrence_id);
    )");
    bindTransaction(query, transaction);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    transaction.setId(query.lastInsertId().toInt());
    setError(errorMessage, QString());
    return true;
}

bool TransactionRepository::update(const Transaction &transaction, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(R"(
        UPDATE transactions
        SET date = :date, time = :time, nom = :nom, description = :description,
            montant = :montant, category_id = :category_id, account_id = :account_id,
            type = :type, recurrence_id = :recurrence_id
        WHERE id = :id;
    )");
    bindTransaction(query, transaction);
    query.bindValue(":id", transaction.id());

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() <= 0) {
        setError(errorMessage, "Aucune transaction trouvee avec cet identifiant.");
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

bool TransactionRepository::remove(int id, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("DELETE FROM transactions WHERE id = :id;");
    query.bindValue(":id", id);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() <= 0) {
        setError(errorMessage, "Aucune transaction trouvee avec cet identifiant.");
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

Transaction TransactionRepository::findById(int id, QString *errorMessage) const
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return transactionVide();
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(SELECT_TRANSACTIONS + " WHERE id = :id;");
    query.bindValue(":id", id);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return transactionVide();
    }

    setError(errorMessage, QString());
    if (!query.next()) {
        return transactionVide();
    }

    return hydrateTransaction(query);
}

QList<Transaction> TransactionRepository::findAll(QString *errorMessage) const
{
    QList<Transaction> transactions;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return transactions;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec(SELECT_TRANSACTIONS + " ORDER BY date DESC, time DESC, id DESC;")) {
        setError(errorMessage, query.lastError().text());
        return transactions;
    }

    while (query.next()) {
        transactions.append(hydrateTransaction(query));
    }

    setError(errorMessage, QString());
    return transactions;
}
QList<Transaction> TransactionRepository::findByDateRange(const QDate &debut, const QDate &fin, QString *errorMessage) const
{
    QList<Transaction> transactions;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return transactions;
    }

    // Une date invalide veut dire "pas de limite de ce cote"
    QString sql = SELECT_TRANSACTIONS + " WHERE 1 = 1";
    if (debut.isValid()) {
        sql += " AND date >= :debut";
    }
    if (fin.isValid()) {
        sql += " AND date <= :fin";
    }
    sql += " ORDER BY date ASC, time ASC, id ASC;";

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(sql);
    if (debut.isValid()) {
        query.bindValue(":debut", debut.toString("yyyy-MM-dd"));
    }
    if (fin.isValid()) {
        query.bindValue(":fin", fin.toString("yyyy-MM-dd"));
    }

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return transactions;
    }

    while (query.next()) {
        transactions.append(hydrateTransaction(query));
    }

    setError(errorMessage, QString());
    return transactions;
}
QList<Transaction> TransactionRepository::findByAccountId(int accountId, QString *errorMessage) const
{
    QList<Transaction> transactions;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return transactions;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(SELECT_TRANSACTIONS + " WHERE account_id = :account_id ORDER BY date DESC, time DESC, id DESC;");
    query.bindValue(":account_id", accountId);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return transactions;
    }

    while (query.next()) {
        transactions.append(hydrateTransaction(query));
    }

    setError(errorMessage, QString());
    return transactions;
}
