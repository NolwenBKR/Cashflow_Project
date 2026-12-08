#ifndef CATEGORIESPAGE_H
#define CATEGORIESPAGE_H

#include "../../../database/repositories/CategoryRepository.h"
#include "../../../database/repositories/EtiquetteRepository.h"
#include "../../../database/repositories/TransactionRepository.h"
#include "../../dialogs/CategoryTagDialog.h"
#include "../../components/table.h"
#include <QWidget>

class QPushButton;
class QLineEdit;
class QTableWidget;

class CategoriesPage : public QWidget {
    Q_OBJECT

public:
    explicit CategoriesPage(QWidget *parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void onNewCategoryClicked();
    void onNewTagClicked();
    void onFilterExpensesClicked();
    void onFilterIncomeClicked();

private:
    struct TagRow {
        int id = 0;
        QString name;
        QString colorHex;
        int transactionsCount = 0;
        TagRow() = default;
        TagRow(int tagId, const QString &tagName, const QString &color, int count)
            : id(tagId), name(tagName), colorHex(color), transactionsCount(count) {}
    };
    struct CategoryRow {
        int id = 0;
        QString name;
        QString colorHex;
        int transactionsCount = 0;
        QString monthTotal;
    };

    void setTags(const QVector<TagRow> &rows);
    void setCategories(const QVector<CategoryRow> &rows);
    void appliquerFiltresCategories();

signals:
    void categorySelected(int categoryId);
    void editCategoryRequested(int categoryId);
    void deleteCategoryRequested(int categoryId);
    void tagSelected(int tagId);
    void editTagRequested(int tagId);
    void deleteTagRequested(int tagId);
    void paletteColorSelected(const QString &hexColor);

private:
    void buildUi();
    QWidget *buildCategoriesCard();
    QWidget *buildTagsCard();
    QWidget *buildColorPaletteCard();
    void configureCategoriesColumns();
    void enregistrerCreation(const CategoryTagDialog::Result &result);
    void modifierCategorie(int categoryId);
    void supprimerCategorie(int categoryId);
    void modifierEtiquette(int tagId);
    void supprimerEtiquette(int tagId);

    CategoryRepository m_categories;
    EtiquetteRepository m_etiquettes;
    TransactionRepository m_transactions;
    QString m_typeFiltre;

    QPushButton *m_expensesTabBtn = nullptr;
    QPushButton *m_incomeTabBtn = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    // Table *m_categoriesTable = nullptr;
    QTableWidget *m_categoriesTable = nullptr;
    QVector<CategoryRow> m_categoriesDisponibles;
    QVector<TagRow> m_tagsData;
    QTableWidget *m_tagsTable = nullptr;

    QVector<CategoryRow> m_categoriesData;
};

#endif // CATEGORIESPAGE_H
