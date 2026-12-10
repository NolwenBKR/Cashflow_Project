#include "TransactionRepository.h"
#include "../DatabaseManager.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QSet>
#include <QHash>
#include <QVariant>
#include <QObject>

namespace {
void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage) {
        *errorMessage = message;
    }
}

bool validerTransaction(const Transaction &t, QString *erreur)
{
    if (!t.date().isValid() || t.nom().trimmed().isEmpty() || t.montant()<=0 ||
        t.accountId()<=0 || t.categoryId()<=0) {
        setError(erreur,QObject::tr("Transaction invalide : vérifiez le libellé, la date, le montant, le compte et la catégorie."));
        return false;
    }
    return true;
}

// Un SAVEPOINT fonctionne seul ou dans une transaction externe (import, recurrence).
// Sa liberation ne valide jamais la transaction externe.
class TransactionSavepoint
{
public:
    explicit TransactionSavepoint(const QSqlDatabase &database) : m_database(database) {}
    TransactionSavepoint(const TransactionSavepoint &) = delete;
    TransactionSavepoint &operator=(const TransactionSavepoint &) = delete;

    bool begin(QString *errorMessage)
    {
        QSqlQuery query(m_database);
        if (!query.exec(QStringLiteral("SAVEPOINT cashflow_transaction_repository"))) {
            setError(errorMessage, query.lastError().text());
            return false;
        }
        m_active = true;
        return true;
    }

    bool release(QString *errorMessage)
    {
        QSqlQuery query(m_database);
        if (!query.exec(QStringLiteral("RELEASE SAVEPOINT cashflow_transaction_repository"))) {
            setError(errorMessage, query.lastError().text());
            return false;
        }
        m_active = false;
        return true;
    }

    ~TransactionSavepoint()
    {
        if (!m_active) return;
        QSqlQuery query(m_database);
        // Ne pas liberer si le rollback echoue : ne jamais valider des donnees partielles.
        if (!query.exec(QStringLiteral("ROLLBACK TO SAVEPOINT cashflow_transaction_repository"))) {
            qWarning() << "Rollback savepoint:" << query.lastError().text();
            return;
        }
        if (!query.exec(QStringLiteral("RELEASE SAVEPOINT cashflow_transaction_repository"))) {
            qWarning() << "Release savepoint:" << query.lastError().text();
        }
    }

private:
    QSqlDatabase m_database;
    bool m_active = false;
};

Transaction hydrateTransaction(const QSqlQuery &query)
{
    const QDate date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
    const QString timeStr = query.value(2).toString();
    const QTime time = timeStr.isEmpty() ? QTime() : QTime::fromString(timeStr, "HH:mm");
    const qint64 montant = qMax<qint64>(0, query.value(5).toLongLong());
    const Transaction::Type type = Transaction::typeFromString(query.value(8).toString());

    return Transaction(query.value(0).toInt(),
                       date,
                       time,
                       query.value(3).toString(),
                       query.value(4).toString(),
                       montant,
                       query.value(6).toInt(),
                       query.value(7).toInt(),
                       type,
                       query.value(9).toInt());
}
} // namespace

bool TransactionRepository::synchroniserEtiquettes(int transactionId,
                                                    const QList<int> &etiquetteIds,
                                                    QString *errorMessage)
{
    QSqlDatabase database = DatabaseManager::instance().database();
    QSqlQuery suppression(database);
    suppression.prepare("DELETE FROM transaction_etiquettes WHERE transaction_id = :transaction_id;");
    suppression.bindValue(":transaction_id", transactionId);
    if (!suppression.exec()) {
        setError(errorMessage, suppression.lastError().text());
        return false;
    }

    QSqlQuery insertion(database);
    insertion.prepare("INSERT INTO transaction_etiquettes (transaction_id, etiquette_id) "
                      "VALUES (:transaction_id, :etiquette_id);");
    QSet<int> ids;
    for (int etiquetteId : etiquetteIds) {
        if (etiquetteId <= 0 || ids.contains(etiquetteId)) {
            continue;
        }
        ids.insert(etiquetteId);
        insertion.bindValue(":transaction_id", transactionId);
        insertion.bindValue(":etiquette_id", etiquetteId);
        if (!insertion.exec()) {
            setError(errorMessage, insertion.lastError().text());
            return false;
        }
    }

    return true;
}

