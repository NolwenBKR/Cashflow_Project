#include "boursepage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QButtonGroup>
#include <QTableWidget>
#include <QHeaderView>
#include <QFrame>
#include <QPainter>
#include <QPainterPath>
#include <QVector>
#include <algorithm>
#include <cmath>

namespace {

// Courbe dessinée à la main : grand graphique ou mini-courbe (sparkline)
class LineWidget : public QWidget
{
public:
    LineWidget(const QVector<double> &data, const QColor &color,
               bool detailed, QWidget *parent = nullptr)
        : QWidget(parent), m_data(data), m_color(color), m_detailed(detailed)
    {
        if (detailed) setMinimumHeight(230);
        else setFixedSize(100, 32);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const int n = m_data.size();
        if (n < 2) return;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        double mn = *std::min_element(m_data.begin(), m_data.end());
        double mx = *std::max_element(m_data.begin(), m_data.end());
        int left = 3, right = 3, top = 3, bottom = 3;

        if (m_detailed) {
            mn = std::floor(mn / 5.0) * 5.0;
            mx = std::ceil(mx / 5.0) * 5.0;
            left = 40; right = 10; top = 10; bottom = 26;
        }
        if (mx - mn < 1e-9) { mx += 1; mn -= 1; }

        const double w = width() - left - right;
        const double h = height() - top - bottom;
        auto X = [&](int i) { return left + w * i / (n - 1); };
        auto Y = [&](double v) { return top + h * (mx - v) / (mx - mn); };

        if (m_detailed) {
            for (double v = mn; v <= mx + 0.001; v += 5.0) {
                p.setPen(QColor("#E6ECE9"));
                p.drawLine(QPointF(left, Y(v)), QPointF(left + w, Y(v)));
                p.setPen(QColor("#6B7A75"));
                p.drawText(QRectF(0, Y(v) - 8, left - 6, 16),
                           Qt::AlignRight | Qt::AlignVCenter,
                           QString::number(int(v)));
            }
            const QStringList dates = {"23 oct.", "2 nov.", "12 nov.", "21 nov."};
            p.setPen(QColor("#6B7A75"));
            for (int k = 0; k < dates.size(); ++k) {
                double x = left + w * k / (dates.size() - 1);
                p.drawText(QRectF(x - 30, top + h + 6, 60, 16),
                           Qt::AlignCenter, dates[k]);
            }
        }

        QPainterPath line;
        line.moveTo(X(0), Y(m_data[0]));
        for (int i = 1; i < n; ++i)
            line.lineTo(X(i), Y(m_data[i]));

        if (m_detailed) {
            QPainterPath area = line;
            area.lineTo(X(n - 1), top + h);
            area.lineTo(X(0), top + h);
            area.closeSubpath();
            QColor fill = m_color;
            fill.setAlpha(30);
            p.fillPath(area, fill);
        }

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(m_color, m_detailed ? 2.0 : 1.6));
        p.drawPath(line);
    }

private:
    QVector<double> m_data;
    QColor m_color;
    bool m_detailed;
};

QFrame *makeStat(const QString &label, const QString &value)
{
    auto *f = new QFrame;
    f->setObjectName("stat");
    auto *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 8, 12, 8);
    l->setSpacing(2);
    auto *a = new QLabel(label);
    a->setObjectName("statLabel");
    auto *b = new QLabel(value);
    b->setObjectName("statValue");
    l->addWidget(a);
    l->addWidget(b);
    return f;
}

} // namespace

