#include "routes.h"

#include <QIcon>
#include <QScrollArea>
#include <QLineEdit>
#include <QRegularExpression>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QHBoxLayout>
#include <QByteArray>
#include "../../database/DatabaseManager.h"
#include "../../ui/utils/theme.h"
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
                  auto *racine = new QVBoxLayout(page);
                  racine->setContentsMargins(0,0,0,0);
                  auto *scroll = new QScrollArea(page);
                  scroll->setWidgetResizable(true);
                  scroll->setFrameShape(QFrame::NoFrame);
                  auto *contenu = new QWidget;
                  scroll->setWidget(contenu);
                  racine->addWidget(scroll);
                  auto *layout = new QVBoxLayout(contenu);
                  layout->setContentsMargins(24, 24, 24, 24);
                  layout->setSpacing(16);
                  auto *titre = new QLabel(QObject::tr("Paramètres"), page);
                  titre->setProperty("role", QStringLiteral("page-title"));
                  auto *intro = new QLabel(QObject::tr("Gérez vos données locales et les préférences de l’application."), page);
                  intro->setProperty("role", QStringLiteral("muted"));
                  intro->setWordWrap(true);
                  layout->addWidget(titre);
                  layout->addWidget(intro);
                  auto section = [contenu,layout](const QString &nom, const QString &texte) {
                      auto *f=new QFrame(contenu);
                      f->setProperty("role",QStringLiteral("card"));
                      auto *l=new QVBoxLayout(f);
                      l->setContentsMargins(18,16,18,16); l->setSpacing(10);
                      auto *titre=new QLabel(nom,f); titre->setProperty("role",QStringLiteral("section-title"));
                      auto *desc=new QLabel(texte,f); desc->setWordWrap(true); desc->setProperty("role",QStringLiteral("muted"));
                      l->addWidget(titre); l->addWidget(desc); layout->addWidget(f); return l;
                  };
                  auto *apparence=section(QObject::tr("Apparence"),QObject::tr("Le thème choisi est mémorisé sur cet ordinateur."));
                  auto *ligneTheme=new QHBoxLayout;
                  for (int i=0;i<2;++i) {
                      auto *b=new QPushButton(i==0?QObject::tr("Clair"):QObject::tr("Sombre"),contenu);
                      b->setProperty("variant",QStringLiteral("secondary"));
                      QObject::connect(b,&QPushButton::clicked,page,[page,i]{
                          const auto mode=i==0?Theme::Mode::Clair:Theme::Mode::Sombre;
                          if (Theme::courant()!=mode) {
                              auto *sidebar=page->window()->findChild<QPushButton *>(QStringLiteral("btnTheme"));
                              if (sidebar) sidebar->click(); else Theme::appliquer(mode);
                          }
                      });
                      ligneTheme->addWidget(b);
                  }
                  ligneTheme->addStretch(); apparence->addLayout(ligneTheme);
                  auto *bourse=section(QObject::tr("Suivi boursier"),QObject::tr("Utilisez votre clé Twelve Data. Elle reste en mémoire pour cette session et n'est pas enregistrée sur disque. Sans clé, Yahoo Finance est utilisé."));
                  auto *etat=new QLabel(qgetenv("CASHFLOW_TWELVE_DATA_KEY").trimmed().isEmpty()?QObject::tr("Aucune clé configurée"):QObject::tr("Clé configurée pour cette session"),contenu);
                  etat->setWordWrap(true);
                  auto *cle=new QLineEdit(contenu); cle->setEchoMode(QLineEdit::Password); cle->setPlaceholderText(QObject::tr("Saisir une nouvelle clé API"));
                  auto *ligneCle=new QHBoxLayout;
                  auto *appliquer=new QPushButton(QObject::tr("Appliquer"),contenu);
                  auto *oublier=new QPushButton(QObject::tr("Oublier la clé"),contenu);
                  appliquer->setProperty("variant",QStringLiteral("primary"));
                  QObject::connect(appliquer,&QPushButton::clicked,page,[page,cle,etat]{
                      const QString valeur=cle->text().trimmed();
                      if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9_-]+$")).match(valeur).hasMatch()) {
                          QMessageBox::warning(page,QObject::tr("Clé invalide"),QObject::tr("Copiez uniquement la clé personnelle Twelve Data.")); return;
                      }
                      if (!qputenv("CASHFLOW_TWELVE_DATA_KEY",valeur.toLatin1())) {
                          QMessageBox::warning(page,QObject::tr("Erreur"),QObject::tr("Impossible de configurer la clé.")); return;
                      }
                      cle->clear(); etat->setText(QObject::tr("Clé configurée. Ouvrez Bourse puis cliquez sur Actualiser."));
                  });
                  QObject::connect(oublier,&QPushButton::clicked,page,[cle,etat]{ qunsetenv("CASHFLOW_TWELVE_DATA_KEY"); cle->clear(); etat->setText(QObject::tr("Aucune clé configurée")); });
                  ligneCle->addWidget(cle,1); ligneCle->addWidget(appliquer); ligneCle->addWidget(oublier);
                  bourse->addWidget(etat); bourse->addLayout(ligneCle);
                  auto *donnees=section(QObject::tr("Sauvegarde locale"),QObject::tr("Créer une copie cohérente de la base SQLite, y compris les historiques boursiers. Choisissez un nouveau fichier."));
                  auto *sauver=new QPushButton(QObject::tr("Sauvegarder la base SQLite…"),contenu);
                  sauver->setProperty("variant",QStringLiteral("secondary"));
                  QObject::connect(sauver,&QPushButton::clicked,page,[page]{
                      const QString chemin=QFileDialog::getSaveFileName(page,QObject::tr("Sauvegarde SQLite"),QStringLiteral("cashflow-sauvegarde.db"),QObject::tr("Base SQLite (*.db)"),nullptr,QFileDialog::DontConfirmOverwrite);
                      if (chemin.isEmpty()) return;
                      if (QFileInfo::exists(chemin)) { QMessageBox::warning(page,QObject::tr("Fichier existant"),QObject::tr("Choisissez un fichier qui n'existe pas.")); return; }
                      QSqlQuery q(DatabaseManager::instance().database());
                      q.prepare("VACUUM INTO ?"); q.addBindValue(chemin);
                      if (!q.exec()) { QMessageBox::warning(page,QObject::tr("Sauvegarde impossible"),q.lastError().text()); return; }
                      QMessageBox::information(page,QObject::tr("Sauvegarde"),QObject::tr("Copie SQLite créée."));
                  });
                  donnees->addWidget(sauver,0,Qt::AlignLeft);
                  auto *carte = new QFrame(contenu);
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
                  section(QObject::tr("À propos de Ca$hfl00d"),QObject::tr("Application de gestion financière personnelle · Version 1.0 · C++ / Qt / SQLite · Projet académique 2026-2027."));
                  layout->addStretch();
                  return page;
              }, false),
    };
}
