#ifndef CATEGORIESPAGE_H
#define CATEGORIESPAGE_H

#include "../../components/table.h"
#include <QWidget>

class QPushButton;
class QTableWidget;

class CategoriesPage : public QWidget {
    Q_OBJECT

public:
    struct TagRow {
        int id = 0;
        QString name;
        int transactionsCount = 0;
        TagRow() = default;
        TagRow(int tagId, const QString &tagName, int count)
            : id(tagId), name(tagName), transactionsCount(count) {}
    };

    void setTags(const QVector<TagRow> &rows);
    struct CategoryRow {
        int id = 0;
        QString name;
        QString colorHex;
        int transactionsCount = 0;
        QString monthTotal;
    };
    explicit CategoriesPage(QWidget *parent = nullptr);
    void setCategories(const QVector<CategoryRow> &rows);

signals:
    void categorySelected(int categoryId);
    void editCategoryRequested(int categoryId);
    void tagSelected(int tagId);
    void editTagRequested(int tagId);
    void deleteTagRequested(int tagId);
    void paletteColorSelected(const QString &hexColor);

private slots:
    void onNewCategoryClicked();
    void onNewTagClicked();
    void onFilterExpensesClicked();
    void onFilterIncomeClicked();

private:
    void buildUi();
    QWidget *buildCategoriesCard();
    QWidget *buildTagsCard();
    QWidget *buildColorPaletteCard();
    void configureCategoriesColumns();
    void loadSampleCategories();
    void loadSampleTags();


    QPushButton *m_expensesTabBtn = nullptr;
    QPushButton *m_incomeTabBtn = nullptr;
    // Table *m_categoriesTable = nullptr;
    QTableWidget *m_categoriesTable = nullptr;
    QVector<TagRow> m_tagsData;
    QTableWidget *m_tagsTable = nullptr;

    QVector<CategoryRow> m_categoriesData;
};

#endif // CATEGORIESPAGE_H
