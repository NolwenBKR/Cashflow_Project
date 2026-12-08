#include "BoursePage.h"

#include <QButtonGroup>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace {

// Courbe dessinée à la main : grand graphique ou mini-courbe (sparkline)
class LineWidget : public QWidget
{
public:
    LineWidget(const QVector<double> &data,
               const QStringList &labels,
               const QColor &color,
               const QColor &gridColor,
               const QColor &axisColor,
               bool detailed,
               QWidget *parent = nullptr)
        : QWidget(parent)
        , m_data(data)
        , m_labels(labels)
        , m_color(color)
        , m_gridColor(gridColor)
        , m_axisColor(axisColor)
        , m_detailed(detailed)
    {
        if (m_detailed) {
            setMinimumHeight(220);
        } else {
            setFixedSize(100, 32);
        }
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
        double step = 0.0;

        if (m_detailed) {
            const double span = std::max(1.0, mx - mn);
            step = std::pow(10.0, std::floor(std::log10(span / 4.0)));
            if (step < 1.0) step = 1.0;
            mn = std::floor(mn / step) * step;
            mx = std::ceil(mx / step) * step;
            left = 46;
            right = 12;
            top = 10;
            bottom = 26;
        }

        if (mx - mn < 1e-9) {
            mx += 1.0;
            mn -= 1.0;
        }

        const double w = std::max(1.0, static_cast<double>(width() - left - right));
        const double h = std::max(1.0, static_cast<double>(height() - top - bottom));

        auto X = [&](int i) {
            return left + w * static_cast<double>(i) / static_cast<double>(n - 1);
        };
        auto Y = [&](double v) {
            return top + h * (mx - v) / (mx - mn);
        };

        if (m_detailed && step > 0.0) {
            const int nbGrilles = 4;
            for (int g = 0; g <= nbGrilles; ++g) {
                const double val = mn + (mx - mn) * static_cast<double>(g) / nbGrilles;
                const double yPos = Y(val);

                p.setPen(m_gridColor);
                p.drawLine(QPointF(left, yPos), QPointF(left + w, yPos));

                p.setPen(m_axisColor);
                p.drawText(QRectF(0, yPos - 8, left - 8, 16),
                           Qt::AlignRight | Qt::AlignVCenter,
                           QString::number(val, 'f', (val == std::floor(val)) ? 0 : 1));
            }

            if (!m_labels.isEmpty()) {
                p.setPen(m_axisColor);
                const int nbLabels = std::min(4, m_labels.size());
                for (int k = 0; k < nbLabels; ++k) {
                    const int idx = (nbLabels == 1)
                        ? 0
                        : (k * (m_labels.size() - 1)) / (nbLabels - 1);
                    const double xPos = X(idx);
                    p.drawText(QRectF(xPos - 34, top + h + 6, 68, 16),
                               Qt::AlignCenter, m_labels.at(idx));
                }
            }
        }

        QPainterPath line;
        line.moveTo(X(0), Y(m_data.at(0)));
        for (int i = 1; i < n; ++i) {
            line.lineTo(X(i), Y(m_data.at(i)));
        }

        if (m_detailed) {
            QPainterPath area = line;
            area.lineTo(X(n - 1), top + h);
            area.lineTo(X(0), top + h);
            area.closeSubpath();

            QColor fill = m_color;
            fill.setAlpha(32);
            p.fillPath(area, fill);
        }

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(m_color, m_detailed ? 2.0 : 1.6));
        p.drawPath(line);
    }

private:
    QVector<double> m_data;
    QStringList m_labels;
    QColor m_color;
    QColor m_gridColor;
    QColor m_axisColor;
    bool m_detailed;
};

QFrame *makeStat(const QString &label, QLabel *&valueOut)
{
    auto *f = new QFrame;
    f->setObjectName(QStringLiteral("bourseStatCard"));

    auto *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 8, 12, 8);
    l->setSpacing(2);

    auto *a = new QLabel(label);
    a->setProperty("role", QStringLiteral("muted-small"));

    valueOut = new QLabel(QStringLiteral("—"));
    valueOut->setProperty("role", QStringLiteral("table-strong"));

    l->addWidget(a);
    l->addWidget(valueOut);
    return f;
}

} // namespace

