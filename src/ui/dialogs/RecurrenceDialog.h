#ifndef RECURRENCEDIALOG_H
#define RECURRENCEDIALOG_H

#include "../../core/models/Category.h"
#include "../../core/models/Compte.h"
#include "../../core/models/Recurrence.h"

#include <QDialog>
#include <QList>
#include <QString>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

class RecurrenceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RecurrenceDialog(const QList<Compte> &comptes,
                              const QList<Category> &categories,
                              const Recurrence &recurrence = Recurrence(),
                              QWidget *parent = nullptr);

    Recurrence recurrence() const;

private slots:
    void onFrequenceChanged(int id);
    void onFinOptionChanged(int index);
    void mettreAJourChampsFrequence();
    void mettreAJourApercuEcheances();
    void mettreAJourValidation();

private:
    void buildUi(const QList<Compte> &comptes, const QList<Category> &categories);
    void peupler(const Recurrence &r);
    QDate calculerProchaineOccurrence(const QDate &courante, const QString &freq) const;

    Recurrence m_initial;
    QLineEdit *m_nomEdit = nullptr;
    QSpinBox *m_montantSpin = nullptr;
    QComboBox *m_compteCombo = nullptr;
    QComboBox *m_categorieCombo = nullptr;

    QButtonGroup *m_freqGroup = nullptr;
    QPushButton *m_btnQuotidienne = nullptr;
    QPushButton *m_btnHebdomadaire = nullptr;
    QPushButton *m_btnMensuelle = nullptr;
    QPushButton *m_btnAnnuelle = nullptr;
    QString m_frequence = QStringLiteral("mensuelle");

    QWidget *m_freqDetailWidget = nullptr;
    QLabel *m_moisLabel = nullptr;
    QComboBox *m_moisCombo = nullptr;
    QLabel *m_jourLabel = nullptr;
    QComboBox *m_jourCombo = nullptr;

    QDateEdit *m_premiereEcheanceEdit = nullptr;
    QComboBox *m_finModeCombo = nullptr;
    QDateEdit *m_dateFinEdit = nullptr;

    QLabel *m_apercuLabel = nullptr;
    QPushButton *m_btnEnregistrer = nullptr;
};

#endif // RECURRENCEDIALOG_H
