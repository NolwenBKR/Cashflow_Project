#include "ImportExportPage.h"

#include "../../utils/Formatage.h"
#include "../../components/Icon.h"
#include "../../components/PageHeader.h"
#include "../../../core/services/DataNotifier.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>

ImportExportPage::ImportExportPage(QWidget *parent)
    : QWidget(parent)
{
    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(24, 24, 24, 24);
    page->setSpacing(18);

    page->addWidget(new PageHeader(
        tr("Import / Export"),
        tr("Importez ou exportez des transactions et leurs étiquettes au format CSV, JSON ou XML."), this));

    auto *colonnes = new QHBoxLayout;
    colonnes->setSpacing(16);

    // ---------- Carte Export ----------
    auto *blocExport = new QFrame(this);
    blocExport->setProperty("role", QStringLiteral("card"));
    blocExport->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    auto *dispositionExport = new QVBoxLayout(blocExport);
    dispositionExport->setSpacing(14);

    auto *titreExport = new QLabel(tr("Exporter"), blocExport);
    titreExport->setProperty("role", QStringLiteral("section-title"));
    dispositionExport->addWidget(titreExport);

    auto *descriptionExport = new QLabel(
        tr("Enregistrez les transactions et leurs étiquettes dans un fichier."), blocExport);
    descriptionExport->setProperty("role", QStringLiteral("muted-small"));
    descriptionExport->setWordWrap(true);
    dispositionExport->addWidget(descriptionExport);

    auto *labelFormat = new QLabel(tr("Format"), blocExport);
    labelFormat->setProperty("role", QStringLiteral("field-label"));
    dispositionExport->addWidget(labelFormat);

    m_formatExport = new QComboBox(blocExport);
    m_formatExport->addItem(tr("CSV (tableur, Excel)"), static_cast<int>(ImportExportService::Format::Csv));
    m_formatExport->addItem(tr("JSON"), static_cast<int>(ImportExportService::Format::Json));
    m_formatExport->addItem(tr("XML"), static_cast<int>(ImportExportService::Format::Xml));

    dispositionExport->addWidget(m_formatExport);

    const QDate aujourdhui = QDate::currentDate();
    m_debut = new QDateEdit(QDate(aujourdhui.year(), 1, 1), blocExport);
    m_fin = new QDateEdit(aujourdhui, blocExport);
    for (QDateEdit *champ : {m_debut, m_fin}) {
        champ->setCalendarPopup(true);
        champ->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        champ->setMinimumHeight(36);
    }

    auto *dates = new QHBoxLayout;
    dates->setSpacing(10);
    auto *champDebut = new QVBoxLayout;
    auto *labelDebut = new QLabel(tr("Du"), blocExport);
    labelDebut->setProperty("role", QStringLiteral("field-label"));
    champDebut->addWidget(labelDebut);
    champDebut->addWidget(m_debut);
    auto *champFin = new QVBoxLayout;
    auto *labelFin = new QLabel(tr("Au"), blocExport);
    labelFin->setProperty("role", QStringLiteral("field-label"));
    champFin->addWidget(labelFin);
    champFin->addWidget(m_fin);
    dates->addLayout(champDebut);
    dates->addLayout(champFin);
    dispositionExport->addLayout(dates);

    auto *boutonExporter = new QPushButton(tr("Exporter…"), blocExport);
    boutonExporter->setProperty("variant", QStringLiteral("primary"));
    boutonExporter->setMinimumHeight(40);
    boutonExporter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    Icon::setThemedButtonIcon(boutonExporter, QStringLiteral("arrow-down-to-line"),
                              QSize(16, 16));
    dispositionExport->addWidget(boutonExporter);
    dispositionExport->addStretch();

    // ---------- Carte Import ----------
    auto *blocImport = new QFrame(this);
    blocImport->setProperty("role", QStringLiteral("card"));
    blocImport->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    auto *dispositionImport = new QVBoxLayout(blocImport);
    dispositionImport->setSpacing(8);

    auto *titreImport = new QLabel(tr("Importer"), blocImport);
    titreImport->setProperty("role", QStringLiteral("section-title"));
    dispositionImport->addWidget(titreImport);

    auto *descriptionImport = new QLabel(
        tr("Prévisualisez les lignes. Les étiquettes manquantes seront créées automatiquement. "
           "Pour un compte inconnu, choisissez de le créer en type « Autre » (solde initial 0 FCFA) "
           "ou d’ignorer la ligne."),
        blocImport);
    descriptionImport->setProperty("role", QStringLiteral("muted-small"));
    descriptionImport->setWordWrap(true);
    dispositionImport->addWidget(descriptionImport);

    auto *zoneFichier = new QFrame(blocImport);
    zoneFichier->setObjectName(QStringLiteral("ieFileZone"));
    auto *contenuZone = new QVBoxLayout(zoneFichier);
    contenuZone->setContentsMargins(10, 10, 10, 10);
    contenuZone->setSpacing(4);

    auto *iconeImport = new Icon(QStringLiteral("database"), QSize(22, 22), zoneFichier);
    iconeImport->setAccessibleName(tr("Importer des données"));
    auto *texteZone = new QLabel(tr("Choisissez un fichier à prévisualiser"), zoneFichier);
    texteZone->setAlignment(Qt::AlignCenter);
    texteZone->setProperty("role", QStringLiteral("section-title"));
    auto *formatsPrisEnCharge = new QLabel(tr("CSV, JSON ou XML"), zoneFichier);
    formatsPrisEnCharge->setAlignment(Qt::AlignCenter);
    formatsPrisEnCharge->setProperty("role", QStringLiteral("muted-small"));

    auto *boutonChoisir = new QPushButton(tr("Choisir un fichier…"), zoneFichier);
    boutonChoisir->setProperty("variant", QStringLiteral("secondary"));
    boutonChoisir->setMinimumHeight(36);
    contenuZone->addWidget(iconeImport, 0, Qt::AlignHCenter);
    contenuZone->addWidget(texteZone);
    contenuZone->addWidget(formatsPrisEnCharge);
    contenuZone->addWidget(boutonChoisir, 0, Qt::AlignHCenter);
    dispositionImport->addWidget(zoneFichier);

    m_fichierChoisi = new QLabel(tr("Aucun fichier sélectionné"), blocImport);
    m_fichierChoisi->setWordWrap(true);
    m_fichierChoisi->setProperty("role", QStringLiteral("muted-small"));
    dispositionImport->addWidget(m_fichierChoisi);

    auto *enteteApercu = new QHBoxLayout;
    auto *titreApercu = new QLabel(tr("Aperçu des transactions"), blocImport);
    titreApercu->setProperty("role", QStringLiteral("section-title"));
    m_resumeApercu = new QLabel(tr("Choisissez un fichier pour commencer."), blocImport);
    m_resumeApercu->setProperty("role", QStringLiteral("muted-small"));
    m_resumeApercu->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    enteteApercu->addWidget(titreApercu);
    enteteApercu->addStretch();
    enteteApercu->addWidget(m_resumeApercu);
    dispositionImport->addLayout(enteteApercu);

    m_apercu = new QTableWidget(0, 9, blocImport);
    m_apercu->setHorizontalHeaderLabels({tr("Statut"), tr("Ligne"), tr("Date"), tr("Nom"),
                                         tr("Montant"), tr("Type"), tr("Compte"), tr("Catégorie"),
                                         tr("Étiquettes")});
    m_apercu->setProperty("role", QStringLiteral("card-table"));
    m_apercu->setShowGrid(false);
    m_apercu->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_apercu->setSelectionMode(QAbstractItemView::NoSelection);
    m_apercu->setMinimumHeight(170);
    m_apercu->setMaximumHeight(205);
    m_apercu->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_apercu->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_apercu->horizontalHeader()->resizeSection(0, 150);
    m_apercu->horizontalHeader()->resizeSection(1, 48);
    m_apercu->horizontalHeader()->resizeSection(2, 88);
    m_apercu->horizontalHeader()->resizeSection(4, 95);
    m_apercu->horizontalHeader()->resizeSection(5, 85);
    m_apercu->horizontalHeader()->resizeSection(6, 90);
    m_apercu->horizontalHeader()->resizeSection(7, 100);
    m_apercu->horizontalHeader()->resizeSection(8, 120);
    m_apercu->verticalHeader()->setVisible(false);
    m_apercu->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dispositionImport->addWidget(m_apercu, 1);

    m_choixCompte = new QComboBox(blocImport);
    m_choixCompte->addItem(tr("Le créer automatiquement"),
                           static_cast<int>(ImportExportService::CompteInconnu::Creer));
    m_choixCompte->addItem(tr("Ignorer la ligne"),
                           static_cast<int>(ImportExportService::CompteInconnu::Ignorer));

    m_choixCategorie = new QComboBox(blocImport);
    m_choixCategorie->addItem(tr("La créer automatiquement"),
                              static_cast<int>(ImportExportService::CategorieInconnue::Creer));
    m_choixCategorie->addItem(tr("Utiliser « Autre »"),
                              static_cast<int>(ImportExportService::CategorieInconnue::UtiliserAutre));
    m_choixCategorie->addItem(tr("Ignorer la ligne"),
                              static_cast<int>(ImportExportService::CategorieInconnue::Ignorer));

    m_boutonImporter = new QPushButton(tr("Importer"), blocImport);
    m_boutonImporter->setProperty("variant", QStringLiteral("primary"));
    m_boutonImporter->setMinimumHeight(40);
    m_boutonImporter->setEnabled(false);
    Icon::setThemedButtonIcon(m_boutonImporter, QStringLiteral("arrow-down-to-line"),
                              QSize(16, 16));

    auto *labelCompte = new QLabel(tr("Si un compte est inconnu"), blocImport);
    labelCompte->setProperty("role", QStringLiteral("field-label"));
    dispositionImport->addWidget(labelCompte);
    dispositionImport->addWidget(m_choixCompte);

    auto *labelCategorie = new QLabel(tr("Si une catégorie est inconnue"), blocImport);
    labelCategorie->setProperty("role", QStringLiteral("field-label"));
    dispositionImport->addWidget(labelCategorie);
    dispositionImport->addWidget(m_choixCategorie);
    dispositionImport->addWidget(m_boutonImporter);

    colonnes->addWidget(blocExport, 7);
    colonnes->addWidget(blocImport, 10);
    page->addLayout(colonnes, 1);

    connect(boutonExporter, &QPushButton::clicked, this, &ImportExportPage::exporter);
    connect(boutonChoisir, &QPushButton::clicked, this, &ImportExportPage::choisirFichierAImporter);
    connect(m_boutonImporter, &QPushButton::clicked, this, &ImportExportPage::importer);
    connect(m_choixCategorie, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ImportExportPage::afficherApercu);
    connect(m_choixCompte, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ImportExportPage::afficherApercu);
    afficherApercu();
}

