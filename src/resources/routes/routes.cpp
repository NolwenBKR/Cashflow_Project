#include "routes.h"

#include <QIcon>
#include <QPushButton>
#include <QFrame>
#include "../../ui/dialogs/ResetDialog.h"
#include <QLabel>
#include <QList>
#include <QString>
#include <QVariantMap>
#include <QVBoxLayout>
#include <QWidget>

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
        QIcon::fromTheme(iconName),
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
            QIcon::fromTheme(QStringLiteral("view-statistics")),
            [](const QVariantMap &params) -> QWidget* {
                return new TableauDeBordPage();
            }
        ),
                Route(
                    QStringLiteral("transactions"),
                    QObject::tr("Transactions"),
                    QIcon::fromTheme(QStringLiteral("view-history")),
                    [](const QVariantMap &params) -> QWidget* {
                        return new TransactionsPage();
                    }
                ),
        // Comptes
        Route(
            QStringLiteral("accounts"),
            QObject::tr("Comptes"),
            QIcon::fromTheme(QStringLiteral("wallet-open")),
            [](const QVariantMap &params) -> QWidget* {
                return new ComptesPage();
            }
        ),
        // Categories
        Route(
            QStringLiteral("categories"),
            QObject::tr("Catégories & étiquettes"),
            QIcon::fromTheme(QStringLiteral("tag")),
            [](const QVariantMap &params) -> QWidget* {
                return new CategoriesPage();
            }
        ),
        // Budgets
        Route(
            QStringLiteral("budgets"),
            QObject::tr("Budgets"),
            QIcon::fromTheme(QStringLiteral("view-calendar-timeline")),
            [](const QVariantMap &params) -> QWidget* {
                return new BudgetsPage();
            }
        ),
        // Recurrences
        Route(
            QStringLiteral("recurrences"),
            QObject::tr("Récurrences"),
            QIcon::fromTheme(QStringLiteral("view-refresh")),
            [](const QVariantMap &params) -> QWidget* {
                return new RecurrencesPage();
            }
        ),
        // Rapports
        Route(
            QStringLiteral("reports"),
            QObject::tr("Rapports"),
            QIcon::fromTheme(QStringLiteral("document-properties")),
            [](const QVariantMap &params) -> QWidget* {
                return new RapportsPage();
            }
        ),
        // Bourse
        Route(
            QStringLiteral("stock_market"),
            QObject::tr("Bourse"),
            QIcon::fromTheme(QStringLiteral("office-chart-line")),
            [](const QVariantMap &params) -> QWidget* {
                return new BoursePage();
            }
        ),
        // Import / Export
        Route(
            QStringLiteral("import_export"),
            QObject::tr("Import / Export"),
            QIcon::fromTheme(QStringLiteral("document-swap")),
            [](const QVariantMap &params) -> QWidget* {
                return new ImportExportPage();
            }
        ),
        Route(QStringLiteral("settings"), QObject::tr("Paramètres"),
              QIcon::fromTheme(QStringLiteral("configure")),
              [](const QVariantMap &) -> QWidget* {
                  auto *page = new QWidget();
                  auto *layout = new QVBoxLayout(page);
                  layout->setContentsMargins(24, 24, 24, 24);
                  layout->setSpacing(16);
                  auto *titre = new QLabel(QObject::tr("Paramètres"), page);
                  titre->setProperty("role", QStringLiteral("page-title"));
                  auto *intro = new QLabel(QObject::tr("Gérez vos données locales et les préférences de l’application."), page);
                  intro->setProperty("role", QStringLiteral("muted"));
                  intro->setWordWrap(true);
                  layout->addWidget(titre);
                  layout->addWidget(intro);
                  auto *carte = new QFrame(page);
                  carte->setObjectName(QStringLiteral("kpiCard"));
                  auto *bloc = new QVBoxLayout(carte);
                  bloc->setContentsMargins(18, 18, 18, 18);
                  bloc->setSpacing(12);
                  auto *danger = new QLabel(QObject::tr("Réinitialisation des données"), carte);
                  danger->setProperty("role", QStringLiteral("card-title"));
                  auto *description = new QLabel(QObject::tr("Cette action efface les données financières locales. Vérifiez vos sauvegardes avant de continuer."), carte);
                  description->setWordWrap(true);
                  auto *bouton = new QPushButton(QObject::tr("Réinitialiser les données…"), carte);
                  bouton->setStyleSheet(QStringLiteral("QPushButton { background-color: #B42318; color: white; padding: 10px 16px; border-radius: 6px; } QPushButton:hover { background-color: #912018; }"));
                  bouton->setCursor(Qt::PointingHandCursor);
                  QObject::connect(bouton, &QPushButton::clicked, page, [page] {
                      ResetDialog::demanderEtReinitialiser(page);
                  });
                  bloc->addWidget(danger);
                  bloc->addWidget(description);
                  bloc->addWidget(bouton, 0, Qt::AlignLeft);
                  layout->addWidget(carte);
                  layout->addStretch();
                  return page;
              }, false),
    };
}
