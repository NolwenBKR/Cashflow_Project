#ifndef ITRANSACTIONREPOSITORY_H
#define ITRANSACTIONREPOSITORY_H

#include "../models/Transaction.h"

#include <QList>
#include <QString>

class ITransactionRepository
{
public:
    virtual ~ITransactionRepository() = default;

    // insere une transaction et met a jour son id
    virtual bool create(Transaction &transaction, QString *errorMessage = nullptr) = 0;

    // met a jour une transaction existante
    virtual bool update(const Transaction &transaction, QString *errorMessage = nullptr) = 0;

    // supprime une transaction par son identifiant
    virtual bool remove(int id, QString *errorMessage = nullptr) = 0;

    // recupere une transaction (id() == 0 si elle n'existe pas)
    virtual Transaction findById(int id, QString *errorMessage = nullptr) const = 0;

    // toutes les transactions, les plus recentes d'abord
    virtual QList<Transaction> findByDateRange(const QDate &debut, const QDate &fin, QString *errorMessage = nullptr) const = 0;
    virtual QList<Transaction> findByAccountId(int accountId, QString *errorMessage = nullptr) const = 0;
    virtual QList<Transaction> findAll(QString *errorMessage = nullptr) const = 0;

};

#endif // ITRANSACTIONREPOSITORY_H
