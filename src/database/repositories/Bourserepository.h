#ifndef BOURSEREPOSITORY_H
#define BOURSEREPOSITORY_H

#include "../../core/interfaces/IBourseRepository.h"

class BourseRepository : public IBourseRepository
{
public:
    BourseRepository() = default;

    bool addAction(const ActionSuivie &action, QString *errorMessage = nullptr) override;
    bool removeAction(const QString &symbole, QString *errorMessage = nullptr) override;
    QList<ActionSuivie> findAllActions(QString *errorMessage = nullptr) const override;
    bool saveCours(const QList<CoursBourse> &cours, QString *errorMessage = nullptr) override;
    QList<CoursBourse> findCours(const QString &symbole, int limite,
                                 QString *errorMessage = nullptr) const override;
};

#endif // BOURSEREPOSITORY_H
