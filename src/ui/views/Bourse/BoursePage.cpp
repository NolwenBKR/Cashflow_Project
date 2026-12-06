#include "BoursePage.h"

#include "../../utils/theme.h"
#include "../../../core/services/DataNotifier.h"
#include "../../../database/repositories/BourseRepository.h"

#include <QtCharts/QChart>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <QColor>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

BoursePage::BoursePage(QWidget *parent)
    : QWidget(parent)
{
    auto *titre = new QLabel(tr("Bourse"), this);
    titre->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));

    m_cle = new QLineEdit(this);
    m_cle->setEchoMode(QLineEdit::Password);
    m_cle->setPlaceholderText(tr("Clé API Alpha Vantage"));
    m_cle->setMinimumWidth(240);
    m_cle->setText(QSettings().value(QStringLiteral("bourse/cle")).toString());

    auto *entete = new QHBoxLayout;
    entete->addWidget(titre);
    entete->addStretch();
    entete->addWidget(new QLabel(tr("Clé :"), this));
    entete->addWidget(m_cle);

    m_symbole = new QLineEdit(this);
    m_symbole->setPlaceholderText(tr("Symbole (ex. AAPL)"));
    m_symbole->setMaxLength(10);
    m_boutonSuivre = new QPushButton(tr("Suivre"), this);
    m_boutonRetirer = new QPushButton(tr("Retirer"), this);
    m_boutonActualiser = new QPushButton(tr("Actualiser les cours"), this);

    auto *actions = new QHBoxLayout;
    actions->addWidget(m_symbole);
    actions->addWidget(m_boutonSuivre);
    actions->addStretch();
    actions->addWidget(m_boutonRetirer);
    actions->addWidget(m_boutonActualiser);

    m_message = new QLabel(this);
    m_message->setWordWrap(true);
    m_message->hide();

    m_tableau = new QTableWidget(0, 4, this);
    m_tableau->setHorizontalHeaderLabels({tr("Symbole"), tr("Dernier cours"), tr("Variation"), tr("Date")});
    m_tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableau->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableau->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableau->verticalHeader()->hide();
    m_tableau->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    m_graphique = new QChartView(this);
    m_graphique->setRenderHint(QPainter::Antialiasing);
    m_graphique->setMinimumHeight(260);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 24, 24, 24);
    principal->setSpacing(12);
    principal->addLayout(entete);
    principal->addLayout(actions);
    principal->addWidget(m_message);
    principal->addWidget(m_tableau, 1);
    principal->addWidget(m_graphique, 2);

    connect(m_boutonSuivre, &QPushButton::clicked, this, &BoursePage::suivre);
    connect(m_symbole, &QLineEdit::returnPressed, this, &BoursePage::suivre);
    connect(m_boutonRetirer, &QPushButton::clicked, this, &BoursePage::retirer);
    connect(m_boutonActualiser, &QPushButton::clicked, this, &BoursePage::actualiserTout);
    connect(m_cle, &QLineEdit::editingFinished, this, [this] {
        QSettings().setValue(QStringLiteral("bourse/cle"), m_cle->text().trimmed());
    });
    connect(m_tableau, &QTableWidget::currentCellChanged, this, [this](int ligne, int, int, int) {
        QTableWidgetItem *item = m_tableau->item(ligne, 0);
        m_symboleChoisi = item ? item->text() : QString();
        afficherGraphique();
    });
    connect(&m_service, &BourseService::coursRecus, this, &BoursePage::surCours);
    connect(&m_service, &BourseService::echec, this, &BoursePage::surEchec);
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &BoursePage::recharger);

    recharger();
}

void BoursePage::message(const QString &texte, bool erreur)
{
    m_message->setText(texte);
    m_message->setStyleSheet(erreur ? QStringLiteral("color: #B42318;")
                                    : QStringLiteral("color: #5B6B6A;"));
    m_message->show();
}

