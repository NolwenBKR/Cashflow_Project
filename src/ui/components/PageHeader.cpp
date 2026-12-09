#include "PageHeader.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSizePolicy>
#include <QVariant>
#include <QVBoxLayout>

PageHeader::PageHeader(const QString &title, const QString &subtitle, QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(subtitle.isEmpty() ? 0 : 4);

    auto *titleLabel = new QLabel(title, this);
    titleLabel->setProperty("role", QStringLiteral("page-title"));
    titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    textLayout->addWidget(titleLabel);

    if (!subtitle.isEmpty()) {
        auto *subtitleLabel = new QLabel(subtitle, this);
        subtitleLabel->setProperty("role", QStringLiteral("muted"));
        subtitleLabel->setWordWrap(true);
        subtitleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        textLayout->addWidget(subtitleLabel);
    }

    layout->addLayout(textLayout, 1);

    m_actionsLayout = new QHBoxLayout;
    m_actionsLayout->setContentsMargins(0, 0, 0, 0);
    m_actionsLayout->setSpacing(8);
    layout->addLayout(m_actionsLayout, 0);
    layout->setAlignment(m_actionsLayout, Qt::AlignTop);
}

QHBoxLayout *PageHeader::actionsLayout() const
{
    return m_actionsLayout;
}