BoursePage::BoursePage(QWidget *parent)
    : QWidget(parent)
    , m_service(new BourseService(this))
    , m_symbolesSuivis({
          QStringLiteral("AAPL"),
          QStringLiteral("MSFT"),
          QStringLiteral("TSLA"),
          QStringLiteral("NVDA")
      })
    , m_symboleActif(QStringLiteral("AAPL"))
{
    setObjectName(QStringLiteral("boursePage"));
    setAttribute(Qt::WA_StyledBackground, true);

    connect(m_service, &BourseService::actionChargee,
            this, &BoursePage::onActionChargee);
    connect(m_service, &BourseService::erreurReseau,
            this, &BoursePage::onErreurReseau);

    buildUi();
    rafraichirTableau();
    rafraichirDetail();
    onActualiserTout();
}

void BoursePage::buildUi()
{
    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(14);

    // ----- En-tête : titre + recherche -----
    auto *entete = new QHBoxLayout;
    auto *blocTitre = new QVBoxLayout;
    blocTitre->setSpacing(2);

    auto *titre = new QLabel(tr("Suivi boursier"), this);
    titre->setProperty("role", QStringLiteral("page-title"));

    auto *sousTitre = new QLabel(tr("Suivez l'évolution de vos actions favorites."), this);
    sousTitre->setProperty("role", QStringLiteral("muted"));

    blocTitre->addWidget(titre);
    blocTitre->addWidget(sousTitre);
    entete->addLayout(blocTitre);
    entete->addStretch();

    m_rechercheEdit = new QLineEdit(this);
    m_rechercheEdit->setPlaceholderText(tr("Symbole, ex. AAPL"));
    m_rechercheEdit->setFixedWidth(220);
    connect(m_rechercheEdit, &QLineEdit::returnPressed,
            this, &BoursePage::onAjouterSymbole);

    auto *btnAjouter = new QPushButton(tr("+ Ajouter"), this);
    btnAjouter->setProperty("variant", QStringLiteral("primary"));
    btnAjouter->setCursor(Qt::PointingHandCursor);
    connect(btnAjouter, &QPushButton::clicked,
            this, &BoursePage::onAjouterSymbole);

    entete->addWidget(m_rechercheEdit);
    entete->addWidget(btnAjouter);
    principal->addLayout(entete);

    // ----- Dernière mise à jour -----
    auto *ligneMaj = new QHBoxLayout;
    m_majLabel = new QLabel(tr("En attente de mise à jour…"), this);
    m_majLabel->setProperty("role", QStringLiteral("muted"));

    auto *btnActualiser = new QPushButton(tr("↻ Actualiser"), this);
    btnActualiser->setProperty("variant", QStringLiteral("secondary"));
    btnActualiser->setCursor(Qt::PointingHandCursor);
    connect(btnActualiser, &QPushButton::clicked,
            this, &BoursePage::onActualiserTout);

    ligneMaj->addWidget(m_majLabel);
    ligneMaj->addWidget(btnActualiser);
    ligneMaj->addStretch();
    principal->addLayout(ligneMaj);

    // ----- Bandeau hors ligne / erreur -----
    m_alerteFrame = new QFrame(this);
    m_alerteFrame->setObjectName(QStringLiteral("bourseAlertBanner"));
    m_alerteFrame->hide();

    auto *alerteLayout = new QHBoxLayout(m_alerteFrame);
    m_alerteLabel = new QLabel(this);
    m_alerteLabel->setWordWrap(true);

    auto *btnReessayer = new QPushButton(tr("↻ Réessayer"), this);
    btnReessayer->setProperty("variant", QStringLiteral("secondary"));
    btnReessayer->setCursor(Qt::PointingHandCursor);
    connect(btnReessayer, &QPushButton::clicked,
            this, &BoursePage::onActualiserTout);

    alerteLayout->addWidget(m_alerteLabel, 1);
    alerteLayout->addWidget(btnReessayer);
    principal->addWidget(m_alerteFrame);

    // ----- Carte : liste de suivi -----
    auto *carteListe = new QFrame(this);
    carteListe->setProperty("role", QStringLiteral("card"));

    auto *listeLayout = new QVBoxLayout(carteListe);
    listeLayout->setSpacing(10);

    auto *listeEntete = new QHBoxLayout;
    auto *listeTitre = new QLabel(tr("Liste de suivi"), carteListe);
    listeTitre->setProperty("role", QStringLiteral("section-title"));

    auto *sourceInfo = new QLabel(tr("Données en ligne"), carteListe);
    sourceInfo->setProperty("role", QStringLiteral("muted-small"));

    listeEntete->addWidget(listeTitre);
    listeEntete->addStretch();
    listeEntete->addWidget(sourceInfo);
    listeLayout->addLayout(listeEntete);

    m_table = new QTableWidget(0, 6, carteListe);
    m_table->setProperty("role", QStringLiteral("table"));
    m_table->setHorizontalHeaderLabels({
        tr("SYMBOLE"), tr("NOM"), tr("COURS"), tr("JOUR"), tr("7 JOURS"), QString()
    });
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(46);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    m_table->horizontalHeader()->resizeSection(4, 120);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    m_table->horizontalHeader()->resizeSection(5, 50);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->setFixedHeight(46 * 4 + 42);
    connect(m_table, &QTableWidget::cellClicked,
            this, &BoursePage::onLigneSelectionnee);

    listeLayout->addWidget(m_table);
    principal->addWidget(carteListe);

    // ----- Carte : détail action sélectionnée -----
    auto *carteDetail = new QFrame(this);
    carteDetail->setProperty("role", QStringLiteral("card"));

    auto *detailLayout = new QVBoxLayout(carteDetail);
    detailLayout->setSpacing(8);

    m_detailTitre = new QLabel(tr("Sélectionnez une action"), carteDetail);
    m_detailTitre->setProperty("role", QStringLiteral("section-title"));
    detailLayout->addWidget(m_detailTitre);

    m_detailSous = new QLabel(QStringLiteral("—"), carteDetail);
    m_detailSous->setProperty("role", QStringLiteral("muted-small"));
    detailLayout->addWidget(m_detailSous);

    auto *ligneCours = new QHBoxLayout;
    m_grosCoursLabel = new QLabel(QStringLiteral("—"), carteDetail);
    m_grosCoursLabel->setProperty("role", QStringLiteral("bourse-price"));

    m_variationLabel = new QLabel(QStringLiteral("—"), carteDetail);
    m_variationLabel->setProperty("role", QStringLiteral("bourse-delta"));
    m_variationLabel->setProperty("trend", QStringLiteral("up"));

    ligneCours->addWidget(m_grosCoursLabel);
    ligneCours->addSpacing(8);
    ligneCours->addWidget(m_variationLabel);
    ligneCours->addStretch();

    m_periodeGroupe = new QButtonGroup(this);
    m_periodeGroupe->setExclusive(true);
    const QStringList periodes = {tr("1S"), tr("1M"), tr("3M"), tr("1A")};
    for (int i = 0; i < periodes.size(); ++i) {
        auto *b = new QPushButton(periodes.at(i), carteDetail);
        b->setProperty("role", QStringLiteral("bourse-period-btn"));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        m_periodeGroupe->addButton(b, i);
        ligneCours->addWidget(b);
        if (i == m_periodeIndex) {
            b->setChecked(true);
        }
    }
    connect(m_periodeGroupe, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &BoursePage::onPeriodeChangee);

    detailLayout->addLayout(ligneCours);

    m_graphContainer = new QWidget(carteDetail);
    auto *graphLayout = new QVBoxLayout(m_graphContainer);
    graphLayout->setContentsMargins(0, 0, 0, 0);
    detailLayout->addWidget(m_graphContainer, 1);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(10);
    stats->addWidget(makeStat(tr("Ouverture"), m_statOuverture));
    stats->addWidget(makeStat(tr("Plus haut"), m_statPlusHaut));
    stats->addWidget(makeStat(tr("Plus bas"), m_statPlusBas));
    stats->addWidget(makeStat(tr("Volume"), m_statVolume));
    detailLayout->addLayout(stats);

    principal->addWidget(carteDetail, 1);
}

