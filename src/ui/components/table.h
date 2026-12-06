#ifndef TABLE_H
#define TABLE_H

#include <QHeaderView>
#include <QString>
#include <QTableWidget>
#include <QVector>
#include <Qt>

#include <functional>

template <typename RowT>
struct TableColumn {
    using CellWidgetBuilder = std::function<QWidget *(const RowT &rowData, int rowIndex, QWidget *parent)>;
    using TextExtractor = std::function<QString(const RowT &rowData, int rowIndex)>;

    QString title;
    Qt::Alignment alignment = Qt::AlignLeft | Qt::AlignVCenter;
    QHeaderView::ResizeMode resizeMode = QHeaderView::Stretch;
    int fixedWidth = 44;

    // Option A : rendu riche (badge couleur, bouton action, etc.)
    CellWidgetBuilder renderCell = nullptr;

    // Option B : rendu texte simple (si renderCell est vide)
    TextExtractor textValue = nullptr;
    bool muted = false;
};

class Table : public QTableWidget {
    Q_OBJECT

public:
    explicit Table(QWidget *parent = nullptr);

    template <typename RowT>
    void setColumns(const QVector<TableColumn<RowT>> &columns);

    template <typename RowT>
    void setData(const QVector<RowT> &rows);

    // Helpers de composants réutilisables pour les builders de cellules
    QWidget *makeActionButton(const QString &iconText, int rowIndex, const QString &tooltip = QString());

signals:
    void rowClicked(int rowIndex);
    void rowDoubleClicked(int rowIndex);
    void rowActionClicked(int rowIndex);

private:
    void initDefaults();
    void applyColumnHeaders(const QStringList &titles,
                            const QVector<Qt::Alignment> &alignments,
                            const QVector<QHeaderView::ResizeMode> &modes,
                            const QVector<int> &fixedWidths);

    // Stockage effacé par type pour réutiliser setData(rows) sans re-passer les colonnes
    struct UntypedColumn {
        QString title;
        Qt::Alignment alignment;
        QHeaderView::ResizeMode resizeMode;
        int fixedWidth;
        bool muted = false;
        std::function<QString(const void *, int)> textFn;
        std::function<QWidget *(const void *, int, QWidget *)> widgetFn;
    };

    QVector<UntypedColumn> m_columns;
};

// ============================================================================
// Implémentation des templates
// ============================================================================

template <typename RowT>
void Table::setColumns(const QVector<TableColumn<RowT>> &columns) {
    m_columns.clear();
    m_columns.reserve(columns.size());

    QStringList titles;
    QVector<Qt::Alignment> alignments;
    QVector<QHeaderView::ResizeMode> modes;
    QVector<int> fixedWidths;

    for (int i = 0; i < columns.size(); ++i) {
        const TableColumn<RowT> &col = columns.at(i);

        UntypedColumn ucol;
        ucol.title = col.title;
        ucol.alignment = col.alignment;
        ucol.resizeMode = col.resizeMode;
        ucol.fixedWidth = col.fixedWidth;
        ucol.muted = col.muted;

        if (col.renderCell) {
            auto fn = col.renderCell;
            ucol.widgetFn = [fn](const void *ptr, int rowIdx, QWidget *parent) -> QWidget * {
                const RowT *typedRow = static_cast<const RowT *>(ptr);
                return fn(*typedRow, rowIdx, parent);
            };
        } else if (col.textValue) {
            auto textFn = col.textValue;
            ucol.textFn = [textFn](const void *ptr, int rowIdx) -> QString {
                const RowT *typedRow = static_cast<const RowT *>(ptr);
                return textFn(*typedRow, rowIdx);
            };
        }

        m_columns.append(ucol);
        titles.append(col.title);
        alignments.append(col.alignment);
        modes.append(col.resizeMode);
        fixedWidths.append(col.fixedWidth);
    }

    setColumnCount(m_columns.size());
    applyColumnHeaders(titles, alignments, modes, fixedWidths);
}

template <typename RowT>
void Table::setData(const QVector<RowT> &rows) {
    clearContents();
    setRowCount(rows.size());

    for (int r = 0; r < rows.size(); ++r) {
        const RowT &rowItem = rows.at(r);
        for (int c = 0; c < m_columns.size(); ++c) {
            const UntypedColumn &col = m_columns.at(c);

            if (col.widgetFn) {
                QWidget *w = col.widgetFn(&rowItem, r, viewport());
                if (w) {
                    setCellWidget(r, c, w);
                }
            } else if (col.textFn) {
                const QString text = col.textFn(&rowItem, r);
                QTableWidgetItem *item = new QTableWidgetItem(text);
                item->setTextAlignment(col.alignment);
                if (col.muted) {
                    item->setData(Qt::UserRole + 1, true);
                }
                setItem(r, c, item);
            }
        }
    }
}

#endif // TABLE_H
