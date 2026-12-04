#include "importexportpage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QDateEdit>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QFrame>

namespace {

// Carte blanche arrondie avec un layout vertical
QFrame *makeCard(QVBoxLayout *&layout)
{
    auto *f = new QFrame;
    f->setObjectName("carte");
    layout = new QVBoxLayout(f);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    return f;
}

void setupTable(QTableWidget *t, int rowHeight)
{
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(rowHeight);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setShowGrid(false);
}

} // namespace

ImportExportPage::ImportExportPage(QWidget *parent) : QWidget(parent)
{
    setObjectName("importPage");
    setAttribute(Qt::WA_StyledBackground, true);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(14);

    // ----- Titre -----
    auto *titre = new QLabel("Import / Export");
    titre->setObjectName("titre");
    auto *sousTitre = new QLabel("Échangez vos données au format CSV, JSON ou XML.");
    sousTitre->setObjectName("muted");
    principal->addWidget(titre);
    principal->addWidget(sousTitre);

    auto *colonnes = new QHBoxLayout;
    colonnes->setSpacing(14);

    // =========================== EXPORT ===========================
    QVBoxLayout *exp = nullptr;
    QFrame *carteExport = makeCard(exp);

    auto *expTitre = new QLabel("Exporter");
    expTitre->setObjectName("sousTitre");
    exp->addWidget(expTitre);

    auto *donneesLabel = new QLabel("Données à exporter");
    donneesLabel->setObjectName("gras");
    exp->addWidget(donneesLabel);

    const QStringList donnees = {"Transactions", "Comptes",
                                 "Catégories et étiquettes", "Budgets", "Récurrences"};
    for (int i = 0; i < donnees.size(); ++i) {
        auto *c = new QCheckBox(donnees[i]);
        c->setChecked(i < 4);
        exp->addWidget(c);
    }

    auto *formatLabel = new QLabel("Format");
    formatLabel->setObjectName("gras");
    exp->addWidget(formatLabel);

    auto *groupeFormat = new QButtonGroup(this);
    const QStringList formats = {"CSV  ·  Tableur (Excel)",
                                 "JSON  ·  Échange entre apps",
                                 "XML  ·  Format structuré"};
    for (int i = 0; i < formats.size(); ++i) {
        auto *r = new QRadioButton(formats[i]);
        r->setObjectName("format");
        groupeFormat->addButton(r, i);
        if (i == 0) r->setChecked(true);
        exp->addWidget(r);
    }

    auto *dates = new QHBoxLayout;
    auto *colDu = new QVBoxLayout;
    auto *colAu = new QVBoxLayout;
    auto *du = new QDateEdit(QDate(2026, 1, 1));
    auto *au = new QDateEdit(QDate(2026, 11, 22));
    for (QDateEdit *d : {du, au}) {
        d->setDisplayFormat("dd/MM/yyyy");
        d->setCalendarPopup(true);
    }
    colDu->addWidget(new QLabel("Du"));
    colDu->addWidget(du);
    colAu->addWidget(new QLabel("Au"));
    colAu->addWidget(au);
    dates->addLayout(colDu);
    dates->addLayout(colAu);
    exp->addLayout(dates);

    auto *btnExporter = new QPushButton("Exporter...");
    btnExporter->setObjectName("btnPrimaire");
    exp->addWidget(btnExporter);
    exp->addStretch();

    colonnes->addWidget(carteExport, 2);

    // =========================== IMPORT ===========================
    QVBoxLayout *imp = nullptr;
    QFrame *carteImport = makeCard(imp);

    auto *impTitre = new QLabel("Importer");
    impTitre->setObjectName("sousTitre");
    imp->addWidget(impTitre);

    // Zone de dépôt
    auto *zone = new QFrame;
    zone->setObjectName("zoneDepot");
    auto *zoneLayout = new QVBoxLayout(zone);
    zoneLayout->setContentsMargins(16, 18, 16, 18);
    zoneLayout->setSpacing(6);
    auto *zoneTexte = new QLabel("Déposez un fichier CSV, JSON ou XML ici");
    zoneTexte->setObjectName("gras");
    zoneTexte->setAlignment(Qt::AlignCenter);
    auto *zoneOu = new QLabel("ou");
    zoneOu->setObjectName("muted");
    zoneOu->setAlignment(Qt::AlignCenter);
    auto *btnChoisir = new QPushButton("Choisir un fichier...");
    btnChoisir->setObjectName("btnSecondaire");
    zoneLayout->addWidget(zoneTexte);
    zoneLayout->addWidget(zoneOu);
    zoneLayout->addWidget(btnChoisir, 0, Qt::AlignHCenter);
    imp->addWidget(zone);

    auto *fichier = new QLabel(
        "<b>releve_decembre.csv</b> · format détecté : CSV · 24 lignes");
    imp->addWidget(fichier);

    // Aperçu
    auto *apercu = new QTableWidget(0, 5);
    apercu->setHorizontalHeaderLabels({"", "DATE", "DESCRIPTION", "CATÉGORIE", "MONTANT"});
    setupTable(apercu, 36);
    apercu->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    apercu->horizontalHeader()->resizeSection(0, 36);
    apercu->setFixedHeight(36 * 4 + 34);

    struct Ligne { QString date, desc, cat, montant; bool ok; };
    const QList<Ligne> lignes = {
        {"02/12/2026", "Courses supermarché", "Alimentation", "- 15 000 FCFA", true},
        {"03/12/2026", "Taxi-moto",           "Transport",    "- 1 000 FCFA",  true},
        {"04/12/2026", "Cadeau anniversaire", "Divers (inconnue)", "- 10 000 FCFA", false},
        {"05/12/2026", "Salaire décembre",    "Salaire",      "+ 335 000 FCFA", true}
    };
    for (const Ligne &l : lignes) {
        const int r = apercu->rowCount();
        apercu->insertRow(r);

        auto *etat = new QTableWidgetItem(l.ok ? "✓" : "⚠");
        etat->setTextAlignment(Qt::AlignCenter);
        etat->setForeground(QColor(l.ok ? "#0F766E" : "#B91C1C"));
        apercu->setItem(r, 0, etat);

        apercu->setItem(r, 1, new QTableWidgetItem(l.date));
        apercu->setItem(r, 2, new QTableWidgetItem(l.desc));

        auto *cat = new QTableWidgetItem(l.cat);
        if (!l.ok) {
            cat->setForeground(QColor("#B91C1C"));
            QFont f = cat->font();
            f.setBold(true);
            cat->setFont(f);
        }
        apercu->setItem(r, 3, cat);

        auto *mt = new QTableWidgetItem(l.montant);
        mt->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        mt->setForeground(QColor(l.montant.startsWith("+") ? "#0F766E" : "#B91C1C"));
        apercu->setItem(r, 4, mt);
    }
    imp->addWidget(apercu);

    // Erreur
    auto *erreur = new QLabel("1 ligne en erreur : catégorie « Divers » inconnue (ligne 3).");
    erreur->setObjectName("erreur");
    erreur->setWordWrap(true);
    imp->addWidget(erreur);

    // Catégorie inconnue
    auto *inconnueLabel = new QLabel("Si une catégorie est inconnue");
    inconnueLabel->setObjectName("gras");
    imp->addWidget(inconnueLabel);
    auto *choix = new QComboBox;
    choix->addItems({"La créer automatiquement", "Ignorer la ligne",
                     "L'affecter à « Divers »"});
    imp->addWidget(choix);

    imp->addStretch();

    auto *boutons = new QHBoxLayout;
    boutons->addStretch();
    auto *btnAnnuler = new QPushButton("Annuler");
    btnAnnuler->setObjectName("btnSecondaire");
    auto *btnImporter = new QPushButton("✓ Importer 24 transactions");
    btnImporter->setObjectName("btnPrimaire");
    boutons->addWidget(btnAnnuler);
    boutons->addWidget(btnImporter);
    imp->addLayout(boutons);

    colonnes->addWidget(carteImport, 3);
    principal->addLayout(colonnes, 1);

    // =========================== HISTORIQUE ===========================
    QVBoxLayout *his = nullptr;
    QFrame *carteHisto = makeCard(his);
    auto *hisTitre = new QLabel("Historique");
    hisTitre->setObjectName("sousTitre");
    his->addWidget(hisTitre);

    auto *histo = new QTableWidget(0, 4);
    histo->setHorizontalHeaderLabels({"DATE", "OPÉRATION", "FICHIER", "CONTENU"});
    setupTable(histo, 32);
    histo->setFixedHeight(32 * 3 + 34);

    const QList<QStringList> hist = {
        {"22/11/2026 14:10", "Export", "transactions_2026.csv", "186 lignes"},
        {"15/11/2026 09:42", "Import", "releve_octobre.json", "41 lignes"},
        {"01/11/2026 20:05", "Export", "sauvegarde_complete.xml", "312 éléments"}
    };
    for (const QStringList &h : hist) {
        const int r = histo->rowCount();
        histo->insertRow(r);
        for (int c = 0; c < h.size(); ++c)
            histo->setItem(r, c, new QTableWidgetItem(h[c]));
    }
    his->addWidget(histo);
    principal->addWidget(carteHisto);

    // =========================== STYLE ===========================
    setStyleSheet(R"CSS(
QWidget#importPage { background:#F4F6F5; }
QWidget { color:#14201D; font-size:14px; }
QLabel { background:transparent; }
QLabel#titre { font-size:24px; font-weight:bold; }
QLabel#sousTitre { font-size:16px; font-weight:bold; }
QLabel#gras { font-weight:bold; }
QLabel#muted { color:#6B7A75; font-size:13px; }
QLabel#erreur { background:#FDECEC; color:#B91C1C; border-radius:8px; padding:8px 10px; }
QFrame#carte { background:white; border:1px solid #E1E7E4; border-radius:12px; }
QFrame#zoneDepot { background:white; border:2px dashed #C9D6D2; border-radius:12px; }
QCheckBox, QRadioButton { background:transparent; spacing:8px; }
QRadioButton#format { border:1px solid #D5DDDA; border-radius:8px; padding:8px 10px; }
QRadioButton#format:checked { border:2px solid #0F766E; background:#F1F8F6; }
QDateEdit, QComboBox { background:white; border:1px solid #D5DDDA;
    border-radius:8px; padding:7px 10px; }
QPushButton#btnPrimaire { background:#0F766E; color:white; border:none;
    border-radius:8px; padding:10px 16px; font-weight:bold; }
QPushButton#btnPrimaire:hover { background:#115E59; }
QPushButton#btnSecondaire { background:white; color:#14201D; border:1px solid #D5DDDA;
    border-radius:8px; padding:8px 14px; font-weight:bold; }
QPushButton#btnSecondaire:hover { background:#EEF2F0; }
QTableWidget { background:white; border:none; }
QTableWidget::item { border-bottom:1px solid #EEF2F0; padding:4px; }
QHeaderView::section { background:white; color:#6B7A75; border:none;
    border-bottom:1px solid #E1E7E4; padding:6px; font-size:12px; font-weight:bold; }
)CSS");
}