void ImportExportPage::exporter()
{
    if (m_debut->date() > m_fin->date()) {
        QMessageBox::warning(this, tr("Période invalide"), tr("La date de début est après la date de fin."));
        return;
    }

    const auto format = static_cast<ImportExportService::Format>(m_formatExport->currentData().toInt());
    const QString extension = ImportExportService::extension(format);
    const QString nomPropose = QDir::homePath() + QStringLiteral("/transactions_%1.%2")
                                                      .arg(QDate::currentDate().toString(Qt::ISODate), extension);

    const QString chemin = QFileDialog::getSaveFileName(
        this, tr("Exporter les transactions"), nomPropose,
        tr("Fichier %1 (*.%2)").arg(extension.toUpper(), extension));
    if (chemin.isEmpty()) {
        return;   // l'utilisateur a annule
    }

    QString erreur;
    const int nombre = m_service.exporterTransactions(chemin, format, m_debut->date(), m_fin->date(), &erreur);
    if (nombre < 0) {
        QMessageBox::critical(this, tr("Erreur"), erreur);
        return;
    }

    QMessageBox::information(this, tr("Export terminé"),
                             tr("%n transaction(s) exportée(s) dans :\n%1", nullptr, nombre).arg(chemin));
}

void ImportExportPage::choisirFichierAImporter()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, tr("Importer des transactions"), QDir::homePath(),
        tr("Fichiers de données (*.csv *.json *.xml)"));
    if (chemin.isEmpty()) {
        return;
    }

    QString erreur;
    m_lignes = m_service.lireFichier(chemin, &erreur);
    if (!erreur.isEmpty()) {
        m_lignes.clear();
        QMessageBox::critical(this, tr("Fichier illisible"), erreur);
    }

    m_fichierChoisi->setText(tr("%1 · %n ligne(s) lue(s)", nullptr, m_lignes.size())
                                 .arg(QFileInfo(chemin).fileName()));
    afficherApercu();
}

