#include "Bourserepository.h"
#include "../DatabaseManager.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <algorithm>

namespace {
void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage) {
        *errorMessage = message;
    }
}
} // namespace

bool BourseRepository::addAction(const ActionSuivie &action, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("INSERT INTO actions_suivies (symbole, nom, ordre) "
                  "VALUES (:symbole, :nom, "
                  "(SELECT COALESCE(MAX(ordre), -1) + 1 FROM actions_suivies));");
    query.bindValue(":symbole", action.symbole);
    query.bindValue(":nom", action.nom.isEmpty() ? QVariant() : QVariant(action.nom));

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

bool BourseRepository::removeAction(const QString &symbole, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlDatabase db = DatabaseManager::instance().database();
    db.transaction();

    // Les cours sont supprimes ici, sans dependre des cles etrangeres
    QSqlQuery cours(db);
    cours.prepare("DELETE FROM cours_bourse WHERE symbole = :symbole;");
    cours.bindValue(":symbole", symbole);
    if (!cours.exec()) {
        setError(errorMessage, cours.lastError().text());
        db.rollback();
        return false;
    }

    QSqlQuery action(db);
    action.prepare("DELETE FROM actions_suivies WHERE symbole = :symbole;");
    action.bindValue(":symbole", symbole);
    if (!action.exec()) {
        setError(errorMessage, action.lastError().text());
        db.rollback();
        return false;
    }

    if (action.numRowsAffected() <= 0) {
        setError(errorMessage, "Aucune action trouvee avec ce symbole.");
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        setError(errorMessage, db.lastError().text());
        db.rollback();
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

QList<ActionSuivie> BourseRepository::findAllActions(QString *errorMessage) const
{
    QList<ActionSuivie> actions;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return actions;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec("SELECT symbole, nom, ordre FROM actions_suivies ORDER BY ordre ASC, symbole ASC;")) {
        setError(errorMessage, query.lastError().text());
        return actions;
    }

    while (query.next()) {
        ActionSuivie action;
        action.symbole = query.value(0).toString();
        action.nom = query.value(1).toString();
        action.ordre = query.value(2).toInt();
        actions.append(action);
    }

    setError(errorMessage, QString());
    return actions;
}

bool BourseRepository::saveCours(const QList<CoursBourse> &cours, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }
    if (cours.isEmpty()) {
        setError(errorMessage, QString());
        return true;
    }

    QSqlDatabase db = DatabaseManager::instance().database();
    db.transaction();

    for (const CoursBourse &c : cours) {
        QSqlQuery query(db);
        query.prepare("INSERT OR REPLACE INTO cours_bourse "
                      "(symbole, date, ouverture, plus_haut, plus_bas, cloture, volume) "
                      "VALUES (:symbole, :date, :ouverture, :plus_haut, :plus_bas, :cloture, :volume);");
        query.bindValue(":symbole", c.symbole);
        query.bindValue(":date", c.date.toString(Qt::ISODate));
        query.bindValue(":ouverture", c.ouverture);
        query.bindValue(":plus_haut", c.plusHaut);
        query.bindValue(":plus_bas", c.plusBas);
        query.bindValue(":cloture", c.cloture);
        query.bindValue(":volume", c.volume);

        if (!query.exec()) {
            setError(errorMessage, query.lastError().text());
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        setError(errorMessage, db.lastError().text());
        db.rollback();
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

QList<CoursBourse> BourseRepository::findCours(const QString &symbole, int limite,
                                               QString *errorMessage) const
{
    QList<CoursBourse> resultat;

    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return resultat;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("SELECT symbole, date, ouverture, plus_haut, plus_bas, cloture, volume "
                  "FROM cours_bourse WHERE symbole = :symbole "
                  "ORDER BY date DESC LIMIT :limite;");
    query.bindValue(":symbole", symbole);
    query.bindValue(":limite", limite);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return resultat;
    }

    while (query.next()) {
        CoursBourse c;
        c.symbole = query.value(0).toString();
        c.date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
        c.ouverture = query.value(2).toDouble();
        c.plusHaut = query.value(3).toDouble();
        c.plusBas = query.value(4).toDouble();
        c.cloture = query.value(5).toDouble();
        c.volume = query.value(6).toLongLong();
        resultat.append(c);
    }

    // La requete renvoie du plus recent au plus ancien : on remet dans l'ordre chronologique
    std::reverse(resultat.begin(), resultat.end());

    setError(errorMessage, QString());
    return resultat;
}
