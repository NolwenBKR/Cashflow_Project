#ifndef TRANSACTIONDIALOG_H
#define TRANSACTIONDIALOG_H

#include "../../core/models/Category.h"
#include "../../core/models/Compte.h"
#include "../../core/models/Etiquette.h"
#include "../../core/models/Transaction.h"

#include <QDialog>
#include <QList>

class QComboBox;
class QCheckBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;

namespace TransactionFormat {
// 1 = montants stockes en unites entieres, 100 = stockes en centimes
const int Diviseur = 1;
}

class TransactionDialog : public QDialog
{
    Q_OBJECT

public:
    TransactionDialog(const QList<Compte> &comptes,
                      const QList<Category> &categories,
                      const QList<Etiquette> &etiquettes,
                      const Transaction &transaction = Transaction(),
                      QWidget *parent = nullptr);

    Transaction transaction() const;

private slots:
    void remplirCategories();
    void valider();

private:
    Transaction m_initiale;
    QList<Category> m_categories;

    QLineEdit *m_nom = nullptr;
    QPlainTextEdit *m_description = nullptr;
    QDoubleSpinBox *m_montant = nullptr;
    QDateEdit *m_date = nullptr;
    QComboBox *m_type = nullptr;
    QComboBox *m_compte = nullptr;
    QComboBox *m_categorie = nullptr;
    QListWidget *m_etiquettes = nullptr;
    QList<QCheckBox *> m_etiquetteCases;
    QList<int> m_etiquetteIds;
};

#endif // TRANSACTIONDIALOG_H
