#ifndef IBOURSEREPOSITORY_H
#define IBOURSEREPOSITORY_H

#include "../models/Bourse.h"

#include <QList>
#include <QString>

class IBourseRepository
{
public:
    virtual ~IBourseRepository() = default;

    // ajoute une action suivie (placee en dernier)
    virtual bool addAction(const ActionSuivie &action, QString *errorMessage = nullptr) = 0;

    // retire une action et tous ses cours
    virtual bool removeAction(const QString &symbole, QString *errorMessage = nullptr) = 0;

    // retourne les actions suivies, dans l'ordre d'affichage
    virtual QList<ActionSuivie> findAllActions(QString *errorMessage = nullptr) const = 0;

    // enregistre des cours (remplace ceux qui existent deja pour le meme jour)
    virtual bool saveCours(const QList<CoursBourse> &cours, QString *errorMessage = nullptr) = 0;

    // retourne les `limite` derniers cours d'une action, du plus ancien au plus recent
    virtual QList<CoursBourse> findCours(const QString &symbole, int limite,
                                         QString *errorMessage = nullptr) const = 0;
};

#endif // IBOURSEREPOSITORY_H
