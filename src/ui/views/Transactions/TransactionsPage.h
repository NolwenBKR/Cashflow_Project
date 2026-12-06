#ifndef TRANSACTIONSPAGE_H
#define TRANSACTIONSPAGE_H

#include "../../../core/models/Category.h"
#include "../../../core/models/Compte.h"
#include "../../../core/models/Transaction.h"
#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/TransactionRepository.h"

#include <QHash>
#include <QList>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

/**
 * @brief Page Transactions : tableau de toutes les transactions avec filtres.
 *
 * Permet de creer, modifier et supprimer une transaction.
 */
class TransactionsPage : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionsPage(QWidget *parent = nullptr);

public slots:
    // Recharge les donnees depuis la base et met a jour l'affichage
    void rafraichir();

private:
    void afficherTransactions();   // applique les filtres sur les donnees deja chargees
    void creerTransaction();
    void modifierTransaction();
    void supprimerTransaction();
    void effacerFiltres();
    void mettreAJourBoutons();
    int idSelectionne() const;

    AccountRepository m_comptes;
    CategoryRepository m_categories;
    TransactionRepository m_transactions;

    QList<Transaction> m_toutes;
    QHash<int, Compte> m_comptesParId;
    QHash<int, Category> m_categoriesParId;
    bool m_chargementEnCours = false;

    QComboBox *m_filtrePeriode = nullptr;
    QComboBox *m_filtreCompte = nullptr;
    QComboBox *m_filtreCategorie = nullptr;
    QComboBox *m_filtreType = nullptr;
    QSpinBox *m_montantMin = nullptr;
    QSpinBox *m_montantMax = nullptr;
    QLineEdit *m_filtreTexte = nullptr;

    QLabel *m_resume = nullptr;
    QTableWidget *m_table = nullptr;
    QPushButton *m_boutonModifier = nullptr;
    QPushButton *m_boutonSupprimer = nullptr;
};

#endif // TRANSACTIONSPAGE_H
