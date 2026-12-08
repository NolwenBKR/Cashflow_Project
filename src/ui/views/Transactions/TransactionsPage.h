#ifndef TRANSACTIONSPAGE_H
#define TRANSACTIONSPAGE_H

#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/EtiquetteRepository.h"
#include "../../../database/repositories/TransactionRepository.h"
#include "../../components/table.h"

#include <QHash>
#include <QList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

class TransactionsPage : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionsPage(QWidget *parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void appliquerFiltres();
    void reinitialiserFiltres();
    void onAjouter();
    void onModifier();
    void onSupprimer();

private:
    void buildUi();
    bool chargerReferences(QString *errorMessage = nullptr);
    QString formaterMontant(const Transaction &t) const;

    AccountRepository m_comptesRepo;
    CategoryRepository m_categoriesRepo;
    EtiquetteRepository m_etiquettesRepo;
    TransactionRepository m_transactionsRepo;

    QList<Compte> m_comptes;
    QList<Category> m_categories;
    QList<Etiquette> m_etiquettes;
    QList<Transaction> m_toutes;
    QList<Transaction> m_affichees;

    QHash<int, QString> m_nomsComptes;
    QHash<int, QString> m_nomsCategories;
    QHash<int, QString> m_couleursCategories;
    QHash<int, QString> m_nomsEtiquettes;
    QHash<int, QString> m_couleursEtiquettes;

    bool m_chargementEnCours = false;

    QComboBox *m_filtreCompte = nullptr;
    QComboBox *m_filtreCategorie = nullptr;
    QComboBox *m_filtreType = nullptr;
    QCheckBox *m_filtrePeriode = nullptr;
    QDateEdit *m_dateDebut = nullptr;
    QDateEdit *m_dateFin = nullptr;
    QSpinBox *m_montantMin = nullptr;
    QSpinBox *m_montantMax = nullptr;
    QLineEdit *m_filtreTexte = nullptr;

    Table *m_table = nullptr;
    QLabel *m_info = nullptr;
    QPushButton *m_btnModifier = nullptr;
    QPushButton *m_btnSupprimer = nullptr;
};

#endif // TRANSACTIONSPAGE_H
