#ifndef ICONBUTTON_H
#define ICONBUTTON_H

#include <QPushButton>
#include <QSize>
#include <QString>

class QEvent;

class IconButton : public QPushButton
{
public:
    explicit IconButton(const QString &iconName,
                        const QString &accessibleName,
                        QWidget *parent = nullptr,
                        const QSize &iconSize = QSize(18, 18));

protected:
    void changeEvent(QEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void refreshIcon();

    QString m_iconName;
    QSize m_iconSize;
};

#endif // ICONBUTTON_H
