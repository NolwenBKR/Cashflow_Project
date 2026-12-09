#include "SettingsPage.h"

#include "../../dialogs/ResetDialog.h"
#include "../../utils/theme.h"
#include "../../../database/DatabaseManager.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

namespace {

QVBoxLayout *ajouterSection(QWidget *parent,
                            QVBoxLayout *layout,
                            const QString &nom,
                            const QString &description)
{
    auto *carte = new QFrame(parent);
    carte->setProperty("role", QStringLiteral("card"));
    auto *sectionLayout = new QVBoxLayout(carte);
    sectionLayout->setContentsMargins(18, 16, 18, 16);
    sectionLayout->setSpacing(10);

    auto *titre = new QLabel(nom, carte);
    titre->setProperty("role", QStringLiteral("section-title"));
    auto *texte = new QLabel(description, carte);
    texte->setWordWrap(true);
    texte->setProperty("role", QStringLiteral("muted"));

    sectionLayout->addWidget(titre);
    sectionLayout->addWidget(texte);
    layout->addWidget(carte);
    return sectionLayout;
}

} // namespace

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    auto *racine = new QVBoxLayout(this);
    racine->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *contenu = new QWidget;
    scroll->setWidget(contenu);
    racine->addWidget(scroll);

    auto *layout = new QVBoxLayout(contenu);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto *titre = new QLabel(tr("Paramètres"), contenu);
    titre->setProperty("role", QStringLiteral("page-title"));
    auto *intro = new QLabel(
        tr("Gérez vos données locales et les préférences de l’application."), contenu);
    intro->setProperty("role", QStringLiteral("muted"));
    intro->setWordWrap(true);
    layout->addWidget(titre);
    layout->addWidget(intro);

    auto *apparence = ajouterSection(
        contenu, layout, tr("Apparence"),
        tr("Le thème choisi est mémorisé sur cet ordinateur."));
    auto *ligneTheme = new QHBoxLayout;
    for (int i = 0; i < 2; ++i) {
        auto *bouton = new QPushButton(i == 0 ? tr("Clair") : tr("Sombre"), contenu);
        bouton->setProperty("variant", QStringLiteral("secondary"));
        connect(bouton, &QPushButton::clicked, this, [this, i] {
            const Theme::Mode mode = i == 0 ? Theme::Mode::Clair : Theme::Mode::Sombre;
            if (Theme::courant() == mode) {
                return;
            }

            auto *boutonTheme = window()->findChild<QPushButton *>(QStringLiteral("btnTheme"));
            if (boutonTheme) {
                boutonTheme->click();
            } else {
                Theme::appliquer(mode);
            }
        });
        ligneTheme->addWidget(bouton);
    }
    ligneTheme->addStretch();
    apparence->addLayout(ligneTheme);

    auto *bourse = ajouterSection(
        contenu, layout, tr("Suivi boursier"),
        tr("Utilisez votre clé Twelve Data. Elle reste en mémoire pour cette session et "
           "n'est pas enregistrée sur disque. Sans clé, Yahoo Finance est utilisé."));
    auto *etat = new QLabel(
        qgetenv("CASHFLOW_TWELVE_DATA_KEY").trimmed().isEmpty()
            ? tr("Aucune clé configurée")
            : tr("Clé configurée pour cette session"),
        contenu);
    etat->setWordWrap(true);

    auto *cle = new QLineEdit(contenu);
    cle->setEchoMode(QLineEdit::Password);
    cle->setPlaceholderText(tr("Saisir une nouvelle clé API"));

    auto *ligneCle = new QHBoxLayout;
    auto *appliquer = new QPushButton(tr("Appliquer"), contenu);
    auto *oublier = new QPushButton(tr("Oublier la clé"), contenu);
    appliquer->setProperty("variant", QStringLiteral("primary"));
    connect(appliquer, &QPushButton::clicked, this, [this, cle, etat] {
        const QString valeur = cle->text().trimmed();
        if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9_-]+$")).match(valeur).hasMatch()) {
            QMessageBox::warning(this, tr("Clé invalide"),
                                 tr("Copiez uniquement la clé personnelle Twelve Data."));
            return;
        }
        if (!qputenv("CASHFLOW_TWELVE_DATA_KEY", valeur.toLatin1())) {
            QMessageBox::warning(this, tr("Erreur"), tr("Impossible de configurer la clé."));
            return;
        }
        cle->clear();
        etat->setText(tr("Clé configurée. Ouvrez Bourse puis cliquez sur Actualiser."));
    });
    connect(oublier, &QPushButton::clicked, this, [cle, etat] {
        qunsetenv("CASHFLOW_TWELVE_DATA_KEY");
        cle->clear();
        etat->setText(tr("Aucune clé configurée"));
    });
    ligneCle->addWidget(cle, 1);
    ligneCle->addWidget(appliquer);
    ligneCle->addWidget(oublier);
    bourse->addWidget(etat);
    bourse->addLayout(ligneCle);

    auto *donnees = ajouterSection(
        contenu, layout, tr("Sauvegarde locale"),
        tr("Créer une copie cohérente de la base SQLite, y compris les historiques boursiers. "
           "Choisissez un nouveau fichier."));
    auto *sauver = new QPushButton(tr("Sauvegarder la base SQLite…"), contenu);
    sauver->setProperty("variant", QStringLiteral("secondary"));
    connect(sauver, &QPushButton::clicked, this, [this] {
        const QString chemin = QFileDialog::getSaveFileName(
            this, tr("Sauvegarde SQLite"), QStringLiteral("cashflow-sauvegarde.db"),
            tr("Base SQLite (*.db)"), nullptr, QFileDialog::DontConfirmOverwrite);
        if (chemin.isEmpty()) {
            return;
        }
        if (QFileInfo::exists(chemin)) {
            QMessageBox::warning(this, tr("Fichier existant"),
                                 tr("Choisissez un fichier qui n'existe pas."));
            return;
        }

        QSqlQuery query(DatabaseManager::instance().database());
        query.prepare("VACUUM INTO ?");
        query.addBindValue(chemin);
        if (!query.exec()) {
            QMessageBox::warning(this, tr("Sauvegarde impossible"), query.lastError().text());
            return;
        }
        QMessageBox::information(this, tr("Sauvegarde"), tr("Copie SQLite créée."));
    });
    donnees->addWidget(sauver, 0, Qt::AlignLeft);

    auto *carteDanger = new QFrame(contenu);
    carteDanger->setObjectName(QStringLiteral("kpiCard"));
    auto *layoutDanger = new QVBoxLayout(carteDanger);
    layoutDanger->setContentsMargins(18, 18, 18, 18);
    layoutDanger->setSpacing(12);

    auto *titreDanger = new QLabel(tr("Réinitialisation des données"), carteDanger);
    titreDanger->setProperty("role", QStringLiteral("card-title"));
    auto *descriptionDanger = new QLabel(
        tr("Cette action efface les données financières locales. Vérifiez vos sauvegardes avant "
           "de continuer."),
        carteDanger);
    descriptionDanger->setWordWrap(true);
    auto *reinitialiser = new QPushButton(tr("Réinitialiser les données…"), carteDanger);
    reinitialiser->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #B42318; color: white; padding: 10px 16px; "
        "border-radius: 6px; } "
        "QPushButton:hover { background-color: #912018; }"));
    reinitialiser->setCursor(Qt::PointingHandCursor);
    connect(reinitialiser, &QPushButton::clicked, this, [this] {
        ResetDialog::demanderEtReinitialiser(this);
    });

    layoutDanger->addWidget(titreDanger);
    layoutDanger->addWidget(descriptionDanger);
    layoutDanger->addWidget(reinitialiser, 0, Qt::AlignLeft);
    layout->addWidget(carteDanger);

    ajouterSection(contenu, layout, tr("À propos de Ca$hfl00d"),
                   tr("Application de gestion financière personnelle · Version 1.0 · "
                      "C++ / Qt / SQLite · Projet académique 2026-2027."));
    layout->addStretch();
}
