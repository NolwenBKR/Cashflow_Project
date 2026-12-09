#include "BoursePage.h"
#include "../../../database/DatabaseManager.h"
#include "../../../core/services/DataNotifier.h"
#include "../../components/Icon.h"
#include "../../components/IconButton.h"
#include "../../components/PageHeader.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QScrollArea>
#include <QRegularExpression>
#include <QSizePolicy>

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
{
    setObjectName(QStringLiteral("boursePage"));

    connect(m_service, &BourseService::actionChargee,
            this, &BoursePage::onActionChargee);
    connect(m_service, &BourseService::erreurReseau,
            this, &BoursePage::onErreurReseau);

    buildUi();
    chargerSuivi();
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &BoursePage::chargerSuivi);
    onActualiserTout();
}

void BoursePage::buildUi()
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
    auto *principal = new QVBoxLayout(contenu);
    principal->setContentsMargins(24, 24, 24, 24);
    principal->setSpacing(16);

    auto *entete = new PageHeader(
        tr("Suivi boursier"), tr("Suivez l'évolution de vos actions favorites."), this);

    m_rechercheEdit = new QLineEdit(this);
    m_rechercheEdit->setPlaceholderText(tr("Symbole, ex. AAPL"));
    m_rechercheEdit->setFixedWidth(220);
    connect(m_rechercheEdit, &QLineEdit::returnPressed,
            this, &BoursePage::onAjouterSymbole);

    auto *btnAjouter = new QPushButton(tr("Ajouter"), this);
    btnAjouter->setProperty("variant", QStringLiteral("primary"));
    btnAjouter->setCursor(Qt::PointingHandCursor);
    Icon::setThemedButtonIcon(btnAjouter, QStringLiteral("plus"));
    connect(btnAjouter, &QPushButton::clicked,
            this, &BoursePage::onAjouterSymbole);

    entete->actionsLayout()->addWidget(m_rechercheEdit);
    entete->actionsLayout()->addWidget(btnAjouter);
    principal->addWidget(entete);

    // ----- Dernière mise à jour -----
    auto *ligneMaj = new QHBoxLayout;
    m_majLabel = new QLabel(tr("En attente de mise à jour…"), this);
    m_majLabel->setProperty("role", QStringLiteral("muted"));
    m_majLabel->setWordWrap(true);
    m_majLabel->setTextFormat(Qt::PlainText);

    auto *btnActualiser = new QPushButton(tr("Actualiser"), this);
    btnActualiser->setProperty("variant", QStringLiteral("secondary"));
    btnActualiser->setCursor(Qt::PointingHandCursor);
    Icon::setThemedButtonIcon(btnActualiser, QStringLiteral("rotate-ccw"), QSize(14, 14));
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
    alerteLayout->setContentsMargins(12, 8, 12, 8);
    alerteLayout->setSpacing(10);
    auto *alerteIcone = new Icon(QStringLiteral("triangle-exclamation-point"), QSize(16, 16),
                                 m_alerteFrame);
    alerteIcone->setAccessibleName(tr("Alerte de connexion"));
    m_alerteLabel = new QLabel(this);
    m_alerteLabel->setProperty("role", QStringLiteral("bourse-alert"));
    m_alerteLabel->setWordWrap(true);

    auto *btnReessayer = new QPushButton(tr("Réessayer"), this);
    btnReessayer->setProperty("variant", QStringLiteral("secondary"));
    btnReessayer->setCursor(Qt::PointingHandCursor);
    Icon::setThemedButtonIcon(btnReessayer, QStringLiteral("rotate-ccw"), QSize(14, 14));
    connect(btnReessayer, &QPushButton::clicked,
            this, &BoursePage::onActualiserTout);

    alerteLayout->addWidget(alerteIcone);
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

    auto *sourceInfo = new QLabel(tr("Cours reçus ou enregistrés"), carteListe);
    sourceInfo->setProperty("role", QStringLiteral("muted-small"));

    listeEntete->addWidget(listeTitre);
    listeEntete->addStretch();
    listeEntete->addWidget(sourceInfo);
    listeLayout->addLayout(listeEntete);

    m_table = new QTableWidget(0, 6, carteListe);
    m_table->setObjectName(QStringLiteral("bourseTable"));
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
    m_detailTitre->setTextFormat(Qt::PlainText);
    detailLayout->addWidget(m_detailTitre);

    m_detailSous = new QLabel(QStringLiteral("—"), carteDetail);
    m_detailSous->setProperty("role", QStringLiteral("muted-small"));
    m_detailSous->setWordWrap(true);
    m_detailSous->setTextFormat(Qt::PlainText);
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
    m_graphContainer->setMinimumHeight(240);
    m_graphContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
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

    principal->addWidget(carteDetail);
    principal->addStretch();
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
    const QString code = devise.trimmed().toUpper();
    QString sym;
    if (code == QStringLiteral("USD")) sym = QStringLiteral("$");
    else if (code == QStringLiteral("CAD")) sym = QStringLiteral("CA$");
    else if (code == QStringLiteral("AUD")) sym = QStringLiteral("A$");
    else if (code == QStringLiteral("NZD")) sym = QStringLiteral("NZ$");
    else if (code == QStringLiteral("EUR")) sym = QStringLiteral("€");
    else if (code == QStringLiteral("GBP")) sym = QStringLiteral("£");
    else if (code == QStringLiteral("JPY")) sym = QStringLiteral("¥");
    else if (code == QStringLiteral("XOF") || code == QStringLiteral("XAF"))
        sym = QStringLiteral("FCFA");
    else
        sym = code.isEmpty() ? QStringLiteral("USD") : code;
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

