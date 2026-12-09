#include "routes.h"

#include "../../ui/components/Icon.h"

#include <QColor>
#include <QIcon>
#include <QSize>
#include <QVariant>
#include <QLabel>
#include <QList>
#include <QString>
#include <QVariantMap>
#include <QVBoxLayout>
#include <QWidget>

#include "../../ui/views/Settings/SettingsPage.h"
#include "../../ui/views/Rapports/rapportspage.h"
#include "../../ui/views/Comptes/ComptesPage.h"
#include "../../ui/views/Budgets/BudgetsPage.h"
#include "../../ui/views/Recurrences/RecurrencesPage.h"
#include "../../ui/views/Categories/CategoriesPage.h"
#include "../../ui/views/ImportExport/ImportExportPage.h"
#include "../../ui/views/TableauDeBord/TableauDeBordPage.h"
#include "../../ui/views/Transactions/TransactionsPage.h"
#include "../../ui/views/Bourse/BoursePage.h"

namespace {

QIcon sidebarIcon(const QString &name)
{
    return Icon::createQIcon(name, QColor(QStringLiteral("#D5DEDD")),
                             QColor(QStringLiteral("#FFFFFF")), QSize(20, 20));
}

QWidget* createSimplePage(const QString &title, const QVariantMap &params) {
    auto *page = new QWidget();
    page->setObjectName(QStringLiteral("page_%1").arg(title));

    auto *layout = new QVBoxLayout(page);

    auto *titleLabel = new QLabel(title, page);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);

    auto *statusLabel = new QLabel(QStringLiteral("Page à venir"), page);
    statusLabel->setObjectName(QStringLiteral("placeholderSubtitle"));
    statusLabel->setAlignment(Qt::AlignCenter);

    layout->addStretch();
    layout->addWidget(titleLabel);
    layout->addWidget(statusLabel);

    if (!params.isEmpty()) {
        const QString idText = params.value(QStringLiteral("id")).toString();
        const QString paramsText = idText.isEmpty()
                ? QStringLiteral("Paramètres : %1").arg(params.size())
                : QStringLiteral("Params : %1").arg(idText);

        auto *paramsLabel = new QLabel(paramsText, page);
        paramsLabel->setObjectName(QStringLiteral("placeholderParams"));
        paramsLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(paramsLabel);
    }

    layout->addStretch();
    return page;
}

Route makeRoute(const QString &name, const QString &label, const QString &iconName, bool onSidebar = true) {
    return Route(
                name,
                label,
                sidebarIcon(iconName),
                [label](const QVariantMap &params) -> QWidget* {
        return createSimplePage(label, params);
    },
    onSidebar
    );
}

} // namespace

QList<Route> buildAppRoutes() {
    return {
        // Dashboard
        Route(
                    QStringLiteral("dashboard"),
                    QObject::tr("Tableau de bord"),
                    sidebarIcon(QStringLiteral("layout-dashboard")),
                    [](const QVariantMap &params) -> QWidget* {
            return new TableauDeBordPage();
        }
        ),
                Route(
                    QStringLiteral("transactions"),
                    QObject::tr("Transactions"),
                    sidebarIcon(QStringLiteral("arrow-right-left")),
                    [](const QVariantMap &params) -> QWidget* {
            return new TransactionsPage(params.value(QStringLiteral("accountId")).toInt());
        }
        ),
                // Comptes
                Route(
                    QStringLiteral("accounts"),
                    QObject::tr("Comptes"),
                    sidebarIcon(QStringLiteral("credit-card")),
                    [](const QVariantMap &params) -> QWidget* {
            return new ComptesPage();
        }
        ),
                // Categories
                Route(
                    QStringLiteral("categories"),
                    QObject::tr("Catégories & étiquettes"),
                    sidebarIcon(QStringLiteral("tag")),
                    [](const QVariantMap &params) -> QWidget* {
            return new CategoriesPage();
        }
        ),
                // Budgets
                Route(
                    QStringLiteral("budgets"),
                    QObject::tr("Budgets"),
                    sidebarIcon(QStringLiteral("piggy-bank")),
                    [](const QVariantMap &params) -> QWidget* {
            return new BudgetsPage();
        }
        ),
                // Recurrences
                Route(
                    QStringLiteral("recurrences"),
                    QObject::tr("Récurrences"),
                    sidebarIcon(QStringLiteral("repeat")),
                    [](const QVariantMap &params) -> QWidget* {
            return new RecurrencesPage();
        }
        ),
                // Rapports
                Route(
                    QStringLiteral("reports"),
                    QObject::tr("Rapports"),
                    sidebarIcon(QStringLiteral("chart-no-axes-combined")),
                    [](const QVariantMap &params) -> QWidget* {
            return new RapportsPage();
        }
        ),
                // Bourse
                Route(
                    QStringLiteral("stock_market"),
                    QObject::tr("Bourse"),
                    sidebarIcon(QStringLiteral("trending-up")),
                    [](const QVariantMap &params) -> QWidget* {
            return new BoursePage();
        }
        ),
                // Import / Export
                Route(
                    QStringLiteral("import_export"),
                    QObject::tr("Import / Export"),
                    sidebarIcon(QStringLiteral("download")),
                    [](const QVariantMap &params) -> QWidget* {
            return new ImportExportPage();
        }
        ),
                Route(QStringLiteral("settings"), QObject::tr("Paramètres"),
                      sidebarIcon(QStringLiteral("settings")),
                      [](const QVariantMap &) -> QWidget* {
            return new SettingsPage();
        }, false),
    };
}
