#include "CategoryBadge.h"

#include <QColor>
#include <QHBoxLayout>
#include <QLabel>

CategoryBadge::CategoryBadge(const QString &name,
                             const QString &colorHex,
                             QWidget *parent)
    : QWidget(parent)
{
    QColor color(colorHex);
    if (!color.isValid()) {
        color = QColor(QStringLiteral("#0F766E"));
    }

    setObjectName(QStringLiteral("categoryBadge"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 4, 10, 4);
    layout->setSpacing(8);

    auto *dot = new QLabel(this);
    dot->setFixedSize(10, 10);
    dot->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 5px;")
                           .arg(color.name()));

    auto *label = new QLabel(name, this);
    layout->addWidget(dot);
    layout->addWidget(label);

    setStyleSheet(QStringLiteral(
        "QWidget#categoryBadge {"
        " background-color: #F4F7F6;"
        " border: 1px solid #DDE5E3;"
        " border-radius: 15px;"
        "}"
    ));
}
