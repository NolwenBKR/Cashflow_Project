#ifndef CATEGORYBADGE_H
#define CATEGORYBADGE_H

#include <QString>
#include <QWidget>

class CategoryBadge : public QWidget
{
public:
    explicit CategoryBadge(const QString &name,
                           const QString &colorHex,
                           QWidget *parent = nullptr);
};

#endif // CATEGORYBADGE_H