bool TransactionRepository::chargerEtiquettes(QList<Transaction> &transactions,
                                               QString *errorMessage) const
{
    if (transactions.isEmpty()) return true;
    QSet<int> idsTransactions;
    for (const Transaction &t : transactions) idsTransactions.insert(t.id());
    QHash<int,QList<int>> etiquettes;
    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec("SELECT transaction_id, etiquette_id FROM transaction_etiquettes ORDER BY transaction_id, etiquette_id;")) {
        setError(errorMessage,query.lastError().text()); return false;
    }
    while (query.next()) {
        const int id=query.value(0).toInt();
        if (idsTransactions.contains(id)) etiquettes[id].append(query.value(1).toInt());
    }
    for (Transaction &t : transactions) t.setEtiquetteIds(etiquettes.value(t.id()));
    return true;
}

bool TransactionRepository::create(Transaction &transaction, QString *errorMessage)
{
    DatabaseManager &db = DatabaseManager::instance();
    if (!db.isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }
    if (!validerTransaction(transaction,errorMessage)) return false;
    TransactionSavepoint savepoint(db.database());
    if (!savepoint.begin(errorMessage)) {
        return false;
    }

    QSqlQuery query(db.database());
    if (!query.prepare(R"(
        INSERT INTO transactions (date, time, nom, description, montant, category_id, account_id, type, recurrence_id)
        VALUES (:date, :time, :nom, :description, :montant, :category_id, :account_id, :type, :recurrence_id);
    )")) {
        setError(errorMessage, query.lastError().text());
        return false;
    }
    query.bindValue(":date", transaction.date().toString(Qt::ISODate));
    query.bindValue(":time", transaction.time().isValid() ? QVariant(transaction.time().toString("HH:mm")) : QVariant());
    query.bindValue(":nom", transaction.nom());
    query.bindValue(":description", transaction.description().isEmpty() ? QVariant() : QVariant(transaction.description()));
    query.bindValue(":montant", transaction.montant());
    query.bindValue(":category_id", transaction.categoryId());
    query.bindValue(":account_id", transaction.accountId());
    query.bindValue(":type", Transaction::typeToString(transaction.type()));
    query.bindValue(":recurrence_id", transaction.recurrenceId() > 0 ? QVariant(transaction.recurrenceId()) : QVariant());

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    const int transactionId = query.lastInsertId().toInt();
    if (!synchroniserEtiquettes(transactionId, transaction.etiquetteIds(), errorMessage)) {
        return false;
    }
    query.finish();
    if (!savepoint.release(errorMessage)) {
        return false;
    }

    transaction.setId(transactionId);
    setError(errorMessage, QString());
    return true;
}

