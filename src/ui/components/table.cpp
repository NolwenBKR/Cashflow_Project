#include "table.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QWidget>

Table::Table(QWidget *parent)
    : QTableWidget(parent) {
    initDefaults();
}

void Table::initDefaults() {
    setShowGrid(false);
    setFrameShape(QFrame::NoFrame);
    setSelectionMode(QAbstractItemView::NoSelection);
    setFocusPolicy(Qt::NoFocus);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setAlternatingRowColors(false);
    setMinimumWidth(0);

    verticalHeader()->setVisible(false);
    verticalHeader()->setDefaultSectionSize(52);
    verticalHeader()->setMinimumSectionSize(48);

    QHeaderView *hHeader = horizontalHeader();
    hHeader->setVisible(true);
    hHeader->setFixedHeight(38);
    hHeader->setMinimumSectionSize(36);
    hHeader->setStretchLastSection(false);
    hHeader->setHighlightSections(false);
    hHeader->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    connect(this, &QTableWidget::cellClicked, this, [this](int row, int /*column*/) {
        emit rowClicked(row);
    });

    connect(this, &QTableWidget::cellDoubleClicked, this, [this](int row, int /*column*/) {
        emit rowDoubleClicked(row);
    });
}

void Table::applyColumnHeaders(const QStringList &titles,
                               const QVector<Qt::Alignment> &alignments,
                               const QVector<QHeaderView::ResizeMode> &modes,
                               const QVector<int> &fixedWidths) {
    setHorizontalHeaderLabels(titles);

    QHeaderView *hHeader = horizontalHeader();
    for (int i = 0; i < titles.size(); ++i) {
        const Qt::Alignment align = (i < alignments.size())
            ? alignments.at(i)
            : (Qt::AlignLeft | Qt::AlignVCenter);

        if (QTableWidgetItem *hItem = horizontalHeaderItem(i)) {
            hItem->setTextAlignment(align);
        }

        const QHeaderView::ResizeMode mode = (i < modes.size())
            ? modes.at(i)
            : QHeaderView::Stretch;

        hHeader->setSectionResizeMode(i, mode);
        if (mode == QHeaderView::Fixed) {
            const int w = (i < fixedWidths.size()) ? fixedWidths.at(i) : 44;
            setColumnWidth(i, w);
        }
    }
}

QWidget *Table::makeActionButton(const QString &iconText, int rowIndex, const QString &tooltip) {
    QWidget *container = new QWidget(viewport());
    container->setObjectName(QStringLiteral("tableCellContainer"));

    QHBoxLayout *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 8, 0);
    layout->addStretch();

    QPushButton *btn = new QPushButton(iconText, container);
    btn->setObjectName(QStringLiteral("tableActionBtn"));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedSize(28, 28);
    if (!tooltip.isEmpty()) {
        btn->setToolTip(tooltip);
    }

    connect(btn, &QPushButton::clicked, this, [this, rowIndex]() {
        emit rowActionClicked(rowIndex);
    });

    layout->addWidget(btn);
    return container;
}
