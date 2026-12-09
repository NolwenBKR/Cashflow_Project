#ifndef ICON_H
#define ICON_H

#include <QColor>
#include <QEvent>
#include <QSvgRenderer>
#include <QSize>
#include <QString>
#include <QWidget>

class QIcon;
class QPaintEvent;
class QAction;
class QAbstractButton;

class Icon : public QWidget
{
public:
    explicit Icon(const QString &name,
                  const QSize &size = QSize(20, 20),
                  QWidget *parent = nullptr);

    QString name() const;
    void setName(const QString &name);

    QSize iconSize() const;
    void setIconSize(const QSize &size);

    QColor color() const;
    void setColor(const QColor &color);

    static QIcon createQIcon(const QString &name,
                             const QColor &color,
                             const QSize &size = QSize(20, 20));
    static QIcon createQIcon(const QString &name,
                             const QColor &normalColor,
                             const QColor &selectedColor,
                             const QSize &size);
    static void setThemedButtonIcon(QAbstractButton *button,
                                    const QString &name,
                                    const QSize &size = QSize(20, 20));
    static void setThemedActionIcon(QAction *action,
                                    const QWidget *context,
                                    const QString &name,
                                    const QSize &size = QSize(20, 20),
                                    bool muted = false);
    static void refreshThemedIcons();

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    bool loadRenderer();
    void refreshColorFromTheme();

    QString m_name;
    QSize m_iconSize;
    QColor m_color;
    bool m_usePaletteColor = true;
    bool m_rendererReady = false;
    QSvgRenderer m_renderer;
};

#endif // ICON_H
