#include "Icon.h"

#include "../utils/theme.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QIcon>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QSet>
#include <QSvgRenderer>
#include <QVariant>

namespace {

const char *ThemedIconNameProperty = "_cashflowThemedIconName";
const char *ThemedIconSizeProperty = "_cashflowThemedIconSize";
const char *ThemedIconMutedProperty = "_cashflowThemedIconMuted";

QColor themedIconColor(const QWidget *context, bool muted = false)
{
    const bool dark = Theme::courant() == Theme::Mode::Sombre;
    if (muted) {
        return dark ? QColor(QStringLiteral("#6B7B7A"))
                    : QColor(QStringLiteral("#9AA8A7"));
    }

    for (const QWidget *widget = context; widget; widget = widget->parentWidget()) {
        const QString role = widget->property("role").toString();
        const QString variant = widget->property("variant").toString();

        if (role == QLatin1String("icon-btn")) {
            const auto *button = qobject_cast<const QAbstractButton *>(widget);
            if (button && button->underMouse()) {
                return dark ? QColor(QStringLiteral("#FFFFFF"))
                            : QColor(QStringLiteral("#13201F"));
            }
            return dark ? QColor(QStringLiteral("#9FB0AE"))
                        : QColor(QStringLiteral("#5B6B6A"));
        }

        if (variant == QLatin1String("primary")) {
            if (!widget->isEnabled()) {
                return dark ? QColor(QStringLiteral("#6B7B7A"))
                            : QColor(QStringLiteral("#9AA8A7"));
            }
            return dark ? QColor(QStringLiteral("#0E1C1B"))
                        : QColor(QStringLiteral("#FFFFFF"));
        }

        if (variant == QLatin1String("secondary")) {
            if (!widget->isEnabled() && !dark) {
                return QColor(QStringLiteral("#9AA8A7"));
            }
            return dark ? QColor(QStringLiteral("#E6EEED"))
                        : QColor(QStringLiteral("#13201F"));
        }
    }

    return dark ? QColor(QStringLiteral("#E6EEED"))
                : QColor(QStringLiteral("#13201F"));
}

QByteArray svgData(const QString &name, const QColor &color)
{
    if (name.isEmpty() || name.contains(QLatin1Char('/')) || name.contains(QLatin1Char('\\'))) {
        qWarning() << "Invalid icon name:" << name;
        return QByteArray();
    }
    if (!color.isValid()) {
        qWarning() << "Invalid icon color:" << color;
        return QByteArray();
    }

    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Could not load icon resource:" << file.fileName();
        return QByteArray();
    }

    QByteArray data = file.readAll();
    if (data.isEmpty()) {
        qWarning() << "Icon resource is empty:" << file.fileName();
        return QByteArray();
    }

    data.replace("currentColor", color.name(QColor::HexRgb).toLatin1());
    return data;
}

bool validSize(const QSize &size)
{
    return size.width() > 0 && size.height() > 0;
}

QPixmap renderIconPixmap(const QString &name, const QColor &color, const QSize &size)
{
    const QByteArray data = svgData(name, color);
    if (data.isEmpty()) {
        return QPixmap();
    }

    QSvgRenderer renderer(data);
    if (!renderer.isValid()) {
        qWarning() << "Could not render icon:" << name;
        return QPixmap();
    }

    const qreal devicePixelRatio = 2.0;
    QPixmap pixmap(size * devicePixelRatio);
    pixmap.setDevicePixelRatio(devicePixelRatio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(size)));
    return pixmap;
}

} // namespace

Icon::Icon(const QString &name, const QSize &size, QWidget *parent)
    : QWidget(parent)
    , m_name(name)
    , m_iconSize(size)
    , m_color(themedIconColor(this))
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    if (!validSize(m_iconSize)) {
        qWarning() << "Invalid icon size:" << m_iconSize;
        m_iconSize = QSize(20, 20);
    }
    setFixedSize(m_iconSize);
    loadRenderer();
}

QString Icon::name() const
{
    return m_name;
}

void Icon::setName(const QString &name)
{
    if (m_name == name) {
        return;
    }
    m_name = name;
    loadRenderer();
    update();
}

QSize Icon::iconSize() const
{
    return m_iconSize;
}

void Icon::setIconSize(const QSize &size)
{
    if (!validSize(size)) {
        qWarning() << "Invalid icon size:" << size;
        return;
    }
    if (m_iconSize == size) {
        return;
    }
    m_iconSize = size;
    setFixedSize(m_iconSize);
    update();
}

QColor Icon::color() const
{
    return m_color;
}

void Icon::setColor(const QColor &color)
{
    if (!color.isValid()) {
        qWarning() << "Invalid icon color:" << color;
        return;
    }
    m_usePaletteColor = false;
    if (m_color == color) {
        return;
    }
    m_color = color;
    loadRenderer();
    update();
}

