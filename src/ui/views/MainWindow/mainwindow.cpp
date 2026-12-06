#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "../../../core/router/AppRouter.h"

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
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QComboBox>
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
    ui->centralwidget->layout()->setContentsMargins(0, 0, 0, 0);
    ui->centralwidget->layout()->setSpacing(0);

    updateThemeButtonText();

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
/*
    setWindowTitle(QStringLiteral("Ca$hfl00d"));
    resize(1100, 700);

    auto *racine = new QWidget(this);
    auto *dispositionRacine = new QHBoxLayout(racine);
    dispositionRacine->setContentsMargins(0, 0, 0, 0);
    dispositionRacine->setSpacing(0);

    // ---------------- Barre latérale ----------------
    auto *barre = new QWidget(racine);
    barre->setObjectName("sidebar");
    barre->setAttribute(Qt::WA_StyledBackground, true);
    barre->setFixedWidth(220);
    auto *dispositionBarre = new QVBoxLayout(barre);
    dispositionBarre->setContentsMargins(12, 20, 12, 16);
    dispositionBarre->setSpacing(8);

    auto *logo = new QLabel(QStringLiteral("Ca$hfl00d"), barre);
    logo->setObjectName("lblLogo");

    auto *navList = new QListWidget(barre);
    navList->setObjectName("navList");
    navList->addItems({
        tr("Tableau de bord"),
        tr("Transactions"),
        tr("Comptes"),
        tr("Catégories & étiquettes"),
        tr("Budgets"),
        tr("Récurrences"),
        tr("Rapports"),
        tr("Bourse"),
        tr("Import / Export")
    });

    auto *separateur = new QFrame(barre);
    separateur->setObjectName("sidebarSeparator");
    separateur->setFrameShape(QFrame::HLine);

    auto *boutonParametres = new QPushButton(tr("Paramètres"), barre);
    boutonParametres->setObjectName("btnSettings");
    boutonParametres->setCheckable(true);
    boutonParametres->setCursor(Qt::PointingHandCursor);

    dispositionBarre->addWidget(logo);
    dispositionBarre->addWidget(navList, 1);
    dispositionBarre->addWidget(separateur);
    dispositionBarre->addWidget(boutonParametres);

    barre->setStyleSheet(R"(
        QWidget#sidebar { background: #13201F; }
        QLabel#lblLogo { color: #FFFFFF; font-size: 20px; font-weight: 700; padding: 4px 8px 12px 8px; }
        QListWidget#navList { background: transparent; border: none; outline: 0; color: #CBD5D4; font-size: 14px; }
        QListWidget#navList::item { padding: 10px 12px; border-radius: 8px; }
        QListWidget#navList::item:hover { background: #1E3330; }
        QListWidget#navList::item:selected { background: #0F766E; color: #FFFFFF; }
        QFrame#sidebarSeparator { background: #2A3F3C; max-height: 1px; border: none; }
        QPushButton#btnSettings { background: transparent; color: #CBD5D4; border: none; border-radius: 8px; padding: 10px 12px; text-align: left; font-size: 14px; }
        QPushButton#btnSettings:hover { background: #1E3330; }
        QPushButton#btnSettings:checked { background: #0F766E; color: #FFFFFF; }
    )");

    // ---------------- Pages ----------------
    auto *pages = new QStackedWidget(racine);
    pages->setObjectName("stackedPages");

    pages->addWidget(new TableauDeBordPage(pages));                     // 0
    pages->addWidget(pageAVenir(tr("Transactions"), pages));            // 1
    pages->addWidget(new ComptesPage(pages));                           // 2
    pages->addWidget(new CategoriesPage(pages));  // 3
    pages->addWidget(pageAVenir(tr("Budgets"), pages));                 // 4
    pages->addWidget(pageAVenir(tr("Récurrences"), pages));             // 5
    pages->addWidget(new RapportsPage(pages));                          // 6
    pages->addWidget(pageAVenir(tr("Bourse"), pages));                  // 7
    pages->addWidget(new ImportExportPage(pages));                      // 8

    auto *parametres = new QWidget(pages);
    auto *boutonReinitialiser = new QPushButton(tr("Réinitialiser les données…"), parametres);
    connect(boutonReinitialiser, &QPushButton::clicked, this, [this] {
        ResetDialog::demanderEtReinitialiser(this);
    });
    auto *dispositionParametres = new QVBoxLayout(parametres);
    auto *choixTheme = new QComboBox(parametres);
    choixTheme->addItem(tr("Clair"));
    choixTheme->addItem(tr("Sombre"));
    choixTheme->setCurrentIndex(Theme::courant() == Theme::Mode::Sombre ? 1 : 0);
    connect(choixTheme, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [](int index) {
        Theme::appliquer(index == 1 ? Theme::Mode::Sombre : Theme::Mode::Clair);
    });
    dispositionParametres->addWidget(new QLabel(tr("Apparence"), parametres));
    dispositionParametres->addWidget(choixTheme);
    dispositionParametres->addWidget(new QLabel(tr("Zone de danger"), parametres));
    dispositionParametres->addWidget(boutonReinitialiser);
    dispositionParametres->addStretch();
    pages->addWidget(parametres);                                       // 9

    dispositionRacine->addWidget(barre);
    dispositionRacine->addWidget(pages, 1);
    setCentralWidget(racine);

    // ---------------- Navigation ----------------
    connect(navList, &QListWidget::currentRowChanged, this, [pages, boutonParametres](int ligne) {
        if (ligne < 0)
            return;
        boutonParametres->setChecked(false);
        pages->setCurrentIndex(ligne);
    });
    connect(boutonParametres, &QPushButton::clicked, this, [pages, navList, boutonParametres] {
        boutonParametres->setChecked(true);
        navList->clearSelection();
        navList->setCurrentRow(-1);
        pages->setCurrentIndex(9);
    });

    navList->setCurrentRow(0);
*/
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
    ui->btnTheme->setText(Theme::courant() == Theme::Mode::Sombre ? QObject::tr("Thème : Sombre") : QObject::tr("Thème : Clair"));
}
