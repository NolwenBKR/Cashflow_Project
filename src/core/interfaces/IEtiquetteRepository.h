#ifndef IETIQUETTEREPOSITORY_H
#define IETIQUETTEREPOSITORY_H

#include "../models/Etiquette.h"

#include <QList>
#include <QString>

class IEtiquetteRepository
{
public:
    virtual ~IEtiquetteRepository() = default;

    virtual bool create(Etiquette &etiquette, QString *errorMessage = nullptr) = 0;
    virtual bool update(const Etiquette &etiquette, QString *errorMessage = nullptr) = 0;
    virtual bool remove(int id, QString *errorMessage = nullptr) = 0;
    virtual Etiquette findById(int id, QString *errorMessage = nullptr) const = 0;
    virtual QList<Etiquette> findAll(QString *errorMessage = nullptr) const = 0;
    virtual int transactionCount(int id, QString *errorMessage = nullptr) const = 0;
    virtual bool existsByName(const QString &nom, QString *errorMessage = nullptr) const = 0;
};

#endif // IETIQUETTEREPOSITORY_H
