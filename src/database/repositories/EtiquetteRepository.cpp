#include "EtiquetteRepository.h"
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

QVariant couleurOuNull(const QString &couleur)
{
    return couleur.isEmpty() ? QVariant() : QVariant(couleur);
}
} // namespace

bool EtiquetteRepository::create(Etiquette &etiquette, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("INSERT INTO etiquettes (nom, couleur) VALUES (:nom, :couleur);");
    query.bindValue(":nom", etiquette.nom());
    query.bindValue(":couleur", couleurOuNull(etiquette.couleur()));
    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    etiquette.setId(query.lastInsertId().toInt());
    setError(errorMessage, QString());
    return true;
}

bool EtiquetteRepository::update(const Etiquette &etiquette, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("UPDATE etiquettes SET nom = :nom, couleur = :couleur WHERE id = :id;");
    query.bindValue(":id", etiquette.id());
    query.bindValue(":nom", etiquette.nom());
    query.bindValue(":couleur", couleurOuNull(etiquette.couleur()));
    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }
    if (query.numRowsAffected() <= 0) {
        setError(errorMessage, "Aucune etiquette trouvee avec cet identifiant.");
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

bool EtiquetteRepository::remove(int id, QString *errorMessage)
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("DELETE FROM etiquettes WHERE id = :id;");
    query.bindValue(":id", id);
    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }
    if (query.numRowsAffected() <= 0) {
        setError(errorMessage, "Aucune etiquette trouvee avec cet identifiant.");
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

Etiquette EtiquetteRepository::findById(int id, QString *errorMessage) const
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return Etiquette::null();
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("SELECT id, nom, couleur FROM etiquettes WHERE id = :id;");
    query.bindValue(":id", id);
    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return Etiquette::null();
    }
    if (!query.next()) {
        setError(errorMessage, QString());
        return Etiquette::null();
    }

    setError(errorMessage, QString());
    return Etiquette(query.value(0).toInt(), query.value(1).toString(), query.value(2).toString());
}

QList<Etiquette> EtiquetteRepository::findAll(QString *errorMessage) const
{
    QList<Etiquette> etiquettes;
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return etiquettes;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec("SELECT id, nom, couleur FROM etiquettes ORDER BY nom COLLATE NOCASE ASC;")) {
        setError(errorMessage, query.lastError().text());
        return etiquettes;
    }
    while (query.next()) {
        etiquettes.append(Etiquette(query.value(0).toInt(),
                                    query.value(1).toString(),
                                    query.value(2).toString()));
    }

    setError(errorMessage, QString());
    return etiquettes;
}

int EtiquetteRepository::transactionCount(int id, QString *errorMessage) const
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return -1;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("SELECT COUNT(*) FROM transaction_etiquettes WHERE etiquette_id = :id;");
    query.bindValue(":id", id);
    if (!query.exec() || !query.next()) {
        setError(errorMessage, query.lastError().text());
        return -1;
    }

    setError(errorMessage, QString());
    return query.value(0).toInt();
}

bool EtiquetteRepository::existsByName(const QString &nom, QString *errorMessage) const
{
    if (!DatabaseManager::instance().isOpen()) {
        setError(errorMessage, "La base de donnees n'est pas ouverte.");
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("SELECT 1 FROM etiquettes WHERE LOWER(TRIM(nom)) = LOWER(TRIM(:nom)) LIMIT 1;");
    query.bindValue(":nom", nom);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    setError(errorMessage, QString());
    return query.next();
}
