#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "../../../core/router/AppRouter.h"
#include "../Transactions/TransactionsPage.h"
#include "../../components/Icon.h"
#include <QDebug>

namespace {
constexpr int RouteNameRole = Qt::UserRole + 1;
}
#include "../Rapports/rapportspage.h"
#include "../Comptes/ComptesPage.h"
#include "../Categories/CategoriesPage.h"
#include "../../dialogs/ResetDialog.h"
#include "../ImportExport/ImportExportPage.h"
#include "../TableauDeBord/TableauDeBordPage.h"
#include <QFrame>
#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QComboBox>
#include <QSize>
#include "../../utils/theme.h"
/* namespace {

// Page vide en attendant la vraie page du membre concerné
QWidget *pageAVenir(const QString &titre, QWidget *parent)
{
    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    auto *label = new QLabel(titre + QStringLiteral("\nPage à venir"), page);
    label->setAlignment(Qt::AlignCenter);
    layout->addWidget(label);
    return page;
}

} // namespace */

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->lblLogoIcon->setPixmap(
        QPixmap(QStringLiteral(":/assets/logo.png"))
            .scaled(ui->lblLogoIcon->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->centralwidget->layout()->setContentsMargins(0, 0, 0, 0);
    ui->centralwidget->layout()->setSpacing(0);

    updateThemeButtonText();
    ui->btnSettings->setIcon(
        Icon::createQIcon(QStringLiteral("settings"), QColor(QStringLiteral("#D5DEDD")),
                          QColor(QStringLiteral("#FFFFFF")), QSize(18, 18)));
    ui->btnSettings->setIconSize(QSize(18, 18));

    setRoutes(AppRouter::instance().routes());

    connect(ui->navList, &QListWidget::itemClicked, this, &MainWindow::onItemClicked);
    ui->navList->setCurrentRow(0);

    connect(ui->btnSettings, &QPushButton::clicked, this, [] {
        AppRouter::instance().navigateTo(QStringLiteral("settings"));
    });

    connect(&AppRouter::instance(), &AppRouter::routeChanged,
            this, &MainWindow::displayPage);

    connect(ui->btnTheme, &QPushButton::clicked, this, &MainWindow::onToggleTheme);

    AppRouter::instance().navigateTo("dashboard");
}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::setRoutes(const QList<Route> &routes) {
    ui->navList->clear();
    for (const Route &route : routes) {
        if (!route.onSidebar()) continue;
        auto *item = new QListWidgetItem(route.icon(), route.label(), ui->navList);
        item->setData(RouteNameRole, route.name());
    }
}

void MainWindow::displayPage(const QString &routeName, QWidget *page) {
    if (!page) {
        return;
    }
    if (routeName != "settings") {
        ui->btnSettings->setChecked(false);
    }
    if (ui->stackedPages->indexOf(page) == -1) {
        ui->stackedPages->addWidget(page);
    }
    ui->stackedPages->setCurrentWidget(page);
    setActiveRoute(routeName);
}


void MainWindow::setActiveRoute(const QString &routeName) {
    for (int i = 0; i < ui->navList->count(); ++i) {
        QListWidgetItem *item = ui->navList->item(i);
        if (item && item->data(RouteNameRole).toString() == routeName) {
            ui->navList->setCurrentRow(i);
            return;
        }
    }
    ui->navList->clearSelection();
}

void MainWindow::onItemClicked(QListWidgetItem *item) {
    if (!item) {
        return;
    }
    const QString routeName = item->data(RouteNameRole).toString();
    if (!routeName.isEmpty()) {
        AppRouter::instance().navigateTo(routeName);
    }
}

void MainWindow::onToggleTheme() {
    Theme::appliquer((Theme::courant() == Theme::Mode::Sombre) ? Theme::Mode::Clair : Theme::Mode::Sombre);
    updateThemeButtonText();
}


void MainWindow::updateThemeButtonText() {
    const bool sombre = Theme::courant() == Theme::Mode::Sombre;
    ui->btnTheme->setText(sombre ? QObject::tr("Thème : Sombre") : QObject::tr("Thème : Clair"));
    ui->btnTheme->setIcon(Icon::createQIcon(
        sombre ? QStringLiteral("moon") : QStringLiteral("sun"),
        QColor(QStringLiteral("#D5DEDD")), QSize(18, 18)));
    ui->btnTheme->setIconSize(QSize(18, 18));
}
