#include "IconButton.h"

#include "Icon.h"

#include <QDebug>
#include <QEvent>

IconButton::IconButton(const QString &iconName,
                       const QString &accessibleName,
                       QWidget *parent,
                       const QSize &iconSize)
    : QPushButton(parent)
    , m_iconName(iconName)
    , m_iconSize(iconSize)
{
    if (accessibleName.trimmed().isEmpty()) {
        qWarning() << "IconButton requires an accessible name for icon:" << iconName;
    }
    if (m_iconSize.width() <= 0 || m_iconSize.height() <= 0) {
        qWarning() << "Invalid IconButton icon size:" << m_iconSize;
        m_iconSize = QSize(18, 18);
    }

    setProperty("role", QStringLiteral("icon-btn"));
    setAccessibleName(accessibleName);
    setToolTip(accessibleName);
    setCursor(Qt::PointingHandCursor);
    setIconSize(m_iconSize);
    refreshIcon();
}

void IconButton::changeEvent(QEvent *event)
{
    QPushButton::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        refreshIcon();
    }
}

void IconButton::enterEvent(QEvent *event)
{
    QPushButton::enterEvent(event);
    refreshIcon();
}

void IconButton::leaveEvent(QEvent *event)
{
    QPushButton::leaveEvent(event);
    refreshIcon();
}

void IconButton::refreshIcon()
{
    Icon::setThemedButtonIcon(this, m_iconName, m_iconSize);
}
