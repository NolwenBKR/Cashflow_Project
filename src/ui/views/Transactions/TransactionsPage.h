#ifndef TRANSACTIONSPAGE_H
#define TRANSACTIONSPAGE_H

#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/TransactionRepository.h"
#include "../../components/table.h"

#include <QHash>
#include <QList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QPushButton;

class TransactionsPage : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionsPage(QWidget *parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void appliquerFiltres();
    void onAjouter();
    void onModifier();
    void onSupprimer();

private:
    void buildUi();
    void chargerReferences();
    QString formaterMontant(const Transaction &t) const;

    AccountRepository m_comptesRepo;
    CategoryRepository m_categoriesRepo;
    TransactionRepository m_transactionsRepo;

    QList<Compte> m_comptes;
    QList<Category> m_categories;
    QHash<int, QString> m_nomsComptes;
    QHash<int, QString> m_nomsCategories;
    QList<Transaction> m_affichees;

    QComboBox *m_filtreCompte = nullptr;
    QComboBox *m_filtreCategorie = nullptr;
    QCheckBox *m_filtrePeriode = nullptr;
    QDateEdit *m_dateDebut = nullptr;
    QDateEdit *m_dateFin = nullptr;
    Table *m_table = nullptr;
    QLabel *m_info = nullptr;
    QPushButton *m_btnModifier = nullptr;
    QPushButton *m_btnSupprimer = nullptr;
};

#endif // TRANSACTIONSPAGE_H