QString BoursePage::periodeVersRange(int index) const
{
    switch (index) {
    case 0:  return QStringLiteral("5d");
    case 1:  return QStringLiteral("1mo");
    case 2:  return QStringLiteral("3mo");
    case 3:  return QStringLiteral("1y");
    default: return QStringLiteral("1mo");
    }
}

QString BoursePage::formaterVolume(qint64 volume) const
{
    if (volume >= 1000000000LL) {
        return QStringLiteral("%1 Md").arg(QLocale().toString(volume / 1000000000.0, 'f', 1));
    }
    if (volume >= 1000000LL) {
        return QStringLiteral("%1 M").arg(QLocale().toString(volume / 1000000.0, 'f', 1));
    }
    if (volume >= 1000LL) {
        return QStringLiteral("%1 k").arg(QLocale().toString(volume / 1000.0, 'f', 1));
    }
    return QString::number(volume);
}

QString BoursePage::formaterPrix(double valeur, const QString &devise) const
{
    const QLocale fr(QLocale::French);
    const QString sym = devise.isEmpty() ? QStringLiteral("USD") : devise;
    return QStringLiteral("%1 %2").arg(fr.toString(valeur, 'f', 2), sym);
}

void BoursePage::afficherAlerte(const QString &message)
{
    m_alerteLabel->setText(message);
    m_alerteFrame->show();
}