void BoursePage::chargerSuivi()
{
    QSqlQuery q(DatabaseManager::instance().database());
    if (!q.exec("SELECT a.symbole, a.nom, c.place, c.devise, c.source, c.reception, c.cours, c.variation_abs, c.variation_pct "
                "FROM actions_suivies a LEFT JOIN bourse_cache c ON c.symbole=a.symbole ORDER BY a.ordre,a.symbole")) {
        afficherAlerte(tr("Impossible de lire la liste de suivi : %1").arg(q.lastError().text().toHtmlEscaped()));
        return;
    }
    QStringList symboles;
    QHash<QString, ActionCotee> cache;
    QString reception, source;
    while (q.next()) {
        ActionCotee a;
        a.symbole=q.value(0).toString(); a.nom=q.value(1).toString();
        a.place=q.value(2).toString(); a.devise=q.value(3).toString(); a.source=q.value(4).toString();
        a.reception=QDateTime::fromString(q.value(5).toString(),Qt::ISODate);
        if (q.value(5).toString() > reception) { reception=q.value(5).toString(); source=a.source; }
        a.coursActuel=q.value(6).toDouble(); a.variationAbs=q.value(7).toDouble(); a.variationPct=q.value(8).toDouble();
        symboles.append(a.symbole); cache.insert(a.symbole,a);
    }
    q.finish();
    if (!q.exec("SELECT symbole,date,ouverture,plus_haut,plus_bas,cloture,volume FROM cours_bourse ORDER BY symbole,date")) {
        afficherAlerte(tr("Impossible de lire les historiques : %1").arg(q.lastError().text().toHtmlEscaped()));
        return;
    }
    while (q.next()) {
        const QString sym=q.value(0).toString();
        if (!cache.contains(sym)) continue;
        CoursPoint p; p.date=QDate::fromString(q.value(1).toString(),Qt::ISODate);
        p.ouverture=q.value(2).toDouble(); p.plusHaut=q.value(3).toDouble(); p.plusBas=q.value(4).toDouble();
        p.cloture=q.value(5).toDouble(); p.volume=q.value(6).toLongLong();
        if (p.date.isValid() && p.cloture>0) cache[sym].historique.append(p);
    }
    q.finish();
    for (auto it=cache.begin(); it!=cache.end(); ++it) {
        if (it.value().historique.isEmpty()) continue;
        const CoursPoint p=it.value().historique.last();
        it.value().ouverture=p.ouverture; it.value().plusHaut=p.plusHaut;
        it.value().plusBas=p.plusBas; it.value().volume=p.volume;
    }
    m_symbolesSuivis=symboles; m_cacheActions=cache;
    if (symboles.isEmpty()) { m_erreursReseau.clear(); masquerAlerte(); }
    if (!symboles.contains(m_symboleActif)) m_symboleActif=symboles.value(0);
    const QDateTime date=QDateTime::fromString(reception,Qt::ISODate);
    m_majLabel->setText(date.isValid() ? tr("Dernière mise à jour : %1 · Source : %2").arg(date.toLocalTime().toString("dd/MM/yyyy HH:mm"),source)
                                     : tr("Aucun cours enregistré. Cliquez sur Actualiser."));
    rafraichirTableau(); rafraichirDetail();
}

