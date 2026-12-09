#ifndef RECURRENCESPAGE_H
#define RECURRENCESPAGE_H

#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/RecurrenceRepository.h"
#include "../../../database/repositories/TransactionRepository.h"

#include <QDate>
#include <QList>
#include <QSet>
#include <QWidget>

class QFrame;
class QGridLayout;
class QLabel;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

class RecurrencesPage : public QWidget
{
    Q_OBJECT

public:
    explicit RecurrencesPage(QWidget *parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void onNouvelleRecurrence();
    void onModifierRecurrence(int id);
    void onSupprimerRecurrence(int id);
    void onValiderEcheance(int id);
    void onToggleActive(int id, bool active);
    void onMoisPrecedent();
    void onMoisSuivant();

private:
    void buildUi();
    void rafraichirEcheancesProches(const QList<Recurrence> &items);
    void rafraichirCalendrier(const QSet<int> &joursAvecEcheance);
    void rafraichirTableau(const QList<Recurrence> &items);
    QDate prochaineOccurrence(const Recurrence &r) const;

    RecurrenceRepository m_recurrences;
    AccountRepository m_comptes;
    CategoryRepository m_categories;
    TransactionRepository m_transactions;

    QDate m_moisCalendrier;
    QVBoxLayout *m_echeancesLayout = nullptr;
    QLabel *m_calendrierTitre = nullptr;
    QPushButton *m_btnMoisPrecedent = nullptr;
    QPushButton *m_btnMoisSuivant = nullptr;
    QGridLayout *m_calendrierGrille = nullptr;
    QTableWidget *m_table = nullptr;
};

#endif // RECURRENCESPAGE_H
