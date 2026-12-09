#ifndef BUDGETSPAGE_H
#define BUDGETSPAGE_H

#include "../../../database/repositories/BudgetRepository.h"
#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/TransactionRepository.h"

#include <QDate>
#include <QList>
#include <QString>
#include <QWidget>

class QFrame;
class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

class BudgetsPage : public QWidget
{
    Q_OBJECT

public:
    explicit BudgetsPage(QWidget *parent = nullptr);

public slots:
    void rafraichir();

signals:
    void voirDepensesRequested(const QList<int> &categoryIds, const QDate &mois);

private slots:
    void onMoisPrecedent();
    void onMoisSuivant();
    void onNouveauBudget();
    void onModifierBudget(int budgetId);
    void onSupprimerBudget(int budgetId);

private:
    struct BudgetItemView {
        int id = 0;
        QString nom;
        QString periode;
        QDate dateDebut;
        QDate dateFin;
        QList<int> categoryIds;
        QList<Category> categories;
        qint64 plafond = 0;
        qint64 depense = 0;
        int seuilAlerte = 80;
        QString derniereDepenseResume;
    };

    void buildUi();
    QFrame *buildKpiCard(const QString &titre,
                         const QString &icone,
                         QLabel *&valeurLabel,
                         QLabel *&sousTitreLabel);
    void clearBudgetCards();
    QWidget *buildBudgetRowCard(const BudgetItemView &item);
    void ouvrirTransactions(const QList<int> &categoryIds,
                            const QDate &dateDebut,
                            const QDate &dateFin);
    void mettreAJourAlerte(const QList<BudgetItemView> &items);
    QString formaterLibelleMois(const QDate &date) const;

    BudgetRepository m_budgets;
    CategoryRepository m_categories;
    TransactionRepository m_transactions;

    QDate m_moisCourant;
    QLabel *m_moisLabel = nullptr;
    QPushButton *m_btnMoisPrec = nullptr;
    QPushButton *m_btnMoisSuiv = nullptr;

    QFrame *m_alerteBanner = nullptr;
    QLabel *m_alerteTexte = nullptr;
    QPushButton *m_btnVoirDepenses = nullptr;
    QList<int> m_alerteCategoryIds;

    QLabel *m_kpiTotalValeur = nullptr;
    QLabel *m_kpiTotalSousTitre = nullptr;
    QLabel *m_kpiDepenseValeur = nullptr;
    QLabel *m_kpiDepenseSousTitre = nullptr;
    QLabel *m_kpiResteValeur = nullptr;
    QLabel *m_kpiResteSousTitre = nullptr;
    QLabel *m_kpiDepassesValeur = nullptr;
    QLabel *m_kpiDepassesSousTitre = nullptr;

    QScrollArea *m_listeScroll = nullptr;
    QWidget *m_listeContainer = nullptr;
    QVBoxLayout *m_listeLayout = nullptr;
};

#endif // BUDGETSPAGE_H
