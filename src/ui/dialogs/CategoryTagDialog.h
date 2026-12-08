#ifndef CATEGORYTAGDIALOG_H
#define CATEGORYTAGDIALOG_H

#include "../../core/models/Category.h"
#include "../../core/models/Etiquette.h"

#include <QDialog>
#include <QList>
#include <QString>

class QButtonGroup;
class QLineEdit;
class QPushButton;
class QWidget;
class QLabel;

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
        int id = 0;
        Mode mode = Mode::Category;
        QString name;
        TransactionKind kind = TransactionKind::Expense;
        QString colorHex = QStringLiteral("#0F766E");
    };

    explicit CategoryTagDialog(Mode initialMode, QWidget *parent = nullptr);
    explicit CategoryTagDialog(const Category &category, QWidget *parent = nullptr);
    explicit CategoryTagDialog(const Etiquette &etiquette, QWidget *parent = nullptr);

    void setMode(Mode mode);
    Result resultData() const;

private slots:
    void onModeChanged(int id);
    void onKindChanged(int id);
    void onSwatchClicked();
    void onCustomColorClicked();
    void onAcceptClicked();

private:
    void buildUi();
    void applyColorSelection(const QString &hexColor);
    void updateWindowSizeToContent();

    Mode m_mode = Mode::Category;
    TransactionKind m_kind = TransactionKind::Expense;
    QString m_selectedColor = QStringLiteral("#D97706");
    int m_id = 0;
    bool m_isEditing = false;

    QButtonGroup *m_modeGroup = nullptr;
    QPushButton *m_tabCategoryBtn = nullptr;
    QPushButton *m_tabTagBtn = nullptr;

    QLineEdit *m_nameEdit = nullptr;
    QWidget *m_categoryFieldsContainer = nullptr;
    QWidget *m_kindContainer = nullptr;
    QButtonGroup *m_kindGroup = nullptr;
    QPushButton *m_expenseBtn = nullptr;
    QPushButton *m_incomeBtn = nullptr;
    QWidget *m_swatchesContainer = nullptr;
    QList<QPushButton *> m_swatchButtons;
    QPushButton *m_submitBtn = nullptr;

    QLabel *m_customColorPreview = nullptr;
    QLabel *m_customColorHexLabel = nullptr;
};

#endif // CATEGORYTAGDIALOG_H
