#include "RecurrenceRepository.h"
#include "../DatabaseManager.h"
#include "TransactionRepository.h"
#include <QTime>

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

    const int jourSemaine = qBound(1, q.value(QStringLiteral("jour_semaine")).toInt(), 7);
    const int jourMois = qBound(1, q.value(QStringLiteral("jour_mois")).toInt(), 31);
    const int moisAnnee = qBound(1, q.value(QStringLiteral("mois_annee")).toInt(), 12);

    return Recurrence(id, nom, montant, type, accountId, categoryId,
                      frequence, intervalle, jourSemaine, jourMois, moisAnnee,
                      prochaineDate, dateFin, active);
}

bool RecurrenceRepository::create(Recurrence &recurrence, QString *errorMessage)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO recurrences "
        "(nom, montant, type, account_id, category_id, frequence, intervalle, prochaine_date, date_fin, active, jour_semaine, jour_mois, mois_annee) "
        "VALUES (:nom, :montant, :type, :account_id, :category_id, :frequence, :intervalle, :prochaine_date, :date_fin, :active, :jour_semaine, :jour_mois, :mois_annee);"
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
    q.bindValue(QStringLiteral(":jour_semaine"), recurrence.jourSemaine());
    q.bindValue(QStringLiteral(":jour_mois"), recurrence.jourMois());
    q.bindValue(QStringLiteral(":mois_annee"), recurrence.moisAnnee());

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
        "prochaine_date = :prochaine_date, date_fin = :date_fin, active = :active, jour_semaine = :jour_semaine, jour_mois = :jour_mois, mois_annee = :mois_annee "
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
    q.bindValue(QStringLiteral(":jour_semaine"), recurrence.jourSemaine());
    q.bindValue(QStringLiteral(":jour_mois"), recurrence.jourMois());
    q.bindValue(QStringLiteral(":mois_annee"), recurrence.moisAnnee());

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

bool RecurrenceRepository::genererEcheances(const QDate &limite, int *nombre, QString *errorMessage, int recurrenceId)
{
    if (nombre) *nombre=0;
    if (errorMessage) errorMessage->clear();
    DatabaseManager &base=DatabaseManager::instance();
    QString erreur;
    if (!limite.isValid()) { if (errorMessage) *errorMessage=QStringLiteral("Date limite invalide."); return false; }
    if (!base.beginTransaction()) { if (errorMessage) *errorMessage=base.lastError(); return false; }
    auto annuler=[&]() { base.rollbackTransaction(); if (errorMessage) *errorMessage=erreur; return false; };
    QList<Recurrence> items=findAll(&erreur);
    if (!erreur.isEmpty()) return annuler();
    TransactionRepository transactions;
    int total=0, passages=0;
    for (Recurrence &r : items) {
        if (!r.isActive() || (recurrenceId>0 && r.id()!=recurrenceId)) continue;
        if (!r.prochaineDate().isValid() || r.montant()<=0) {
            erreur=QStringLiteral("Récurrence invalide : %1").arg(r.nom()); return annuler();
        }
        bool modifie=false;
        while (r.isActive() && r.prochaineDate()<=limite) {
            const QDate date=r.prochaineDate();
            if (r.dateFin().isValid() && date>r.dateFin()) { r.setActive(false); modifie=true; break; }
            if (++passages>10000) { erreur=QStringLiteral("Plus de 10 000 échéances : vérifiez les dates des récurrences."); return annuler(); }
            QSqlQuery q(base.database());
            q.prepare("SELECT 1 FROM transactions WHERE recurrence_id=? AND date=? LIMIT 1");
            q.addBindValue(r.id()); q.addBindValue(date.toString(Qt::ISODate));
            if (!q.exec()) { erreur=q.lastError().text(); return annuler(); }
            const bool existe=q.next(); q.finish();
            if (!existe) {
                const auto type=r.type()==Recurrence::Type::Approvisionnement ? Transaction::Type::Approvisionnement : Transaction::Type::Depense;
                Transaction t(-1,date,QTime::currentTime(),r.nom(),QStringLiteral("Récurrence : %1").arg(r.nom()),r.montant(),r.categoryId(),r.accountId(),type,r.id());
                if (!transactions.create(t,&erreur)) return annuler();
                ++total;
            }
            const QDate suivante=r.occurrenceApres(date);
            if (!suivante.isValid() || suivante<=date) { erreur=QStringLiteral("Fréquence ou prochaine date invalide : %1").arg(r.nom()); return annuler(); }
            r.setProchaineDate(suivante); modifie=true;
            if (r.dateFin().isValid() && suivante>r.dateFin()) r.setActive(false);
        }
        if (r.isActive() && r.dateFin().isValid() && r.prochaineDate()>r.dateFin()) { r.setActive(false); modifie=true; }
        if (modifie && !update(r,&erreur)) return annuler();
    }
    if (!base.commitTransaction()) { erreur=base.lastError(); return annuler(); }
    if (nombre) *nombre=total;
    return true;
}
