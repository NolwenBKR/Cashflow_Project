#ifndef BOURSESERVICE_H
#define BOURSESERVICE_H

#include "../models/Bourse.h"

#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

class QNetworkReply;

// Interroge l'API Alpha Vantage. Ne touche jamais a la base : il emet des signaux.
class BourseService : public QObject
{
    Q_OBJECT

public:
    explicit BourseService(QObject *parent = nullptr);

    // Demande les cours journaliers recents d'une action (asynchrone)
    void demander(const QString &symbole, const QString &cle);

signals:
    void coursRecus(const QString &symbole, const QList<CoursBourse> &cours);
    void echec(const QString &symbole, const QString &message);

private:
    void traiter(QNetworkReply *reply, const QString &symbole);

    QNetworkAccessManager m_reseau;
};

#endif // BOURSESERVICE_H
