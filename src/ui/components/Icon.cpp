#include "Icon.h"

#include <QDebug>
#include <QFile>
#include <QIcon>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QPixmap>
#include <QSvgRenderer>

namespace {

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
    , m_color(palette().color(QPalette::WindowText))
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

void Icon::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if ((event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        && m_usePaletteColor) {
        m_color = palette().color(QPalette::WindowText);
        loadRenderer();
        update();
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
