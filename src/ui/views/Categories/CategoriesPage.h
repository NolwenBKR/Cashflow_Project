#ifndef CATEGORIESPAGE_H
#define CATEGORIESPAGE_H

#include <QWidget>

class QPushButton;
class QTableWidget;

class CategoriesPage : public QWidget {
    Q_OBJECT

public:
    explicit CategoriesPage(QWidget *parent = nullptr);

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

    QPushButton *m_expensesTabBtn = nullptr;
    QPushButton *m_incomeTabBtn = nullptr;
    QTableWidget *m_categoriesTable = nullptr;
    QTableWidget *m_tagsTable = nullptr;
};

#endif // CATEGORIESPAGE_H
