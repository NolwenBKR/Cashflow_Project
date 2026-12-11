#include "SettingsPage.h"

#include "../../dialogs/ResetDialog.h"
#include "../../components/Icon.h"
#include "../../components/PageHeader.h"
#include "../../utils/theme.h"
#include "../../utils/MessageBoxUtils.h"
#include "../../../database/DatabaseManager.h"

#include <QButtonGroup>
#include <QColor>
#include <QCoreApplication>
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
#include <QSettings>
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
    contenu->setProperty("role", QStringLiteral("transparent-content"));
    scroll->setWidget(contenu);
    racine->addWidget(scroll);

    auto *layout = new QVBoxLayout(contenu);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    layout->addWidget(new PageHeader(
        tr("Paramètres"), tr("Gérez vos données locales et les préférences de l’application."),
        contenu));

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

    auto *langue = ajouterSection(
        contenu, layout, tr("Langue"),
        tr("La nouvelle langue sera appliquée après le redémarrage de l’application."));
    auto *ligneLangue = new QHBoxLayout;
    auto *groupeLangues = new QButtonGroup(contenu);
    groupeLangues->setExclusive(true);
    auto *francais = new QPushButton(
        tr("Français"), contenu);
    auto *anglais = new QPushButton(
        tr("Anglais"), contenu);
    const QSize tailleDrapeau(24, 18);
    const QColor couleurIcone(QStringLiteral("#13201F"));
    francais->setIcon(Icon::createQIcon(QStringLiteral("fr"), couleurIcone, tailleDrapeau));
    anglais->setIcon(Icon::createQIcon(QStringLiteral("gb"), couleurIcone, tailleDrapeau));
    francais->setIconSize(tailleDrapeau);
    anglais->setIconSize(tailleDrapeau);
    francais->setCheckable(true);
    anglais->setCheckable(true);
    groupeLangues->addButton(francais);
    groupeLangues->addButton(anglais);

    QSettings reglages;
    const QString langueCourante =
        reglages.value(QStringLiteral("language"), QStringLiteral("en")).toString();
    const bool francaisSelectionne = langueCourante == QLatin1String("fr");
    francais->setChecked(francaisSelectionne);
    anglais->setChecked(!francaisSelectionne);
    francais->setProperty("variant",
                          francaisSelectionne ? QStringLiteral("primary")
                                              : QStringLiteral("secondary"));
    anglais->setProperty("variant",
                         francaisSelectionne ? QStringLiteral("secondary")
                                             : QStringLiteral("primary"));

    const auto changerLangue = [this, francais, anglais, langueCourante](QPushButton *choix) {
        const QString langue = choix == francais ? QStringLiteral("fr") : QStringLiteral("en");
        if (langue == langueCourante) {
            return;
        }

        const QMessageBox::StandardButton confirmation = MessageBoxUtils::question(
            this, tr("Redémarrage nécessaire"),
            tr("L’application va devoir redémarrer pour appliquer la nouvelle langue. "
               "Voulez-vous redémarrer maintenant ?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (confirmation != QMessageBox::Yes) {
            francais->setChecked(langueCourante == QLatin1String("fr"));
            anglais->setChecked(langueCourante != QLatin1String("fr"));
            return;
        }

        QSettings reglages;
        reglages.setValue(QStringLiteral("language"), langue);
        reglages.sync();
        if (reglages.status() != QSettings::NoError) {
            QMessageBox::warning(this, tr("Erreur"),
                                 tr("Impossible d’enregistrer la préférence de langue."));
            francais->setChecked(langueCourante == QLatin1String("fr"));
            anglais->setChecked(langueCourante != QLatin1String("fr"));
            return;
        }

        QCoreApplication::instance()->setProperty("restartRequested", true);
        QCoreApplication::quit();
    };
    connect(francais, &QPushButton::clicked, this,
            [changerLangue, francais] { changerLangue(francais); });
    connect(anglais, &QPushButton::clicked, this,
            [changerLangue, anglais] { changerLangue(anglais); });
    ligneLangue->addWidget(francais);
    ligneLangue->addWidget(anglais);
    ligneLangue->addStretch();
    langue->addLayout(ligneLangue);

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