void BoursePage::masquerAlerte()
{
    m_alerteFrame->hide();
}

void BoursePage::onAjouterSymbole()
{
    const QString sym = m_rechercheEdit->text().trimmed().toUpper();
    if (sym.isEmpty()) return;

    m_rechercheEdit->clear();
    if (!m_symbolesSuivis.contains(sym)) {
        m_symbolesSuivis.append(sym);
    }
    m_symboleActif = sym;
    rafraichirTableau();
    rafraichirDetail();

    m_service->fetchAction(sym, periodeVersRange(m_periodeIndex), QStringLiteral("1d"));
}

void BoursePage::onActualiserTout()
{
    if (m_symbolesSuivis.isEmpty()) return;

    const QString range = periodeVersRange(m_periodeIndex);
    for (const QString &sym : m_symbolesSuivis) {
        m_service->fetchAction(sym, range, QStringLiteral("1d"));
    }
}

void BoursePage::onLigneSelectionnee(int row, int)
{
    if (row < 0 || row >= m_symbolesSuivis.size()) return;
    m_symboleActif = m_symbolesSuivis.at(row);
    rafraichirDetail();

    const ActionCotee cached = m_cacheActions.value(m_symboleActif);
    if (cached.historique.size() < 2) {
        m_service->fetchAction(m_symboleActif, periodeVersRange(m_periodeIndex), QStringLiteral("1d"));
    }
}

void BoursePage::onPeriodeChangee(int id)
{
    m_periodeIndex = id;
    if (!m_symboleActif.isEmpty()) {
        m_service->fetchAction(m_symboleActif, periodeVersRange(m_periodeIndex), QStringLiteral("1d"));
    }
}

void BoursePage::onSupprimerSymbole(const QString &symbole)
{
    m_symbolesSuivis.removeAll(symbole);
    m_cacheActions.remove(symbole);

    if (m_symboleActif == symbole) {
        m_symboleActif = m_symbolesSuivis.isEmpty() ? QString() : m_symbolesSuivis.first();
    }

    rafraichirTableau();
    rafraichirDetail();
}

