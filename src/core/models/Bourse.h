#ifndef BOURSE_H
#define BOURSE_H

#include <QDate>
#include <QString>
#include <QtGlobal>

// Une action suivie par l'utilisateur (ex. "AAPL")
struct ActionSuivie {
    QString symbole;
    QString nom;
    int ordre = 0;
};

// Le cours d'une action pour un jour donne
struct CoursBourse {
    QString symbole;
    QDate date;
    double ouverture = 0.0;
    double plusHaut = 0.0;
    double plusBas = 0.0;
    double cloture = 0.0;
    qint64 volume = 0;
};

#endif // BOURSE_H