void BoursePage::recharger()
{
    BourseRepository depot;
    QString erreur;
    const QList<ActionSuivie> actions = depot.findAllActions(&erreur);
    if (!erreur.isEmpty())
        message(tr("Lecture des données impossible : ") + erreur, true);

    m_tableau->blockSignals(true);
    m_tableau->setRowCount(0);
    int ligneChoisie = -1;

    for (int i = 0; i < actions.size(); ++i) {
        const ActionSuivie &action = actions.at(i);
        const QList<CoursBourse> cours = depot.findCours(action.symbole, 2);

        m_tableau->insertRow(i);
        m_tableau->setItem(i, 0, new QTableWidgetItem(action.symbole));

        if (cours.isEmpty()) {
            m_tableau->setItem(i, 1, new QTableWidgetItem(QStringLiteral("—")));
            m_tableau->setItem(i, 2, new QTableWidgetItem(QStringLiteral("—")));
            m_tableau->setItem(i, 3, new QTableWidgetItem(tr("pas encore de cours")));
        } else {
            const CoursBourse &dernier = cours.last();
            m_tableau->setItem(i, 1, new QTableWidgetItem(QString::number(dernier.cloture, 'f', 2)));

            auto *variation = new QTableWidgetItem(QStringLiteral("—"));
            if (cours.size() == 2 && cours.first().cloture != 0.0) {
                const double pourcent = (dernier.cloture - cours.first().cloture)
                                        / cours.first().cloture * 100.0;
                variation->setText(QStringLiteral("%1%2 %")
                                       .arg(pourcent >= 0 ? QStringLiteral("+") : QString())
                                       .arg(QString::number(pourcent, 'f', 2)));
                variation->setForeground(QColor(pourcent >= 0 ? "#0F766E" : "#B42318"));
            }
            m_tableau->setItem(i, 2, variation);
            m_tableau->setItem(i, 3, new QTableWidgetItem(dernier.date.toString(QStringLiteral("dd/MM/yyyy"))));
        }

        if (action.symbole == m_symboleChoisi)
            ligneChoisie = i;
    }

    if (ligneChoisie < 0 && !actions.isEmpty())
        ligneChoisie = 0;
    if (ligneChoisie >= 0) {
        m_tableau->selectRow(ligneChoisie);
        m_symboleChoisi = actions.at(ligneChoisie).symbole;
    } else {
        m_symboleChoisi.clear();
    }
    m_tableau->blockSignals(false);

    if (actions.isEmpty() && !m_enCours)
        message(tr("Aucune action suivie. Saisissez un symbole, puis cliquez sur Suivre."), false);

    afficherGraphique();
}

void BoursePage::afficherGraphique()
{
    auto *graphique = new QChart;
    graphique->setTheme(Theme::courant() == Theme::Mode::Sombre ? QChart::ChartThemeDark
                                                                : QChart::ChartThemeLight);
    graphique->setAnimationOptions(QChart::NoAnimation);
    graphique->legend()->hide();

    if (m_symboleChoisi.isEmpty()) {
        graphique->setTitle(tr("Sélectionnez une action"));
        m_graphique->setChart(graphique);
        return;
    }

    BourseRepository depot;
    const QList<CoursBourse> cours = depot.findCours(m_symboleChoisi, 60);
    if (cours.isEmpty()) {
        graphique->setTitle(tr("Aucun cours enregistré pour %1 : cliquez sur Actualiser").arg(m_symboleChoisi));
        m_graphique->setChart(graphique);
        return;
    }

    auto enMs = [](const QDate &jour) {
        return double(QDateTime(jour, QTime(0, 0)).toMSecsSinceEpoch());
    };

    auto *courbe = new QLineSeries;
    courbe->setColor(QColor("#0F766E"));
    double minimum = cours.first().cloture;
    double maximum = minimum;
    for (const CoursBourse &c : cours) {
        courbe->append(enMs(c.date), c.cloture);
        minimum = qMin(minimum, c.cloture);
        maximum = qMax(maximum, c.cloture);
    }

    graphique->setTitle(tr("%1 : clôture des derniers jours").arg(m_symboleChoisi));
    graphique->addSeries(courbe);

    auto *axeX = new QDateTimeAxis;
    axeX->setFormat(QStringLiteral("dd/MM"));
    axeX->setTickCount(6);
    QDate premier = cours.first().date;
    QDate dernier = cours.last().date;
    if (premier == dernier)
        dernier = premier.addDays(1);
    axeX->setRange(QDateTime(premier, QTime(0, 0)), QDateTime(dernier, QTime(0, 0)));
    graphique->addAxis(axeX, Qt::AlignBottom);
    courbe->attachAxis(axeX);

    if (maximum - minimum < 0.01) {
        minimum -= 1.0;
        maximum += 1.0;
    }
    const double marge = (maximum - minimum) * 0.05;
    auto *axeY = new QValueAxis;
    axeY->setRange(minimum - marge, maximum + marge);
    axeY->setLabelFormat(QStringLiteral("%.2f"));
    graphique->addAxis(axeY, Qt::AlignLeft);
    courbe->attachAxis(axeY);

    m_graphique->setChart(graphique);
}

