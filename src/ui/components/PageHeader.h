#ifndef PAGEHEADER_H
#define PAGEHEADER_H

#include <QString>
#include <QWidget>

class QHBoxLayout;

class PageHeader : public QWidget
{
public:
    explicit PageHeader(const QString &title,
                        const QString &subtitle = QString(),
                        QWidget *parent = nullptr);

    QHBoxLayout *actionsLayout() const;

private:
    QHBoxLayout *m_actionsLayout = nullptr;
};

#endif // PAGEHEADER_H
