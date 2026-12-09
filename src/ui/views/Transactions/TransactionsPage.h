#ifndef TRANSACTIONSPAGE_H
#define TRANSACTIONSPAGE_H

#include "../../../database/repositories/AccountRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/EtiquetteRepository.h"
#include "../../../database/repositories/TransactionRepository.h"
#include "../../components/table.h"

#include <QHash>
#include <QList>
#include <QDate>
#include <QVariantMap>
#include <QWidget>

class QButtonGroup;
class QCheckBox;
class QDateEdit;
class QEvent;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QSpinBox;
class QWidget;

class TransactionsPage : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionsPage(QWidget *parent = nullptr);
    explicit TransactionsPage(int initialAccountId, QWidget *parent = nullptr);
    explicit TransactionsPage(const QVariantMap &initialFilters, QWidget *parent = nullptr);

public slots:
    void rafraichir();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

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
    int m_initialAccountId = 0;
    QList<int> m_initialCategoryIds;
    QDate m_initialDateDebut;
    QDate m_initialDateFin;
    int m_typeFiltre = -1;
    int m_pageCourante = 0;

    QPushButton *m_filtreCompte = nullptr;
    QPushButton *m_filtreCategorie = nullptr;
    QPushButton *m_filtreEtiquette = nullptr;
    QPushButton *m_btnFiltresAvances = nullptr;
    QWidget *m_filtresAvances = nullptr;
    QMenu *m_menuCompte = nullptr;
    QMenu *m_menuCategorie = nullptr;
    QMenu *m_menuEtiquette = nullptr;
    QButtonGroup *m_groupeType = nullptr;
    QPushButton *m_btnTypeTous = nullptr;
    QPushButton *m_btnTypeRevenus = nullptr;
    QPushButton *m_btnTypeDepenses = nullptr;
    QCheckBox *m_dateDebutActive = nullptr;
    QCheckBox *m_dateFinActive = nullptr;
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