BoursePage::BoursePage(QWidget *parent) : QWidget(parent)
{
    setObjectName("boursePage");
    setAttribute(Qt::WA_StyledBackground, true);

    const QColor vert("#0F766E");
    const QColor rouge("#B91C1C");

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(14);

    // ----- En-tête : titre + recherche -----
    auto *entete = new QHBoxLayout;
    auto *blocTitre = new QVBoxLayout;
    auto *titre = new QLabel("Suivi boursier");
    titre->setObjectName("titre");
    auto *sousTitre = new QLabel("Suivez l'évolution de vos actions favorites.");
    sousTitre->setObjectName("muted");
    blocTitre->addWidget(titre);
    blocTitre->addWidget(sousTitre);
    entete->addLayout(blocTitre);
    entete->addStretch();

    auto *recherche = new QLineEdit;
    recherche->setPlaceholderText("Symbole, ex. AAPL");
    recherche->setFixedWidth(220);
    auto *btnAjouter = new QPushButton("+ Ajouter");
    btnAjouter->setObjectName("btnPrimaire");
    entete->addWidget(recherche);
    entete->addWidget(btnAjouter);
    principal->addLayout(entete);

    // ----- Dernière mise à jour -----
    auto *ligneMaj = new QHBoxLayout;
    auto *maj = new QLabel("Dernière mise à jour : 22/11/2026 à 15:30 · Source : Alpha Vantage");
    maj->setObjectName("muted");
    auto *btnActualiser = new QPushButton("Actualiser");
    btnActualiser->setObjectName("btnSecondaire");
    ligneMaj->addWidget(maj);
    ligneMaj->addWidget(btnActualiser);
    ligneMaj->addStretch();
    principal->addLayout(ligneMaj);

    // ----- Bandeau hors ligne -----
    auto *alerte = new QFrame;
    alerte->setObjectName("alerte");
    auto *alerteLayout = new QHBoxLayout(alerte);
    auto *alerteTexte = new QLabel(
        "<b>Exemple d'état hors ligne :</b> pas de connexion, affichage des "
        "derniers cours enregistrés (21/11/2026 18:00).");
    alerteTexte->setWordWrap(true);
    auto *btnReessayer = new QPushButton("Réessayer");
    btnReessayer->setObjectName("btnSecondaire");
    alerteLayout->addWidget(alerteTexte, 1);
    alerteLayout->addWidget(btnReessayer);
    principal->addWidget(alerte);

    // ----- Carte : liste de suivi -----
    auto *carteListe = new QFrame;
    carteListe->setObjectName("carte");
    auto *listeLayout = new QVBoxLayout(carteListe);
    auto *listeEntete = new QHBoxLayout;
    auto *listeTitre = new QLabel("Liste de suivi");
    listeTitre->setObjectName("sousTitre");
    auto *fictif = new QLabel("Valeurs fictives pour la maquette");
    fictif->setObjectName("muted");
    listeEntete->addWidget(listeTitre);
    listeEntete->addStretch();
    listeEntete->addWidget(fictif);
    listeLayout->addLayout(listeEntete);

    auto *table = new QTableWidget(0, 6);
    table->setHorizontalHeaderLabels({"SYMBOLE", "NOM", "COURS", "JOUR", "7 JOURS", ""});
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(46);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    table->horizontalHeader()->resizeSection(4, 120);
    table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    table->horizontalHeader()->resizeSection(5, 50);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setShowGrid(false);
    table->setFixedHeight(46 * 4 + 40);

    struct Ligne {
        QString symbole, nom, cours, jour;
        bool hausse;
        QVector<double> serie;
    };
    const QList<Ligne> lignes = {
        {"AAPL", "Apple Inc.",      "228,40 $", "▲ 1,24 %", true,
         {100, 102, 101, 104, 103, 106, 108}},
        {"MSFT", "Microsoft Corp.", "412,10 $", "▼ 0,62 %", false,
         {108, 106, 107, 104, 103, 101, 100}},
        {"TSLA", "Tesla Inc.",      "251,75 $", "▲ 3,10 %", true,
         {100, 102, 101, 104, 105, 104, 108}},
        {"NVDA", "NVIDIA Corp.",    "138,90 $", "▼ 1,85 %", false,
         {108, 105, 106, 103, 104, 102, 100}}
    };

    for (const Ligne &l : lignes) {
        const int r = table->rowCount();
        table->insertRow(r);

        auto *sym = new QTableWidgetItem(l.symbole);
        QFont gras = sym->font();
        gras.setBold(true);
        sym->setFont(gras);
        table->setItem(r, 0, sym);

        table->setItem(r, 1, new QTableWidgetItem(l.nom));

        auto *cours = new QTableWidgetItem(l.cours);
        cours->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(r, 2, cours);

        auto *jour = new QTableWidgetItem(l.jour);
        jour->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        jour->setForeground(l.hausse ? vert : rouge);
        table->setItem(r, 3, jour);

        auto *conteneur = new QWidget;
        auto *cl = new QHBoxLayout(conteneur);
        cl->setContentsMargins(10, 0, 0, 0);
        cl->addWidget(new LineWidget(l.serie, l.hausse ? vert : rouge, false));
        cl->addStretch();
        table->setCellWidget(r, 4, conteneur);

        auto *suppr = new QPushButton("✕");
        suppr->setObjectName("btnIcone");
        suppr->setCursor(Qt::PointingHandCursor);
        table->setCellWidget(r, 5, suppr);
    }
    table->selectRow(0);
    listeLayout->addWidget(table);
    principal->addWidget(carteListe);

    // ----- Carte : détail AAPL -----
    auto *carteDetail = new QFrame;
    carteDetail->setObjectName("carte");
    auto *detailLayout = new QVBoxLayout(carteDetail);

    auto *detailTitre = new QLabel("AAPL — Apple Inc.");
    detailTitre->setObjectName("sousTitre");
    detailLayout->addWidget(detailTitre);

    auto *detailSous = new QLabel("Apple Inc. · NASDAQ · USD");
    detailSous->setObjectName("muted");
    detailLayout->addWidget(detailSous);

    auto *ligneCours = new QHBoxLayout;
    auto *grosCours = new QLabel("228,40 $");
    grosCours->setObjectName("grosCours");
    auto *variation = new QLabel("▲ 2,80 (1,24 %)");
    variation->setObjectName("hausse");
    ligneCours->addWidget(grosCours);
    ligneCours->addWidget(variation);
    ligneCours->addStretch();

    auto *groupe = new QButtonGroup(this);
    groupe->setExclusive(true);
    const QStringList periodes = {"1S", "1M", "3M", "1A"};
    for (int i = 0; i < periodes.size(); ++i) {
        auto *b = new QPushButton(periodes[i]);
        b->setObjectName("periode");
        b->setCheckable(true);
        groupe->addButton(b, i);
        ligneCours->addWidget(b);
        if (i == 1) b->setChecked(true);
    }
    detailLayout->addLayout(ligneCours);

    const QVector<double> serieAapl = {
        212.0, 213.5, 211.8, 214.9, 216.2, 215.0, 217.8, 219.1, 218.4,
        220.6, 222.0, 221.3, 219.8, 221.8, 223.4, 224.8, 223.1, 225.6,
        227.0, 225.2, 224.1, 226.3, 227.5, 226.0, 227.9, 228.4};
    detailLayout->addWidget(new LineWidget(serieAapl, vert, true), 1);

    auto *stats = new QHBoxLayout;
    stats->addWidget(makeStat("Ouverture", "226,10 $"));
    stats->addWidget(makeStat("Plus haut", "229,05 $"));
    stats->addWidget(makeStat("Plus bas", "225,80 $"));
    stats->addWidget(makeStat("Volume", "48,2 M"));
    detailLayout->addLayout(stats);

    principal->addWidget(carteDetail, 1);

    // ----- Style -----
    setStyleSheet(R"CSS(
QWidget#boursePage { background:#F4F6F5; }
QWidget { color:#14201D; font-size:14px; }
QLabel { background:transparent; }
QLabel#titre { font-size:24px; font-weight:bold; }
QLabel#sousTitre { font-size:16px; font-weight:bold; }
QLabel#muted { color:#6B7A75; font-size:13px; }
QLabel#grosCours { font-size:28px; font-weight:bold; }
QLabel#hausse { color:#0F766E; font-weight:bold; }
QLabel#statLabel { color:#6B7A75; font-size:12px; }
QLabel#statValue { font-weight:bold; }
QLineEdit { background:white; border:1px solid #D5DDDA; border-radius:8px; padding:8px 10px; }
QPushButton#btnPrimaire { background:#0F766E; color:white; border:none;
    border-radius:8px; padding:9px 16px; font-weight:bold; }
QPushButton#btnPrimaire:hover { background:#115E59; }
QPushButton#btnSecondaire { background:white; color:#14201D; border:1px solid #D5DDDA;
    border-radius:8px; padding:8px 14px; font-weight:bold; }
QPushButton#btnSecondaire:hover { background:#EEF2F0; }
QPushButton#btnIcone { background:transparent; color:#6B7A75; border:none; font-size:15px; }
QPushButton#btnIcone:hover { color:#B91C1C; }
QPushButton#periode { background:transparent; color:#6B7A75; border:none;
    border-radius:6px; padding:6px 12px; font-weight:bold; }
QPushButton#periode:checked { background:white; color:#14201D;
    border:1px solid #D5DDDA; }
QFrame#carte { background:white; border:1px solid #E1E7E4; border-radius:12px; }
QFrame#alerte { background:#FFF4EA; border:1px solid #E0A06A; border-radius:10px; }
QFrame#stat { background:#F4F6F5; border:none; border-radius:8px; }
QTableWidget { background:white; border:none; selection-background-color:#E1F0EC;
    selection-color:#14201D; }
QTableWidget::item { border-bottom:1px solid #EEF2F0; padding:4px; }
QHeaderView::section { background:white; color:#6B7A75; border:none;
    border-bottom:1px solid #E1E7E4; padding:8px; font-size:12px; font-weight:bold; }
)CSS");
}