void BoursePage::onActionChargee(const ActionCotee &action)
{
    m_cacheActions.insert(action.symbole, action);
    masquerAlerte();

    const QString horodatage = QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy à HH:mm"));
    m_majLabel->setText(tr("Dernière réception : %1 · Source : %2").arg(horodatage, action.source));

    rafraichirTableau();
    if (action.symbole == m_symboleActif) {
        rafraichirDetail();
    }
}

void BoursePage::onErreurReseau(const QString &symbole, const QString &message)
{
    const bool disponible = m_cacheActions.contains(symbole) && m_cacheActions.value(symbole).coursActuel > 0.0;
    const QString suite = disponible ? tr("Dernières données reçues conservées.")
                                     : tr("Aucune donnée disponible pour ce titre.");
    afficherAlerte(tr("<b>Connexion indisponible (%1) :</b> %2 — %3")
                       .arg(symbole.toHtmlEscaped(), message.toHtmlEscaped(), suite.toHtmlEscaped()));
}

void BoursePage::rafraichirTableau()
{
    const QColor vert(QStringLiteral("#059669"));
    const QColor rouge(QStringLiteral("#DC2626"));
    const QColor gridColor = palette().color(QPalette::Midlight);
    const QColor axisColor = palette().color(QPalette::PlaceholderText);
    const QLocale fr(QLocale::French);

    m_table->setRowCount(m_symbolesSuivis.size());
    int ligneActive = -1;

    for (int i = 0; i < m_symbolesSuivis.size(); ++i) {
        const QString sym = m_symbolesSuivis.at(i);
        if (sym == m_symboleActif) {
            ligneActive = i;
        }

        const ActionCotee act = m_cacheActions.value(sym);
        const bool hausse = (act.variationPct >= 0.0);
        const QColor trendColor = hausse ? vert : rouge;

        auto *symItem = new QTableWidgetItem(sym);
        QFont f = symItem->font();
        f.setBold(true);
        symItem->setFont(f);
        m_table->setItem(i, 0, symItem);

        m_table->setItem(i, 1, new QTableWidgetItem(act.nom.isEmpty() ? sym : act.nom));

        const QString coursStr = (act.coursActuel > 0.0)
            ? formaterPrix(act.coursActuel, act.devise)
            : QStringLiteral("…");
        auto *coursItem = new QTableWidgetItem(coursStr);
        coursItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(i, 2, coursItem);

        const QString jourStr = (act.coursActuel > 0.0)
            ? QStringLiteral("%1 %2 %")
                  .arg(hausse ? QStringLiteral("▲") : QStringLiteral("▼"),
                       fr.toString(std::abs(act.variationPct), 'f', 2))
            : QStringLiteral("—");
        auto *jourItem = new QTableWidgetItem(jourStr);
        jourItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        jourItem->setForeground(trendColor);
        m_table->setItem(i, 3, jourItem);

        QVector<double> serie7j;
        const int debut = std::max(0, static_cast<int>(act.historique.size()) - 7);
        for (int k = debut; k < act.historique.size(); ++k) {
            serie7j.append(act.historique.at(k).cloture);
        }

        auto *conteneur = new QWidget(m_table);
        auto *cl = new QHBoxLayout(conteneur);
        cl->setContentsMargins(10, 0, 0, 0);
        if (serie7j.size() >= 2) {
            cl->addWidget(new LineWidget(serie7j, {}, trendColor, gridColor, axisColor, false, conteneur));
        }
        cl->addStretch();
        m_table->setCellWidget(i, 4, conteneur);

        auto *suppr = new QPushButton(QStringLiteral("🗑"), m_table);
        suppr->setProperty("role", QStringLiteral("icon-btn"));
        suppr->setFixedSize(28, 28);
        suppr->setCursor(Qt::PointingHandCursor);
        connect(suppr, &QPushButton::clicked, this, [this, sym]() {
            onSupprimerSymbole(sym);
        });
        m_table->setCellWidget(i, 5, suppr);
    }

    if (ligneActive >= 0) {
        m_table->selectRow(ligneActive);
    }
}

