#include "Recurrence.h"

Recurrence::Recurrence(int id,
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
                       bool active)
    : m_nom(nom)
    , m_montant(montant)
    , m_type(type)
    , m_accountId(accountId)
    , m_categoryId(categoryId)
    , m_frequence(frequence)
    , m_intervalle(intervalle)
    , m_jourSemaine(jourSemaine)
    , m_jourMois(jourMois)
    , m_moisAnnee(moisAnnee)
    , m_prochaineDate(prochaineDate)
    , m_dateFin(dateFin)
    , m_active(active)
{
    setId(id);
}

QString Recurrence::nom() const { return m_nom; }
void Recurrence::setNom(const QString &nom) { m_nom = nom; }

qint64 Recurrence::montant() const { return m_montant; }
void Recurrence::setMontant(qint64 montant) { m_montant = montant; }

qint64 Recurrence::montantDelta() const
{
    return (m_type == Type::Approvisionnement) ? m_montant : -m_montant;
}

Recurrence::Type Recurrence::type() const { return m_type; }
void Recurrence::setType(Type type) { m_type = type; }

int Recurrence::accountId() const { return m_accountId; }
void Recurrence::setAccountId(int accountId) { m_accountId = accountId; }

int Recurrence::categoryId() const { return m_categoryId; }
void Recurrence::setCategoryId(int categoryId) { m_categoryId = categoryId; }

QString Recurrence::frequence() const { return m_frequence; }
void Recurrence::setFrequence(const QString &frequence) { m_frequence = frequence; }

int Recurrence::intervalle() const { return m_intervalle; }
void Recurrence::setIntervalle(int intervalle) { m_intervalle = intervalle; }

int Recurrence::jourSemaine() const { return m_jourSemaine; }
void Recurrence::setJourSemaine(int jourSemaine) { m_jourSemaine = jourSemaine; }

int Recurrence::jourMois() const { return m_jourMois; }
void Recurrence::setJourMois(int jourMois) { m_jourMois = jourMois; }

int Recurrence::moisAnnee() const { return m_moisAnnee; }
void Recurrence::setMoisAnnee(int moisAnnee) { m_moisAnnee = moisAnnee; }

QDate Recurrence::occurrenceAuPlusTot(const QDate &date) const
{
    if (!date.isValid()) return QDate();
    if (m_frequence == QLatin1String("quotidienne")) return date;
    if (m_frequence == QLatin1String("hebdomadaire"))
        return date.addDays((qBound(1,m_jourSemaine,7)-date.dayOfWeek()+7)%7);
    if (m_frequence != QLatin1String("mensuelle") && m_frequence != QLatin1String("annuelle")) return QDate();
    const bool annuel=m_frequence==QLatin1String("annuelle");
    QDate mois(date.year(),annuel?qBound(1,m_moisAnnee,12):date.month(),1);
    QDate candidat(mois.year(),mois.month(),qMin(qBound(1,m_jourMois,31),mois.daysInMonth()));
    if (candidat < date) {
        mois=annuel?mois.addYears(1):mois.addMonths(1);
        candidat=QDate(mois.year(),mois.month(),qMin(qBound(1,m_jourMois,31),mois.daysInMonth()));
    }
    return candidat;
}

QDate Recurrence::occurrenceApres(const QDate &date) const
{
    if (!date.isValid()) return QDate();
    const int n=qBound(1,m_intervalle,10000);
    if (m_frequence == QLatin1String("quotidienne")) return date.addDays(n);
    if (m_frequence == QLatin1String("hebdomadaire")) return date.addDays(7*n);
    if (m_frequence == QLatin1String("mensuelle") || m_frequence == QLatin1String("annuelle")) {
        QDate mois(date.year(),date.month(),1);
        mois=m_frequence == QLatin1String("mensuelle") ? mois.addMonths(n) : mois.addYears(n);
        if (!mois.isValid()) return QDate();
        return QDate(mois.year(),mois.month(),qMin(qBound(1,m_jourMois,31),mois.daysInMonth()));
    }
    return QDate();
}

QDate Recurrence::prochaineDate() const { return m_prochaineDate; }
void Recurrence::setProchaineDate(const QDate &date) { m_prochaineDate = date; }

QDate Recurrence::dateFin() const { return m_dateFin; }
void Recurrence::setDateFin(const QDate &date) { m_dateFin = date; }

bool Recurrence::isActive() const { return m_active; }
void Recurrence::setActive(bool active) { m_active = active; }

QString Recurrence::typeToString(Type type)
{
    return (type == Type::Approvisionnement)
        ? QStringLiteral("approvisionnement")
        : QStringLiteral("depense");
}

Recurrence::Type Recurrence::typeFromString(const QString &value, bool *ok)
{
    const QString norm = value.trimmed().toLower();
    if (norm == QStringLiteral("approvisionnement")) {
        if (ok) *ok = true;
        return Type::Approvisionnement;
    }
    if (norm == QStringLiteral("depense") || norm == QStringLiteral("dépense")) {
        if (ok) *ok = true;
        return Type::Depense;
    }
    if (ok) *ok = false;
    return Type::Depense;
}
