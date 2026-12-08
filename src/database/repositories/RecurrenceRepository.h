#ifndef RECURRENCEREPOSITORY_H
#define RECURRENCEREPOSITORY_H

#include "../../core/interfaces/IRecurrenceRepository.h"

class RecurrenceRepository : public IRecurrenceRepository
{
public:
    RecurrenceRepository() = default;

    bool create(Recurrence &recurrence, QString *errorMessage = nullptr) override;
    bool update(const Recurrence &recurrence, QString *errorMessage = nullptr) override;
    bool remove(int id, QString *errorMessage = nullptr) override;
    Recurrence findById(int id, QString *errorMessage = nullptr) const override;
    QList<Recurrence> findAll(QString *errorMessage = nullptr) const override;
    bool setActive(int id, bool active, QString *errorMessage = nullptr) override;
    bool genererEcheances(const QDate &limite, int *nombre = nullptr, QString *errorMessage = nullptr, int recurrenceId = 0);

private:
    static Recurrence fromQuery(const class QSqlQuery &q);
};

#endif // RECURRENCEREPOSITORY_H
