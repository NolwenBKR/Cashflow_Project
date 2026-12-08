#ifndef ETIQUETTEREPOSITORY_H
#define ETIQUETTEREPOSITORY_H

#include "../../core/interfaces/IEtiquetteRepository.h"

class EtiquetteRepository : public IEtiquetteRepository
{
public:
    bool create(Etiquette &etiquette, QString *errorMessage = nullptr) override;
    bool update(const Etiquette &etiquette, QString *errorMessage = nullptr) override;
    bool remove(int id, QString *errorMessage = nullptr) override;
    Etiquette findById(int id, QString *errorMessage = nullptr) const override;
    QList<Etiquette> findAll(QString *errorMessage = nullptr) const override;
    int transactionCount(int id, QString *errorMessage = nullptr) const override;
    bool existsByName(const QString &nom, QString *errorMessage = nullptr) const override;
};

#endif // ETIQUETTEREPOSITORY_H