void ImportExportPage::afficherApercu()
{
    const auto choixCategorie = choixCategorieInconnue();
    const auto choixCompte = choixCompteInconnu();
    m_apercu->clearSpans();

    if (m_lignes.isEmpty()) {
        m_apercu->setRowCount(1);
        auto *vide = new QTableWidgetItem(tr("Aucune donnée à prévisualiser."));
        vide->setTextAlignment(Qt::AlignCenter);
        vide->setFlags(Qt::ItemIsEnabled);
        m_apercu->setItem(0, 0, vide);
        m_apercu->setSpan(0, 0, 1, m_apercu->columnCount());
        m_apercu->setRowHeight(0, 130);
        m_resumeApercu->setText(tr("Choisissez un fichier pour commencer."));
        m_boutonImporter->setText(tr("Importer"));
        m_boutonImporter->setEnabled(false);
        return;
    }

    m_apercu->setRowCount(m_lignes.size());

    int aImporter = 0;
    int ignorees = 0;
    int erreurs = 0;
    for (int i = 0; i < m_lignes.size(); ++i) {
        m_apercu->setRowHeight(i, m_apercu->verticalHeader()->defaultSectionSize());
        const LigneImport &ligne = m_lignes.at(i);

        QString statut;
        if (!ligne.estValide()) {
            statut = tr("Erreur : %1").arg(ligne.erreur);
            ++erreurs;
        } else if ((ligne.compteInconnu && choixCompte == ImportExportService::CompteInconnu::Ignorer)
                   || (ligne.categorieInconnue
                       && choixCategorie == ImportExportService::CategorieInconnue::Ignorer)) {
            QStringList raisons;
            if (ligne.compteInconnu && choixCompte == ImportExportService::CompteInconnu::Ignorer) {
                raisons.append(tr("compte inconnu"));
            }
            if (ligne.categorieInconnue
                && choixCategorie == ImportExportService::CategorieInconnue::Ignorer) {
                raisons.append(tr("catégorie inconnue"));
            }
            statut = tr("Ignorée (%1)").arg(raisons.join(tr(", ")));
            ++ignorees;
        } else if (ligne.compteInconnu || ligne.categorieInconnue) {
            QStringList actions;
            if (ligne.compteInconnu) {
                actions.append(tr("compte à créer"));
            }
            if (ligne.categorieInconnue) {
                actions.append(choixCategorie == ImportExportService::CategorieInconnue::Creer
                                   ? tr("catégorie créée") : tr("catégorie « Autre »"));
            }
            statut = tr("OK (%1)").arg(actions.join(tr(", ")));
            ++aImporter;
        } else {
            statut = tr("OK");
            ++aImporter;
        }

        auto *celluleStatut = new QTableWidgetItem(statut);
        m_apercu->setItem(i, 0, celluleStatut);
        m_apercu->setItem(i, 1, new QTableWidgetItem(QString::number(ligne.numero)));
        m_apercu->setItem(i, 2, new QTableWidgetItem(ligne.date.toString(QStringLiteral("dd/MM/yyyy"))));
        m_apercu->setItem(i, 3, new QTableWidgetItem(ligne.nom));
        auto *montant = new QTableWidgetItem(Formatage::montant(ligne.montant));
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_apercu->setItem(i, 4, montant);
        m_apercu->setItem(i, 5, new QTableWidgetItem(ligne.type));
        m_apercu->setItem(i, 6, new QTableWidgetItem(ligne.compte));
        m_apercu->setItem(i, 7, new QTableWidgetItem(ligne.categorie));
        m_apercu->setItem(i, 8, new QTableWidgetItem(ligne.etiquettes.join(QStringLiteral(", "))));
    }

    m_resumeApercu->setText(tr("%1 à importer · %2 ignorées · %3 erreurs")
                                .arg(aImporter).arg(ignorees).arg(erreurs));
    m_boutonImporter->setText(tr("Importer jusqu’à %n transaction(s)", nullptr, aImporter));
    m_boutonImporter->setEnabled(aImporter > 0);
}

void ImportExportPage::importer()
{
    QString erreur;
    int doublons = 0;
    const int nombre = m_service.importer(m_lignes, choixCategorieInconnue(),
                                          choixCompteInconnu(), &erreur, &doublons);
    if (nombre < 0) {
        QMessageBox::critical(this, tr("Import annulé"),
                              tr("Rien n'a été importé.\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();   // les autres ecrans se mettent a jour
    QMessageBox::information(this, tr("Import terminé"),
                             tr("%1 transaction(s) importée(s).\n%2 doublon(s) probable(s) ignoré(s).")
                                 .arg(nombre).arg(doublons));

    m_lignes.clear();
    m_fichierChoisi->setText(tr("Aucun fichier sélectionné"));
    afficherApercu();
}

ImportExportService::CategorieInconnue ImportExportPage::choixCategorieInconnue() const
{
    return static_cast<ImportExportService::CategorieInconnue>(m_choixCategorie->currentData().toInt());
}

ImportExportService::CompteInconnu ImportExportPage::choixCompteInconnu() const
{
    return static_cast<ImportExportService::CompteInconnu>(m_choixCompte->currentData().toInt());
}