QIcon Icon::createQIcon(const QString &name, const QColor &color, const QSize &size)
{
    if (!validSize(size)) {
        qWarning() << "Invalid icon size:" << size;
        return QIcon();
    }
    if (!color.isValid()) {
        qWarning() << "Invalid icon color:" << color;
        return QIcon();
    }

    const QPixmap pixmap = renderIconPixmap(name, color, size);
    if (pixmap.isNull()) {
        return QIcon();
    }

    return QIcon(pixmap);
}

QIcon Icon::createQIcon(const QString &name,
                        const QColor &normalColor,
                        const QColor &selectedColor,
                        const QSize &size)
{
    if (!validSize(size)) {
        qWarning() << "Invalid icon size:" << size;
        return QIcon();
    }
    if (!normalColor.isValid() || !selectedColor.isValid()) {
        qWarning() << "Invalid icon state colors:" << normalColor << selectedColor;
        return QIcon();
    }

    const QPixmap normalPixmap = renderIconPixmap(name, normalColor, size);
    if (normalPixmap.isNull()) {
        return QIcon();
    }
    const QPixmap selectedPixmap = renderIconPixmap(name, selectedColor, size);
    if (selectedPixmap.isNull()) {
        return QIcon();
    }

    QIcon icon;
    icon.addPixmap(normalPixmap, QIcon::Normal, QIcon::Off);
    icon.addPixmap(normalPixmap, QIcon::Active, QIcon::Off);
    icon.addPixmap(selectedPixmap, QIcon::Selected, QIcon::Off);
    icon.addPixmap(selectedPixmap, QIcon::Normal, QIcon::On);
    icon.addPixmap(selectedPixmap, QIcon::Active, QIcon::On);
    icon.addPixmap(selectedPixmap, QIcon::Selected, QIcon::On);
    return icon;
}

void Icon::setThemedButtonIcon(QAbstractButton *button, const QString &name, const QSize &size)
{
    if (!button) {
        qWarning() << "Cannot set a themed icon on a null button.";
        return;
    }

    button->setProperty(ThemedIconNameProperty, name);
    button->setProperty(ThemedIconSizeProperty, size);
    button->setIconSize(size);
    button->setIcon(createQIcon(name, themedIconColor(button), size));
}

void Icon::setThemedActionIcon(QAction *action,
                               const QWidget *context,
                               const QString &name,
                               const QSize &size,
                               bool muted)
{
    if (!action || !context) {
        qWarning() << "Cannot set a themed action icon without an action and context.";
        return;
    }

    action->setProperty(ThemedIconNameProperty, name);
    action->setProperty(ThemedIconSizeProperty, size);
    action->setProperty(ThemedIconMutedProperty, muted);
    action->setIcon(createQIcon(name, themedIconColor(context, muted), size));
}

void Icon::refreshThemedIcons()
{
    QSet<QAction *> refreshedActions;
    const QWidgetList widgets = QApplication::allWidgets();
    for (QWidget *widget : widgets) {
        if (auto *icon = dynamic_cast<Icon *>(widget)) {
            icon->refreshColorFromTheme();
        }

        if (auto *button = qobject_cast<QAbstractButton *>(widget)) {
            const QString name = button->property(ThemedIconNameProperty).toString();
            if (!name.isEmpty()) {
                setThemedButtonIcon(
                    button, name, button->property(ThemedIconSizeProperty).toSize());
            }
        }

        for (QAction *action : widget->actions()) {
            if (refreshedActions.contains(action)) {
                continue;
            }
            const QString name = action->property(ThemedIconNameProperty).toString();
            if (!name.isEmpty()) {
                setThemedActionIcon(action, widget, name,
                                    action->property(ThemedIconSizeProperty).toSize(),
                                    action->property(ThemedIconMutedProperty).toBool());
                refreshedActions.insert(action);
            }
        }
    }
}

void Icon::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if ((event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        && m_usePaletteColor) {
        refreshColorFromTheme();
    }
}

void Icon::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    if (!m_rendererReady) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    m_renderer.render(&painter, QRectF(rect()));
}

bool Icon::loadRenderer()
{
    m_rendererReady = false;
    const QByteArray data = svgData(m_name, m_color);
    if (data.isEmpty()) {
        return false;
    }
    m_rendererReady = m_renderer.load(data);
    if (!m_rendererReady) {
        qWarning() << "Could not render icon:" << m_name;
        return false;
    }
    return true;
}

void Icon::refreshColorFromTheme()
{
    if (!m_usePaletteColor) {
        return;
    }
    m_color = themedIconColor(this);
    loadRenderer();
    update();
}