bool BoursePage::enregistrerAction(const ActionCotee &action, QString *erreur)
{
    DatabaseManager &db=DatabaseManager::instance();
    if (!db.beginTransaction()) { *erreur=db.lastError(); return false; }
    QSqlQuery q(db.database());
    auto annuler=[&]() { *erreur=q.lastError().text(); db.rollbackTransaction(); return false; };
    q.prepare("UPDATE actions_suivies SET nom=? WHERE symbole=?");
    q.addBindValue(action.nom); q.addBindValue(action.symbole);
    if (!q.exec()) return annuler();
    // Ne pas mélanger des séries provenant de fournisseurs ou devises différents.
    q.prepare("DELETE FROM cours_bourse WHERE symbole=? AND EXISTS (SELECT 1 FROM bourse_cache WHERE symbole=? AND (source<>? OR devise<>?))");
    q.addBindValue(action.symbole); q.addBindValue(action.symbole); q.addBindValue(action.source); q.addBindValue(action.devise);
    if (!q.exec()) return annuler();
    q.prepare("INSERT OR REPLACE INTO bourse_cache(symbole,place,devise,source,reception,cours,variation_abs,variation_pct) VALUES(?,?,?,?,?,?,?,?)");
    q.addBindValue(action.symbole); q.addBindValue(action.place); q.addBindValue(action.devise); q.addBindValue(action.source);
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate)); q.addBindValue(action.coursActuel);
    q.addBindValue(action.variationAbs); q.addBindValue(action.variationPct);
    if (!q.exec()) return annuler();
    q.prepare("INSERT OR REPLACE INTO cours_bourse(symbole,date,ouverture,plus_haut,plus_bas,cloture,volume) VALUES(?,?,?,?,?,?,?)");
    for (const CoursPoint &p : action.historique) {
        q.bindValue(0,action.symbole); q.bindValue(1,p.date.toString(Qt::ISODate)); q.bindValue(2,p.ouverture);
        q.bindValue(3,p.plusHaut); q.bindValue(4,p.plusBas); q.bindValue(5,p.cloture); q.bindValue(6,p.volume);
        if (!q.exec()) return annuler();
    }
    q.finish();
    if (!db.commitTransaction()) { *erreur=db.lastError(); db.rollbackTransaction(); return false; }
    return true;
}

void BoursePage::onAjouterSymbole()
{
    const QString sym = m_rechercheEdit->text().trimmed().toUpper();
    if (!QRegularExpression(QStringLiteral("^[A-Z0-9.^=:/-]{1,32}$")).match(sym).hasMatch()) {
        afficherAlerte(tr("Symbole invalide (ex. AAPL, MSFT).")); return;
    }
    m_rechercheEdit->clear();
    if (!m_symbolesSuivis.contains(sym)) {
        QSqlQuery q(DatabaseManager::instance().database());
        q.prepare("INSERT INTO actions_suivies(symbole,nom,ordre) VALUES(?,?,(SELECT COALESCE(MAX(ordre),-1)+1 FROM actions_suivies))");
        q.addBindValue(sym); q.addBindValue(sym);
        if (!q.exec()) { afficherAlerte(tr("Ajout impossible : %1").arg(q.lastError().text().toHtmlEscaped())); return; }
        chargerSuivi();
    }
    m_symboleActif = sym;
    rafraichirTableau();
    rafraichirDetail();

    m_service->fetchAction(sym, QStringLiteral("1y"), QStringLiteral("1d"));
}

void BoursePage::onActualiserTout()
{
    if (m_symbolesSuivis.isEmpty()) return;

    m_erreursReseau.clear();
    masquerAlerte();
    for (const QString &sym : m_symbolesSuivis) {
        m_service->fetchAction(sym, QStringLiteral("1y"), QStringLiteral("1d"));
    }
}

void BoursePage::onLigneSelectionnee(int row, int)
{
    if (row < 0 || row >= m_symbolesSuivis.size()) return;
    m_symboleActif = m_symbolesSuivis.at(row);
    rafraichirDetail();

    const ActionCotee cached = m_cacheActions.value(m_symboleActif);
    if (cached.historique.size() < 2) {
        m_service->fetchAction(m_symboleActif, QStringLiteral("1y"), QStringLiteral("1d"));
    }
}

void BoursePage::onPeriodeChangee(int id)
{
    m_periodeIndex = id;
    rafraichirDetail();
}

void BoursePage::onSupprimerSymbole(const QString &symbole)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("DELETE FROM actions_suivies WHERE symbole=?");
    q.addBindValue(symbole);
    if (!q.exec()) { afficherAlerte(tr("Suppression impossible : %1").arg(q.lastError().text().toHtmlEscaped())); return; }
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
    if (!m_symbolesSuivis.contains(action.symbole)) return;
    QString erreur;
    if (!enregistrerAction(action, &erreur)) {
        afficherAlerte(tr("Cours reçu mais sauvegarde impossible : %1").arg(erreur.toHtmlEscaped()));
        return;
    }
    chargerSuivi();
}

