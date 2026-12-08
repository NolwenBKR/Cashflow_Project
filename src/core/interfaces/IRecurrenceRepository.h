#ifndef IRECURRENCEREPOSITORY_H
#define IRECURRENCEREPOSITORY_H

#include "../models/Recurrence.h"

#include <QList>
#include <QString>

class IRecurrenceRepository
{
public:
    virtual ~IRecurrenceRepository() = default;

    virtual bool create(Recurrence &recurrence, QString *errorMessage = nullptr) = 0;
    virtual bool update(const Recurrence &recurrence, QString *errorMessage = nullptr) = 0;
    virtual bool remove(int id, QString *errorMessage = nullptr) = 0;
    virtual Recurrence findById(int id, QString *errorMessage = nullptr) const = 0;
    virtual QList<Recurrence> findAll(QString *errorMessage = nullptr) const = 0;
    virtual bool setActive(int id, bool active, QString *errorMessage = nullptr) = 0;
};

#endif // IRECURRENCEREPOSITORY_H