void BoursePage::rafraichirDetail()
{
    QLayout *gl = m_graphContainer->layout();
    while (gl && gl->count() > 0) {
        QLayoutItem *it = gl->takeAt(0);
        if (it->widget()) it->widget()->deleteLater();
        delete it;
    }

    if (m_symboleActif.isEmpty()) {
        m_detailTitre->setText(tr("Aucune action suivie"));
        m_detailSous->setText(tr("Ajoutez un symbole ci-dessus pour afficher le graphique."));
        m_grosCoursLabel->setText(QStringLiteral("—"));
        m_variationLabel->setText(QStringLiteral("—"));
        m_statOuverture->setText(QStringLiteral("—"));
        m_statPlusHaut->setText(QStringLiteral("—"));
        m_statPlusBas->setText(QStringLiteral("—"));
        m_statVolume->setText(QStringLiteral("—"));
        return;
    }

    const ActionCotee act = m_cacheActions.value(m_symboleActif);
    const QLocale fr(QLocale::French);

    m_detailTitre->setText(act.nom.isEmpty()
        ? act.symbole
        : QStringLiteral("%1 — %2").arg(m_symboleActif, act.nom));

    const QString placeStr = act.place.isEmpty() ? QStringLiteral("Marché") : act.place;
    const QString deviseStr = act.devise.isEmpty() ? QStringLiteral("USD") : act.devise;
    m_detailSous->setText(QStringLiteral("%1 · %2 · %3")
                              .arg(act.nom.isEmpty() ? m_symboleActif : act.nom, placeStr, deviseStr));

    if (act.coursActuel > 0.0) {
        m_grosCoursLabel->setText(formaterPrix(act.coursActuel, deviseStr));
    } else {
        m_grosCoursLabel->setText(QStringLiteral("…"));
    }

    const bool hausse = (act.variationAbs >= 0.0);
    m_variationLabel->setProperty("trend", hausse ? QStringLiteral("up") : QStringLiteral("down"));
    m_variationLabel->style()->unpolish(m_variationLabel);
    m_variationLabel->style()->polish(m_variationLabel);

    if (act.coursActuel <= 0.0 || act.historique.size() < 2) {
        m_variationLabel->setText(QStringLiteral("—"));
    } else m_variationLabel->setText(QStringLiteral("%1 %2 (%3 %)")
                                  .arg(hausse ? QStringLiteral("▲") : QStringLiteral("▼"),
                                       fr.toString(std::abs(act.variationAbs), 'f', 2),
                                       fr.toString(std::abs(act.variationPct), 'f', 2)));

    m_statOuverture->setText(act.ouverture > 0.0 ? formaterPrix(act.ouverture, deviseStr) : QStringLiteral("—"));
    m_statPlusHaut->setText(act.plusHaut > 0.0 ? formaterPrix(act.plusHaut, deviseStr) : QStringLiteral("—"));
    m_statPlusBas->setText(act.plusBas > 0.0 ? formaterPrix(act.plusBas, deviseStr) : QStringLiteral("—"));
    m_statVolume->setText(act.volume > 0 ? formaterVolume(act.volume) : QStringLiteral("—"));

    QVector<double> valeurs;
    QStringList dates;
    for (const CoursPoint &pt : act.historique) {
        valeurs.append(pt.cloture);
        dates.append(fr.toString(pt.date, QStringLiteral("d MMM")));
    }

    if (valeurs.size() >= 2 && gl) {
        const QColor lineColor = hausse ? QColor(QStringLiteral("#0F766E"))
                                        : QColor(QStringLiteral("#DC2626"));
        const QColor gridColor = palette().color(QPalette::Midlight);
        const QColor axisColor = palette().color(QPalette::PlaceholderText);

        gl->addWidget(new LineWidget(valeurs, dates, lineColor, gridColor, axisColor,
                                     true, m_graphContainer));
    }
}