void BoursePage::suivre()
{
    if (m_enCours)
        return;

    const QString symbole = m_symbole->text().trimmed().toUpper();
    if (!QRegularExpression(QStringLiteral("^[A-Z0-9.\\-]{1,10}$")).match(symbole).hasMatch()) {
        message(tr("Symbole invalide : utilisez des lettres et des chiffres, par exemple AAPL."), true);
        return;
    }

    BourseRepository depot;
    QString erreur;
    const QList<ActionSuivie> actions = depot.findAllActions(&erreur);
    for (const ActionSuivie &a : actions) {
        if (a.symbole == symbole) {
            message(tr("%1 est déjà suivi.").arg(symbole), true);
            return;
        }
    }

    m_aAjouter = symbole;
    m_file.clear();
    m_file << symbole;
    commencer();
}

void BoursePage::actualiserTout()
{
    if (m_enCours)
        return;

    BourseRepository depot;
    QString erreur;
    const QList<ActionSuivie> actions = depot.findAllActions(&erreur);
    if (actions.isEmpty()) {
        message(tr("Aucune action suivie : ajoutez d'abord un symbole."), true);
        return;
    }

    m_aAjouter.clear();
    m_file.clear();
    for (const ActionSuivie &a : actions)
        m_file << a.symbole;
    commencer();
}

void BoursePage::commencer()
{
    const QString cle = m_cle->text().trimmed();
    QSettings().setValue(QStringLiteral("bourse/cle"), cle);

    if (cle.isEmpty()) {
        message(tr("Saisissez votre clé API Alpha Vantage avant d'actualiser."), true);
        m_file.clear();
        m_aAjouter.clear();
        return;
    }

    m_enCours = true;
    m_boutonSuivre->setEnabled(false);
    m_boutonActualiser->setEnabled(false);
    m_boutonRetirer->setEnabled(false);
    message(tr("Actualisation en cours…"), false);
    lancerSuivant();
}

void BoursePage::lancerSuivant()
{
    if (m_file.isEmpty()) {
        terminer(true);
        return;
    }
    const QString symbole = m_file.takeFirst();
    m_service.demander(symbole, m_cle->text().trimmed());
}

void BoursePage::terminer(bool succes)
{
    m_enCours = false;
    m_file.clear();
    m_boutonSuivre->setEnabled(true);
    m_boutonActualiser->setEnabled(true);
    m_boutonRetirer->setEnabled(true);
    if (succes) {
        m_symbole->clear();
        message(tr("Cours à jour."), false);
    }
}

void BoursePage::surCours(const QString &symbole, const QList<CoursBourse> &cours)
{
    BourseRepository depot;
    QString erreur;

    if (symbole == m_aAjouter) {
        ActionSuivie action;
        action.symbole = symbole;
        if (!depot.addAction(action, &erreur)) {
            message(tr("Ajout impossible : ") + erreur, true);
            m_aAjouter.clear();
            terminer(false);
            return;
        }
        m_aAjouter.clear();
        m_symboleChoisi = symbole;
    }

    if (!depot.saveCours(cours, &erreur)) {
        message(tr("Enregistrement impossible : ") + erreur, true);
        terminer(false);
        return;
    }

    DataNotifier::instance().notifier();   // les ecrans se rechargent
    lancerSuivant();
}

void BoursePage::surEchec(const QString &symbole, const QString &texte)
{
    if (symbole == m_aAjouter) {
        m_aAjouter.clear();
        message(tr("%1 n'a pas été ajouté. %2").arg(symbole, texte), true);
    } else {
        message(texte, true);
    }
    terminer(false);
}

void BoursePage::retirer()
{
    if (m_enCours || m_symboleChoisi.isEmpty())
        return;

    const auto reponse = QMessageBox::question(
        this, tr("Retirer l'action"),
        tr("Ne plus suivre %1 ? Ses cours enregistrés seront supprimés.").arg(m_symboleChoisi),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes)
        return;

    BourseRepository depot;
    QString erreur;
    if (!depot.removeAction(m_symboleChoisi, &erreur)) {
        message(tr("Suppression impossible : ") + erreur, true);
        return;
    }
    m_symboleChoisi.clear();
    DataNotifier::instance().notifier();
}
