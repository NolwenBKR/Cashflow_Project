#ifndef BUDGETDIALOG_H
#define BUDGETDIALOG_H

#include "../../core/models/Budget.h"
#include "../../core/models/Category.h"

#include <QDialog>
#include <QList>
#include <QMap>
#include <QString>

class QDateEdit;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QSpinBox;

class BudgetDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BudgetDialog(const QList<Category> &categories,
                          const Budget &budget = Budget(),
                          QWidget *parent = nullptr);

    Budget budget() const;

private slots:
    void mettreAJourEtatValidation();
    void onDateDebutChanged(const QDate &date);
    void onPeriodeChanged(int index);
    void onSeuilChanged(int valeur);

private:
    void buildUi(const QList<Category> &categories);
    void peuplerDepuisBudget(const Budget &budget);
    void mettreAJourDateFin();

    Budget m_budgetInitial;
    QLineEdit *m_nomEdit = nullptr;
    QMap<int, QCheckBox *> m_casesCategories;
    QSpinBox *m_plafondSpin = nullptr;
    QComboBox *m_periodeCombo = nullptr;
    QDateEdit *m_dateDebutEdit = nullptr;
    QDateEdit *m_dateFinEdit = nullptr;
    QSlider *m_seuilSlider = nullptr;
    QLabel *m_seuilLabel = nullptr;
    QPushButton *m_boutonEnregistrer = nullptr;
};

#endif // BUDGETDIALOG_H
