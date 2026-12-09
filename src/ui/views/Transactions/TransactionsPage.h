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

class QButtonGroup;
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
    void onModifier(int rowIndex);

private:
    void buildUi();
    bool chargerReferences(QString *errorMessage = nullptr);
    QString formaterMontant(const Transaction &t) const;
    QString formaterSomme(qint64 montant, const QString &signe) const;
    void modifierTransaction(int transactionId);
    void supprimerTransaction(int transactionId);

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
    int m_typeFiltre = -1;
    int m_pageCourante = 0;

    QComboBox *m_filtreCompte = nullptr;
    QComboBox *m_filtreCategorie = nullptr;
    QComboBox *m_filtreEtiquette = nullptr;
    QButtonGroup *m_groupeType = nullptr;
    QPushButton *m_btnTypeTous = nullptr;
    QPushButton *m_btnTypeRevenus = nullptr;
    QPushButton *m_btnTypeDepenses = nullptr;
    QDateEdit *m_dateDebut = nullptr;
    QDateEdit *m_dateFin = nullptr;
    QSpinBox *m_montantMin = nullptr;
    QSpinBox *m_montantMax = nullptr;
    QLineEdit *m_filtreTexte = nullptr;

    Table *m_table = nullptr;
    QLabel *m_info = nullptr;
    QLabel *m_resumeCompte = nullptr;
    QLabel *m_resumeRevenus = nullptr;
    QLabel *m_resumeDepenses = nullptr;
    QLabel *m_resumeSolde = nullptr;
    QLabel *m_infoPagination = nullptr;
    QPushButton *m_btnPrecedent = nullptr;
    QPushButton *m_btnSuivant = nullptr;
};

#endif // TRANSACTIONSPAGE_H
