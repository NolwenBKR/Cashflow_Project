#ifndef TAGBADGE_H
#define TAGBADGE_H

#include <QString>
#include <QWidget>

class TagBadge : public QWidget
{
public:
    explicit TagBadge(const QString &name,
                      const QString &colorHex,
                      QWidget *parent = nullptr);
};

#endif // TAGBADGE_H
