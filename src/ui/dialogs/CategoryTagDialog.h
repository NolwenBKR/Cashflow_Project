#ifndef CATEGORYTAGDIALOG_H
#define CATEGORYTAGDIALOG_H

#include <QDialog>
#include <QString>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QWidget;

class CategoryTagDialog : public QDialog {
    Q_OBJECT

public:
    enum class Mode {
        Category,
        Tag
    };

    enum class TransactionKind {
        Expense,
        Income
    };

    struct Result {
        Mode mode = Mode::Category;
        QString name;
        TransactionKind kind = TransactionKind::Expense;
        QString colorHex = QStringLiteral("#0F766E");
    };

    explicit CategoryTagDialog(Mode initialMode, QWidget *parent = nullptr);

    void setMode(Mode mode);
    Result resultData() const;

private slots:
    void onModeChanged(int id);
    void onKindChanged(int id);
    void onSwatchClicked();
    void onCustomColorClicked();

private:
    void buildUi();
    void applyColorSelection(const QString &hexColor);

    Mode m_mode = Mode::Category;
    TransactionKind m_kind = TransactionKind::Expense;
    QString m_selectedColor = QStringLiteral("#0F766E");

    QLabel *m_titleLabel = nullptr;
    QButtonGroup *m_modeGroup = nullptr;
    QPushButton *m_tabCategoryBtn = nullptr;
    QPushButton *m_tabTagBtn = nullptr;

    QLineEdit *m_nameEdit = nullptr;
    QWidget *m_categoryFieldsContainer = nullptr;
    QButtonGroup *m_kindGroup = nullptr;
    QPushButton *m_expenseBtn = nullptr;
    QPushButton *m_incomeBtn = nullptr;
    QWidget *m_swatchesContainer = nullptr;
};

#endif // CATEGORYTAGDIALOG_H
