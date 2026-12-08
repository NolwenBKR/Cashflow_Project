#include "TagBadge.h"

#include <QColor>
#include <QHBoxLayout>
#include <QLabel>

TagBadge::TagBadge(const QString &name,
                   const QString &colorHex,
                   QWidget *parent)
    : QWidget(parent)
{
    QColor color(colorHex);
    if (!color.isValid()) {
        color = QColor(QStringLiteral("#0F766E"));
    }

    setObjectName(QStringLiteral("tagBadge"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 3, 8, 3);

    auto *label = new QLabel(QStringLiteral("#%1").arg(name), this);
    label->setStyleSheet(QStringLiteral("color: %1;").arg(color.name()));
    layout->addWidget(label);

    setStyleSheet(QStringLiteral(
        "QWidget#tagBadge {"
        " color: %1;"
        " background-color: transparent;"
        " border: 1px solid %1;"
        " border-radius: 8px;"
        "}"
    ).arg(color.name()));
}