void BoursePage::onErreurReseau(const QString &symbole, const QString &message)
{
    const bool disponible = m_cacheActions.contains(symbole) && m_cacheActions.value(symbole).coursActuel > 0.0;
    const QString suite = disponible ? tr("Dernières données reçues conservées.")
                                     : tr("Aucune donnée disponible pour ce titre.");
    if (!m_symbolesSuivis.contains(symbole)) return;
    const QString ligne=tr("<b>%1 :</b> %2 — %3").arg(symbole.toHtmlEscaped(),message.toHtmlEscaped(),suite.toHtmlEscaped());
    if (!m_erreursReseau.contains(ligne)) m_erreursReseau.append(ligne);
    afficherAlerte(m_erreursReseau.join(QStringLiteral("<br>")));
}

void BoursePage::rafraichirTableau()
{
    const QColor vert(QStringLiteral("#059669"));
    const QColor rouge(QStringLiteral("#DC2626"));
    const QColor gridColor = palette().color(QPalette::Midlight);
    const QColor axisColor = palette().color(QPalette::PlaceholderText);
    const QLocale fr(QLocale::French);

    m_table->clearSpans();
    if (m_symbolesSuivis.isEmpty()) {
        m_table->setRowCount(1);
        m_table->setSelectionMode(QAbstractItemView::NoSelection);
        auto *vide = new QTableWidgetItem(
            tr("Aucune action suivie. Saisissez un symbole ci-dessus pour commencer."));
        vide->setTextAlignment(Qt::AlignCenter);
        vide->setForeground(palette().color(QPalette::PlaceholderText));
        vide->setFlags(Qt::ItemIsEnabled);
        m_table->setItem(0, 0, vide);
        m_table->setSpan(0, 0, 1, m_table->columnCount());
        m_table->setRowHeight(0, 46);
        m_table->setFixedHeight(m_table->horizontalHeader()->height() + 50);
        return;
    }

    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setRowCount(m_symbolesSuivis.size());
    const int lignesVisibles = qMin(4, m_symbolesSuivis.size());
    m_table->setFixedHeight(m_table->horizontalHeader()->height() + lignesVisibles * 46 + 4);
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

        const QString jourStr = (act.coursActuel > 0.0 && act.historique.size() >= 2)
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

        auto *suppr = new IconButton(QStringLiteral("trash"),
                                     tr("Supprimer %1 du suivi").arg(sym),
                                     m_table, QSize(14, 14));
        suppr->setFixedSize(28, 28);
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
        ? m_symboleActif
        : QStringLiteral("%1 — %2").arg(m_symboleActif, act.nom));

    const QString placeStr = act.place.isEmpty() ? QStringLiteral("Marché") : act.place;
    const QString deviseStr = act.devise.isEmpty() ? QStringLiteral("USD") : act.devise;
    QString sousTitre = QStringLiteral("%1 · %2 · %3")
                            .arg(act.nom.isEmpty() ? m_symboleActif : act.nom, placeStr, deviseStr);
    if (act.reception.isValid()) {
        sousTitre += tr(" · %1 · Reçu le %2").arg(act.source,act.reception.toLocalTime().toString("dd/MM/yyyy HH:mm"));
        if (!act.historique.isEmpty())
            sousTitre += tr(" · Dernière séance : %1").arg(act.historique.last().date.toString("dd/MM/yyyy"));
    }
    m_detailSous->setText(sousTitre);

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
    const QDate derniere = act.historique.isEmpty() ? QDate() : act.historique.last().date;
    const QDate debut = m_periodeIndex == 3 ? derniere.addYears(-1) :
                        derniere.addMonths(m_periodeIndex == 2 ? -3 : -1);
    for (int i=0; i<act.historique.size(); ++i) {
        const CoursPoint &pt=act.historique.at(i);
        if (m_periodeIndex == 0 ? i < act.historique.size()-5 : pt.date < debut) continue;
        valeurs.append(pt.cloture);
        dates.append(fr.toString(pt.date, QStringLiteral("d MMM")));
    }

    if (valeurs.size() < 2 && gl) { auto *vide=new QLabel(tr("Historique insuffisant pour cette période."),m_graphContainer); vide->setAlignment(Qt::AlignCenter); gl->addWidget(vide); }
    if (valeurs.size() >= 2 && gl) {
        const QColor lineColor = hausse ? QColor(QStringLiteral("#0F766E"))
                                        : QColor(QStringLiteral("#DC2626"));
        const QColor gridColor = palette().color(QPalette::Midlight);
        const QColor axisColor = palette().color(QPalette::PlaceholderText);

        gl->addWidget(new LineWidget(valeurs, dates, lineColor, gridColor, axisColor,
                                     true, m_graphContainer));
    }
}
