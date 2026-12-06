#ifndef TRANSACTIONDIALOG_H
#define TRANSACTIONDIALOG_H

#include "../../core/models/Transaction.h"

#include <QDate>
#include <QDialog>
#include <QTime>

class QComboBox;
class QDateEdit;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

class TransactionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TransactionDialog(QWidget *parent = nullptr);

    // Mode modification : a appeler avant exec()
    void setTransaction(const Transaction &transaction);

    void accept() override;

private slots:
    void chargerCategories();

private:
    void chargerComptes();
    QString typeCourant() const;

    QComboBox *m_typeCombo = nullptr;
    QLineEdit *m_nomEdit = nullptr;
    QSpinBox *m_montantSpin = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QComboBox *m_compteCombo = nullptr;
    QComboBox *m_categorieCombo = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;

    bool m_modeModification = false;
    int m_id = 0;
    QTime m_time;
    int m_recurrenceId = 0;
};

#endif // TRANSACTIONDIALOG_H
