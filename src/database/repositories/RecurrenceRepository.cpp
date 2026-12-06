#include "RecurrenceRepository.h"
#include "../DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
void setErr(QString *err, const QSqlQuery &q)
{
    if (err) {
        *err = q.lastError().text();
    }
}
} // namespace

Recurrence RecurrenceRepository::fromQuery(const QSqlQuery &q)
{
    const int id = q.value(QStringLiteral("id")).toInt();
    const QString nom = q.value(QStringLiteral("nom")).toString();
    const qint64 montant = q.value(QStringLiteral("montant")).toLongLong();
    const Recurrence::Type type = Recurrence::typeFromString(q.value(QStringLiteral("type")).toString());
    const int accountId = q.value(QStringLiteral("account_id")).toInt();
    const int categoryId = q.value(QStringLiteral("category_id")).toInt();
    const QString frequence = q.value(QStringLiteral("frequence")).toString();
    const int intervalle = qMax(1, q.value(QStringLiteral("intervalle")).toInt());
    const QDate prochaineDate = QDate::fromString(
        q.value(QStringLiteral("prochaine_date")).toString(), Qt::ISODate);
    const QString finStr = q.value(QStringLiteral("date_fin")).toString();
    const QDate dateFin = finStr.isEmpty() ? QDate() : QDate::fromString(finStr, Qt::ISODate);
    const bool active = q.value(QStringLiteral("active")).toInt() != 0;

    const int jourSemaine = prochaineDate.isValid() ? prochaineDate.dayOfWeek() : 1;
    const int jourMois = prochaineDate.isValid() ? prochaineDate.day() : 1;
    const int moisAnnee = prochaineDate.isValid() ? prochaineDate.month() : 1;

    return Recurrence(id, nom, montant, type, accountId, categoryId,
                      frequence, intervalle, jourSemaine, jourMois, moisAnnee,
                      prochaineDate, dateFin, active);
}

bool RecurrenceRepository::create(Recurrence &recurrence, QString *errorMessage)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO recurrences "
        "(nom, montant, type, account_id, category_id, frequence, intervalle, prochaine_date, date_fin, active) "
        "VALUES (:nom, :montant, :type, :account_id, :category_id, :frequence, :intervalle, :prochaine_date, :date_fin, :active);"
    ));
    q.bindValue(QStringLiteral(":nom"), recurrence.nom());
    q.bindValue(QStringLiteral(":montant"), recurrence.montant());
    q.bindValue(QStringLiteral(":type"), Recurrence::typeToString(recurrence.type()));
    q.bindValue(QStringLiteral(":account_id"), recurrence.accountId());
    q.bindValue(QStringLiteral(":category_id"), recurrence.categoryId());
    q.bindValue(QStringLiteral(":frequence"), recurrence.frequence());
    q.bindValue(QStringLiteral(":intervalle"), qMax(1, recurrence.intervalle()));
    q.bindValue(QStringLiteral(":prochaine_date"), recurrence.prochaineDate().toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":date_fin"),
                recurrence.dateFin().isValid() ? QVariant(recurrence.dateFin().toString(Qt::ISODate))
                                               : QVariant(QVariant::String));
    q.bindValue(QStringLiteral(":active"), recurrence.isActive() ? 1 : 0);

    if (!q.exec()) {
        setErr(errorMessage, q);
        return false;
    }

    recurrence.setId(q.lastInsertId().toInt());
    return true;
}

bool RecurrenceRepository::update(const Recurrence &recurrence, QString *errorMessage)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "UPDATE recurrences SET "
        "nom = :nom, montant = :montant, type = :type, account_id = :account_id, "
        "category_id = :category_id, frequence = :frequence, intervalle = :intervalle, "
        "prochaine_date = :prochaine_date, date_fin = :date_fin, active = :active "
        "WHERE id = :id;"
    ));
    q.bindValue(QStringLiteral(":id"), recurrence.id());
    q.bindValue(QStringLiteral(":nom"), recurrence.nom());
    q.bindValue(QStringLiteral(":montant"), recurrence.montant());
    q.bindValue(QStringLiteral(":type"), Recurrence::typeToString(recurrence.type()));
    q.bindValue(QStringLiteral(":account_id"), recurrence.accountId());
    q.bindValue(QStringLiteral(":category_id"), recurrence.categoryId());
    q.bindValue(QStringLiteral(":frequence"), recurrence.frequence());
    q.bindValue(QStringLiteral(":intervalle"), qMax(1, recurrence.intervalle()));
    q.bindValue(QStringLiteral(":prochaine_date"), recurrence.prochaineDate().toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":date_fin"),
                recurrence.dateFin().isValid() ? QVariant(recurrence.dateFin().toString(Qt::ISODate))
                                               : QVariant(QVariant::String));
    q.bindValue(QStringLiteral(":active"), recurrence.isActive() ? 1 : 0);

    if (!q.exec()) {
        setErr(errorMessage, q);
        return false;
    }
    return true;
}

bool RecurrenceRepository::remove(int id, QString *errorMessage)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM recurrences WHERE id = :id;"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        setErr(errorMessage, q);
        return false;
    }
    return true;
}

Recurrence RecurrenceRepository::findById(int id, QString *errorMessage) const
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("SELECT * FROM recurrences WHERE id = :id;"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        setErr(errorMessage, q);
        return Recurrence();
    }
    if (!q.next()) {
        return Recurrence();
    }
    return fromQuery(q);
}

QList<Recurrence> RecurrenceRepository::findAll(QString *errorMessage) const
{
    QList<Recurrence> list;
    QSqlQuery q(DatabaseManager::instance().database());
    if (!q.exec(QStringLiteral("SELECT * FROM recurrences ORDER BY prochaine_date ASC, id ASC;"))) {
        setErr(errorMessage, q);
        return list;
    }
    while (q.next()) {
        list.append(fromQuery(q));
    }
    return list;
}

bool RecurrenceRepository::setActive(int id, bool active, QString *errorMessage)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("UPDATE recurrences SET active = :active WHERE id = :id;"));
    q.bindValue(QStringLiteral(":id"), id);
    q.bindValue(QStringLiteral(":active"), active ? 1 : 0);
    if (!q.exec()) {
        setErr(errorMessage, q);
        return false;
    }
    return true;
}
