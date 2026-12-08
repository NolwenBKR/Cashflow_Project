#ifndef RECURRENCE_H
#define RECURRENCE_H

#include "BaseModel.h"

#include <QDate>
#include <QString>
#include <QtGlobal>

class Recurrence : public BaseModel<Recurrence>
{
public:
    enum class Type {
        Depense,
        Approvisionnement
    };

    Recurrence() = default;
    Recurrence(int id,
               const QString &nom,
               qint64 montant,
               Type type,
               int accountId,
               int categoryId,
               const QString &frequence,
               int intervalle,
               int jourSemaine,
               int jourMois,
               int moisAnnee,
               const QDate &prochaineDate,
               const QDate &dateFin,
               bool active = true);

    QString nom() const;
    void setNom(const QString &nom);

    qint64 montant() const;
    void setMontant(qint64 montant);
    qint64 montantDelta() const;

    Type type() const;
    void setType(Type type);

    int accountId() const;
    void setAccountId(int accountId);

    int categoryId() const;
    void setCategoryId(int categoryId);

    // "quotidienne", "hebdomadaire", "mensuelle" ou "annuelle"
    QString frequence() const;
    void setFrequence(const QString &frequence);

    int intervalle() const;
    void setIntervalle(int intervalle);

    // 1..7 (hebdomadaire), 1..31 (mensuelle / annuelle), 1..12 (annuelle)
    int jourSemaine() const;
    void setJourSemaine(int jourSemaine);

    int jourMois() const;
    void setJourMois(int jourMois);

    int moisAnnee() const;
    void setMoisAnnee(int moisAnnee);

    QDate occurrenceApres(const QDate &date) const;
    QDate occurrenceAuPlusTot(const QDate &date) const;
    QDate prochaineDate() const;
    void setProchaineDate(const QDate &date);

    // QDate invalide = pas de date de fin ("Jamais")
    QDate dateFin() const;
    void setDateFin(const QDate &date);

    bool isActive() const;
    void setActive(bool active);

    static QString typeToString(Type type);
    static Type typeFromString(const QString &value, bool *ok = nullptr);

private:
    QString m_nom;
    qint64 m_montant = 0;
    Type m_type = Type::Depense;
    int m_accountId = 0;
    int m_categoryId = 0;
    QString m_frequence = QStringLiteral("mensuelle");
    int m_intervalle = 1;
    int m_jourSemaine = 1;
    int m_jourMois = 1;
    int m_moisAnnee = 1;
    QDate m_prochaineDate;
    QDate m_dateFin;
    bool m_active = true;
};

#endif // RECURRENCE_H