bool TransactionRepository::update(const Transaction &transaction, QString *errorMessage)
{
    DatabaseManager &db = DatabaseManager::instance();
    if (!db.isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }
    if (!validerTransaction(transaction,errorMessage)) return false;
    TransactionSavepoint savepoint(db.database());
    if (!savepoint.begin(errorMessage)) {
        return false;
    }

    QSqlQuery query(db.database());
    if (!query.prepare(R"(
        UPDATE transactions
        SET date = :date,
            time = :time,
            nom = :nom,
            description = :description,
            montant = :montant,
            category_id = :category_id,
            account_id = :account_id,
            type = :type,
            recurrence_id = :recurrence_id
        WHERE id = :id;
    )")) {
        setError(errorMessage, query.lastError().text());
        return false;
    }
    query.bindValue(":id", transaction.id());
    query.bindValue(":date", transaction.date().toString(Qt::ISODate));
    query.bindValue(":time", transaction.time().isValid() ? QVariant(transaction.time().toString("HH:mm")) : QVariant());
    query.bindValue(":nom", transaction.nom());
    query.bindValue(":description", transaction.description().isEmpty() ? QVariant() : QVariant(transaction.description()));
    query.bindValue(":montant", transaction.montant());
    query.bindValue(":category_id", transaction.categoryId());
    query.bindValue(":account_id", transaction.accountId());
    query.bindValue(":type", Transaction::typeToString(transaction.type()));
    query.bindValue(":recurrence_id", transaction.recurrenceId() > 0 ? QVariant(transaction.recurrenceId()) : QVariant());

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() <= 0) {
        setError(errorMessage, "Aucune transaction trouvee avec cet identifiant.");
        return false;
    }

    if (!synchroniserEtiquettes(transaction.id(), transaction.etiquetteIds(), errorMessage)) {
        return false;
    }
    query.finish();
    if (!savepoint.release(errorMessage)) {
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
        return Transaction::null();
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(R"(
        SELECT id, date, time, nom, description, montant, category_id, account_id, type, recurrence_id
        FROM transactions
        WHERE id = :id;
    )");
    query.bindValue(":id", id);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return Transaction::null();
    }

    setError(errorMessage, QString());
    if (!query.next()) {
        return Transaction::null();
    }

    QList<Transaction> transactions = { hydrateTransaction(query) };
    if (!chargerEtiquettes(transactions, errorMessage)) {
        return Transaction::null();
    }
    setError(errorMessage, QString());
    return transactions.first();
}

QList<Transaction> TransactionRepository::findAll(QString *errorMessage) const
{
    QList<Transaction> items;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return items;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec(R"(
        SELECT id, date, time, nom, description, montant, category_id, account_id, type,recurrence_id
        FROM transactions
        ORDER BY date DESC, id DESC;
    )")) {
        setError(errorMessage, query.lastError().text());
        return items;
    }

    while (query.next()) {
        items.append(hydrateTransaction(query));
    }

    if (!chargerEtiquettes(items, errorMessage)) {
        return QList<Transaction>();
    }
    setError(errorMessage, QString());
    return items;
}

QList<Transaction> TransactionRepository::findByAccountId(int accountId, QString *errorMessage) const
{
    QList<Transaction> items;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return items;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(R"(
        SELECT id, date, time, nom, description, montant, category_id, account_id, type, recurrence_id
        FROM transactions
        WHERE account_id = :account_id
        ORDER BY date DESC, id DESC;
    )");
    query.bindValue(":account_id", accountId);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return items;
    }

    while (query.next()) {
        items.append(hydrateTransaction(query));
    }

    if (!chargerEtiquettes(items, errorMessage)) {
        return QList<Transaction>();
    }
    setError(errorMessage, QString());
    return items;
}

QList<Transaction> TransactionRepository::findByCategoryId(int categoryId, QString *errorMessage) const
{
    QList<Transaction> items;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return items;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(R"(
        SELECT id, date, time, nom, description, montant, category_id, account_id, type,recurrence_id
        FROM transactions
        WHERE category_id = :category_id
        ORDER BY date DESC, id DESC;
    )");
    query.bindValue(":category_id", categoryId);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return items;
    }

    while (query.next()) {
        items.append(hydrateTransaction(query));
    }

    if (!chargerEtiquettes(items, errorMessage)) {
        return QList<Transaction>();
    }
    setError(errorMessage, QString());
    return items;
}

QList<Transaction> TransactionRepository::findByDateRange(const QDate &startDate,
                                                             const QDate &endDate,
                                                             QString *errorMessage) const
{
    QList<Transaction> items;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return items;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(R"(
        SELECT id, date, time, nom, description, montant, category_id, account_id, type, recurrence_id
        FROM transactions
        WHERE date BETWEEN :start_date AND :end_date
        ORDER BY date DESC, id DESC;
    )");
    query.bindValue(":start_date", startDate.toString(Qt::ISODate));
    query.bindValue(":end_date", endDate.toString(Qt::ISODate));

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return items;
    }

    while (query.next()) {
        items.append(hydrateTransaction(query));
    }

    if (!chargerEtiquettes(items, errorMessage)) {
        return QList<Transaction>();
    }
    setError(errorMessage, QString());
    return items;
}
