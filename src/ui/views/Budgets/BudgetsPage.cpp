#include "BudgetsPage.h"

#include "../../../core/router/AppRouter.h"
#include "../../../core/services/DataNotifier.h"
#include "../../components/CategoryBadge.h"
#include "../../components/Icon.h"
#include "../../components/IconButton.h"
#include "../../components/PageHeader.h"
#include "../../dialogs/BudgetDialog.h"
#include "../../utils/Formatage.h"
#include "../../utils/MessageBoxUtils.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVariantList>
#include <QVariantMap>
#include <QVBoxLayout>
#include <QtMath>

BudgetsPage::BudgetsPage(QWidget *parent)
    : QWidget(parent)
    , m_moisCourant(QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1))
{
    buildUi();

    connect(m_btnMoisPrec, &QPushButton::clicked, this, &BudgetsPage::onMoisPrecedent);
    connect(m_btnMoisSuiv, &QPushButton::clicked, this, &BudgetsPage::onMoisSuivant);
    connect(this, &BudgetsPage::voirDepensesRequested, this,
            [this](const QList<int> &categoryIds, const QDate &mois) {
        const QDate debut(mois.year(), mois.month(), 1);
        const QDate fin(mois.year(), mois.month(), mois.daysInMonth());
        ouvrirTransactions(categoryIds, debut, fin);
    });
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &BudgetsPage::rafraichir);

    rafraichir();
}

void BudgetsPage::buildUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(16);

    auto *entete = new PageHeader(
        tr("Budgets"), tr("Vos plafonds de dépenses et où vous en êtes."), this);

    m_btnMoisPrec = new IconButton(QStringLiteral("chevron-left"), tr("Mois précédent"),
                                   this, QSize(16, 16));
    m_btnMoisPrec->setFixedSize(32, 34);

    m_moisLabel = new QLabel(this);
    m_moisLabel->setMinimumWidth(145);
    m_moisLabel->setAlignment(Qt::AlignCenter);
    m_moisLabel->setProperty("role", QStringLiteral("month-selector"));

    m_btnMoisSuiv = new IconButton(QStringLiteral("chevron-right"), tr("Mois suivant"),
                                   this, QSize(16, 16));
    m_btnMoisSuiv->setFixedSize(32, 34);

    auto *dateSelectorBox = new QHBoxLayout();
    dateSelectorBox->setSpacing(6);
    dateSelectorBox->addWidget(m_btnMoisPrec);
    dateSelectorBox->addWidget(m_moisLabel);
    dateSelectorBox->addWidget(m_btnMoisSuiv);

    auto *btnNouveau = new QPushButton(tr("Nouveau budget"), this);
    btnNouveau->setCursor(Qt::PointingHandCursor);
    btnNouveau->setProperty("variant", QStringLiteral("primary"));
    Icon::setThemedButtonIcon(btnNouveau, QStringLiteral("plus"));
    connect(btnNouveau, &QPushButton::clicked, this, &BudgetsPage::onNouveauBudget);

    entete->actionsLayout()->addLayout(dateSelectorBox);
    entete->actionsLayout()->addSpacing(12);
    entete->actionsLayout()->addWidget(btnNouveau);
    mainLayout->addWidget(entete);

    // 2. Bannière d'alerte de dépassement
    m_alerteBanner = new QFrame(this);
    m_alerteBanner->setObjectName(QStringLiteral("budgetAlertBanner"));

    auto *alerteLayout = new QHBoxLayout(m_alerteBanner);
    alerteLayout->setContentsMargins(16, 10, 16, 10);
    alerteLayout->setSpacing(12);

    auto *iconeAlerte = new Icon(QStringLiteral("triangle-exclamation-point"), QSize(18, 18),
                                 m_alerteBanner);
    iconeAlerte->setAccessibleName(tr("Alerte de dépassement"));
    m_alerteTexte = new QLabel(m_alerteBanner);
    m_alerteTexte->setObjectName(QStringLiteral("budgetAlertText"));
    m_alerteTexte->setWordWrap(true);

    m_btnVoirDepenses = new QPushButton(tr("Voir les dépenses"), m_alerteBanner);
    m_btnVoirDepenses->setCursor(Qt::PointingHandCursor);
    m_btnVoirDepenses->setProperty("variant", QStringLiteral("secondary"));
    connect(m_btnVoirDepenses, &QPushButton::clicked, this, [this]() {
        emit voirDepensesRequested(m_alerteCategoryIds, m_moisCourant);
    });

    alerteLayout->addWidget(iconeAlerte);
    alerteLayout->addWidget(m_alerteTexte, 1);
    alerteLayout->addWidget(m_btnVoirDepenses);
    m_alerteBanner->hide();
    mainLayout->addWidget(m_alerteBanner);

    // 3. Ligne des 4 cartes KPI
    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);
    kpiRow->addWidget(buildKpiCard(tr("Total budgeté"), QStringLiteral("piggy-bank"),
                                   m_kpiTotalValeur, m_kpiTotalSousTitre), 1);
    kpiRow->addWidget(buildKpiCard(tr("Dépensé"), QStringLiteral("trending-down"),
                                   m_kpiDepenseValeur, m_kpiDepenseSousTitre), 1);
    kpiRow->addWidget(buildKpiCard(tr("Reste à dépenser"), QStringLiteral("credit-card"),
                                   m_kpiResteValeur, m_kpiResteSousTitre), 1);
    kpiRow->addWidget(buildKpiCard(tr("Budgets dépassés"),
                                   QStringLiteral("triangle-exclamation-point"),
                                   m_kpiDepassesValeur, m_kpiDepassesSousTitre), 1);
    mainLayout->addLayout(kpiRow);

    // 4. Carte principale "Suivi des budgets"
    auto *suiviCard = new QFrame(this);
    suiviCard->setProperty("role", QStringLiteral("card"));

    auto *suiviLayout = new QVBoxLayout(suiviCard);
    suiviLayout->setContentsMargins(20, 18, 20, 18);
    suiviLayout->setSpacing(14);

    auto *headerSuivi = new QHBoxLayout();
    auto *suiviTitre = new QLabel(tr("Suivi des budgets"), suiviCard);
    suiviTitre->setProperty("role", QStringLiteral("card-title"));

    auto *legende = new QLabel(
        tr("<span style='color:#10B981;'>●</span> Moins de 80 % : sous contrôle &nbsp;&nbsp;"
           "<span style='color:#F59E0B;'>●</span> 80 à 100 % : attention &nbsp;&nbsp;"
           "<span style='color:#EF4444;'>●</span> Plus de 100 % : dépassé"),
        suiviCard);
    legende->setProperty("role", QStringLiteral("muted"));

    headerSuivi->addWidget(suiviTitre);
    headerSuivi->addStretch();
    headerSuivi->addWidget(legende);
    suiviLayout->addLayout(headerSuivi);

    m_listeScroll = new QScrollArea(suiviCard);
    m_listeScroll->setWidgetResizable(true);
    m_listeScroll->setFrameShape(QFrame::NoFrame);
    m_listeScroll->setProperty("role", QStringLiteral("transparent-scroll"));

    m_listeContainer = new QWidget(m_listeScroll);
    m_listeContainer->setProperty("role", QStringLiteral("transparent-content"));
    m_listeLayout = new QVBoxLayout(m_listeContainer);
    m_listeLayout->setContentsMargins(0, 0, 0, 0);
    m_listeLayout->setSpacing(12);
    m_listeLayout->addStretch();

    m_listeScroll->setWidget(m_listeContainer);
    suiviLayout->addWidget(m_listeScroll, 1);

    mainLayout->addWidget(suiviCard, 1);
}

QFrame *BudgetsPage::buildKpiCard(const QString &titre,
                                  const QString &icone,
                                  QLabel *&valeurLabel,
                                  QLabel *&sousTitreLabel)
{
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("kpiCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    auto *header = new QWidget(card);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(8);

    auto *lblTitre = new QLabel(titre, header);
    lblTitre->setProperty("role", QStringLiteral("kpi-title"));
    auto *iconeLabel = new Icon(icone, QSize(16, 16), header);
    iconeLabel->setAccessibleName(titre);
    headerLayout->addWidget(lblTitre, 1);
    headerLayout->addWidget(iconeLabel);

    valeurLabel = new QLabel(Formatage::montant(0), card);
    valeurLabel->setProperty("role", QStringLiteral("kpi-value"));

    sousTitreLabel = new QLabel(QString(), card);
    sousTitreLabel->setProperty("role", QStringLiteral("kpi-subtitle"));

    layout->addWidget(header);
    layout->addWidget(valeurLabel);
    layout->addWidget(sousTitreLabel);
    return card;
}

void BudgetsPage::clearBudgetCards()
{
    while (m_listeLayout->count() > 1) {
        QLayoutItem *item = m_listeLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
}

QWidget *BudgetsPage::buildBudgetRowCard(const BudgetItemView &item)
{
    auto *card = new QFrame(m_listeContainer);
    card->setObjectName(QStringLiteral("budgetRowCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    // Ligne haute : Nom + badges catégories défilables à gauche ; Dates (début -> fin) + Modifier + Supprimer à droite
    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(8);

    auto *nomLbl = new QLabel(item.nom, card);
    nomLbl->setProperty("role", QStringLiteral("card-title"));
    topRow->addWidget(nomLbl);

    // Zone défilable horizontalement pour les catégories concernées
    auto *badgesContent = new QWidget();
    badgesContent->setProperty("role", QStringLiteral("transparent-content"));
    auto *badgesLayout = new QHBoxLayout(badgesContent);
    badgesLayout->setContentsMargins(0, 0, 0, 0);
    badgesLayout->setSpacing(6);

    for (const Category &cat : item.categories) {
        badgesLayout->addWidget(new CategoryBadge(cat.nom(), cat.couleur(), badgesContent));
    }
    badgesLayout->addStretch();

    auto *badgesScroll = new QScrollArea(card);
    badgesScroll->setWidget(badgesContent);
    badgesScroll->setWidgetResizable(true);
    badgesScroll->setFrameShape(QFrame::NoFrame);
    badgesScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    badgesScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    badgesScroll->setFixedHeight(28);
    badgesScroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    badgesScroll->setProperty("role", QStringLiteral("badge-scroll"));
    topRow->addWidget(badgesScroll, 1);

    // Afficher la fréquence avec l'intervalle exact couvert par ce budget.
    const QString debutStr = item.dateDebut.isValid()
        ? item.dateDebut.toString(QStringLiteral("dd/MM/yyyy"))
        : QStringLiteral("—");
    const QString finStr = item.dateFin.isValid()
        ? item.dateFin.toString(QStringLiteral("dd/MM/yyyy"))
        : QStringLiteral("—");
    QString periodeLabel;
    QDate finTheorique;
    if (item.periode == QStringLiteral("hebdomadaire")) {
        periodeLabel = tr("Hebdomadaire");
        finTheorique = item.dateDebut.addDays(6);
    } else if (item.periode == QStringLiteral("annuelle")) {
        periodeLabel = tr("Annuelle");
        finTheorique = item.dateDebut.addYears(1).addDays(-1);
    } else {
        periodeLabel = tr("Mensuelle");
        finTheorique = item.dateDebut.addMonths(1).addDays(-1);
    }
    // La periode stockee reste un préréglage : les dates reelles font foi.
    if (item.dateFin != finTheorique) {
        periodeLabel = tr("Personnalisée");
    }
    const QString datesTexte = tr("%1 · %2 → %3")
        .arg(periodeLabel, debutStr, finStr);

    auto *datesLbl = new QLabel(datesTexte, card);
    datesLbl->setProperty("role", QStringLiteral("muted"));
    topRow->addWidget(datesLbl);

    const QList<int> categoryIds = item.categoryIds;
    const QDate dateDebut = item.dateDebut;
    const QDate dateFin = item.dateFin;
    auto *btnVoirTransactions = new IconButton(QStringLiteral("arrow-right-left"),
                                               tr("Voir les transactions du budget"),
                                               card, QSize(16, 16));
    btnVoirTransactions->setFixedSize(30, 28);
    connect(btnVoirTransactions, &QPushButton::clicked, this,
            [this, categoryIds, dateDebut, dateFin]() {
        ouvrirTransactions(categoryIds, dateDebut, dateFin);
    });

    const int budgetId = item.id;
    auto *btnEdit = new IconButton(QStringLiteral("pencil"), tr("Modifier le budget"),
                                   card, QSize(16, 16));
    btnEdit->setFixedSize(30, 28);
    connect(btnEdit, &QPushButton::clicked, this, [this, budgetId]() {
        onModifierBudget(budgetId);
    });

    auto *btnDelete = new IconButton(QStringLiteral("trash"), tr("Supprimer le budget"),
                                     card, QSize(16, 16));
    btnDelete->setFixedSize(30, 28);
    connect(btnDelete, &QPushButton::clicked, this, [this, budgetId]() {
        onSupprimerBudget(budgetId);
    });

    topRow->addWidget(btnVoirTransactions);
    topRow->addWidget(btnEdit);
    topRow->addWidget(btnDelete);
    layout->addLayout(topRow);

    // Barre de progression colorée selon le ratio dépensé / plafond et seuil d'alerte
    const double ratio = item.plafond > 0
        ? (static_cast<double>(item.depense) / static_cast<double>(item.plafond)) * 100.0
        : 0.0;
    const int pctAffiche = qRound(ratio);
    const int pctBarre = qBound(0, pctAffiche, 100);

    QString statutKey = QStringLiteral("ok");
    if (item.depense > item.plafond) {
        statutKey = QStringLiteral("danger");
    } else if (pctAffiche >= item.seuilAlerte) {
        statutKey = QStringLiteral("warn");
    }

    auto *bar = new QProgressBar(card);
    bar->setRange(0, 100);
    bar->setValue(pctBarre);
    bar->setTextVisible(false);
    bar->setFixedHeight(8);
    bar->setProperty("role", QStringLiteral("budget-bar"));
    bar->setProperty("status", statutKey);
    layout->addWidget(bar);

    // Ligne basse : Montant dépensé sur plafond + % à gauche ; état restant / dépassé à droite
    auto *bottomRow = new QHBoxLayout();
    auto *montantLbl = new QLabel(
        tr("<b>%1</b> sur %2 · %3 %")
            .arg(Formatage::montant(item.depense),
                 Formatage::montant(item.plafond))
            .arg(pctAffiche),
        card);
    montantLbl->setProperty("role", QStringLiteral("budget-amount"));

    QString statutTexte;
    if (item.depense > item.plafond) {
        statutTexte = tr("Dépassé de %1").arg(Formatage::montant(item.depense - item.plafond));
    } else if (item.depense == item.plafond && item.plafond > 0) {
        statutTexte = tr("Plafond atteint");
    } else {
        statutTexte = tr("Reste %1").arg(Formatage::montant(item.plafond - item.depense));
    }

    auto *statutLbl = new QLabel(statutTexte, card);
    statutLbl->setProperty("role", QStringLiteral("budget-status"));
    statutLbl->setProperty("status", statutKey);

    bottomRow->addWidget(montantLbl);
    bottomRow->addStretch();
    bottomRow->addWidget(statutLbl);
    layout->addLayout(bottomRow);

    return card;
}

void BudgetsPage::ouvrirTransactions(const QList<int> &categoryIds,
                                     const QDate &dateDebut,
                                     const QDate &dateFin)
{
    QVariantList categories;
    for (int categoryId : categoryIds) {
        categories.append(categoryId);
    }

    QVariantMap params;
    params.insert(QStringLiteral("categoryIds"), categories);
    params.insert(QStringLiteral("depensesSeulement"), true);
    if (dateDebut.isValid()) {
        params.insert(QStringLiteral("dateStart"), dateDebut.toString(Qt::ISODate));
    }
    if (dateFin.isValid()) {
        params.insert(QStringLiteral("dateEnd"), dateFin.toString(Qt::ISODate));
    }
    AppRouter::instance().navigateTo(QStringLiteral("transactions"), params);
}

void BudgetsPage::mettreAJourAlerte(const QList<BudgetItemView> &items)
{
    m_alerteCategoryIds.clear();
    const BudgetItemView *premierDepasse = nullptr;
    int nbDepasses = 0;

    for (const BudgetItemView &it : items) {
        if (it.depense > it.plafond) {
            if (!premierDepasse) {
                premierDepasse = &it;
            }
            ++nbDepasses;
            for (int cid : it.categoryIds) {
                if (!m_alerteCategoryIds.contains(cid)) {
                    m_alerteCategoryIds.append(cid);
                }
            }
        }
    }

    if (!premierDepasse) {
        m_alerteBanner->hide();
        return;
    }

    const qint64 ecart = premierDepasse->depense - premierDepasse->plafond;
    QString texte = tr("Budget %1 dépassé de %2.")
                        .arg(premierDepasse->nom, Formatage::montant(ecart));
    if (!premierDepasse->derniereDepenseResume.isEmpty()) {
        texte += QStringLiteral(" ") + premierDepasse->derniereDepenseResume;
    }
    if (nbDepasses > 1) {
        texte += tr(" (%n budget(s) dépassé(s) au total).", nullptr, nbDepasses);
    }

    m_alerteTexte->setText(texte);
    m_alerteBanner->show();
}

QString BudgetsPage::formaterLibelleMois(const QDate &date) const
{
    QLocale fr(QLocale::French);
    QString libelle = fr.toString(date, QStringLiteral("MMMM yyyy"));
    if (!libelle.isEmpty()) {
        libelle[0] = libelle.at(0).toUpper();
    }
    return libelle;
}

void BudgetsPage::rafraichir()
{
    m_moisLabel->setText(formaterLibelleMois(m_moisCourant));

    QString erreur;
    const QList<Budget> budgets = m_budgets.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les budgets :\n%1").arg(erreur));
        return;
    }

    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les catégories :\n%1").arg(erreur));
        return;
    }

    const QList<Transaction> transactions = m_transactions.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les transactions :\n%1").arg(erreur));
        return;
    }

    QHash<int, Category> catById;
    for (const Category &c : categories) {
        catById.insert(c.id(), c);
    }

    const QDate debutMois(m_moisCourant.year(), m_moisCourant.month(), 1);
    const QDate finMois(m_moisCourant.year(), m_moisCourant.month(), m_moisCourant.daysInMonth());

    QList<BudgetItemView> vues;
    qint64 totalBudgete = 0;
    qint64 totalDepense = 0;
    int nbDepasses = 0;
    QStringList nomsDepasses;

    for (const Budget &b : budgets) {
        const QDate debutBudget = b.dateDebut();
        const QDate finBudget = b.dateFin();

        // Vérifie si le budget recouvre le mois sélectionné (si des dates sont définies)
        if (debutBudget.isValid() && finBudget.isValid()) {
            const bool chevaucheMois = (debutBudget <= finMois) && (finBudget >= debutMois);
            if (!chevaucheMois) {
                continue;
            }
        }

        BudgetItemView view;
        view.id = b.id();
        view.nom = b.nom();
        view.periode = b.periode();
        view.dateDebut = debutBudget;
        view.dateFin = finBudget;
        view.categoryIds = b.categoryIds();
        view.plafond = b.plafond();
        view.seuilAlerte = b.seuilAlerte();

        for (int cid : b.categoryIds()) {
            if (catById.contains(cid)) {
                view.categories.append(catById.value(cid));
            }
        }

        qint64 sommePeriode = 0;
        QDate dateDerniere;
        QString nomDerniere;

        for (const Transaction &t : transactions) {
            if (t.type() == Transaction::Type::Approvisionnement) {
                continue;
            }
            if (!b.categoryIds().contains(t.categoryId())) {
                continue;
            }

            const QDate d = t.date();
            const bool apresDebut = !debutBudget.isValid() || d >= debutBudget;
            const bool avantFin = !finBudget.isValid() || d <= finBudget;

            if (apresDebut && avantFin) {
                sommePeriode += t.montant();
                if (!dateDerniere.isValid() || d >= dateDerniere) {
                    dateDerniere = d;
                    nomDerniere = t.nom();
                }
            }
        }

        view.depense = sommePeriode;

        if (dateDerniere.isValid()) {
            view.derniereDepenseResume = tr("Dernière dépense : « %1 » le %2.")
                                              .arg(nomDerniere, dateDerniere.toString(QStringLiteral("dd/MM")));
        }

        totalBudgete += view.plafond;
        totalDepense += view.depense;
        if (view.depense > view.plafond) {
            ++nbDepasses;
            nomsDepasses.append(view.nom);
        }

        vues.append(view);
    }

    // Mise à jour des KPI
    m_kpiTotalValeur->setText(Formatage::montant(totalBudgete));
    m_kpiTotalSousTitre->setText(tr("%n budget(s) actif(s)", nullptr, vues.size()));

    m_kpiDepenseValeur->setText(Formatage::montant(totalDepense));
    const int pctGlobal = totalBudgete > 0
        ? qRound((static_cast<double>(totalDepense) / static_cast<double>(totalBudgete)) * 100.0)
        : 0;
    m_kpiDepenseSousTitre->setText(tr("%1 % du total").arg(pctGlobal));

    const qint64 reste = totalBudgete - totalDepense;
    m_kpiResteValeur->setText(Formatage::montant(qMax<qint64>(0, reste)));
    const QDate aujourdhui = QDate::currentDate();
    if (aujourdhui.year() == m_moisCourant.year() && aujourdhui.month() == m_moisCourant.month()) {
        const int joursRestants = aujourdhui.daysInMonth() - aujourdhui.day();
        m_kpiResteSousTitre->setText(tr("%n jour(s) restant(s)", nullptr, joursRestants));
    } else {
        m_kpiResteSousTitre->setText(formaterLibelleMois(m_moisCourant));
    }

    m_kpiDepassesValeur->setText(QString::number(nbDepasses));
    m_kpiDepassesValeur->setProperty("danger", nbDepasses > 0 ? "true" : "false");
    m_kpiDepassesValeur->style()->unpolish(m_kpiDepassesValeur);
    m_kpiDepassesValeur->style()->polish(m_kpiDepassesValeur);
    m_kpiDepassesSousTitre->setText(nbDepasses > 0
                                        ? nomsDepasses.join(QStringLiteral(", "))
                                        : tr("Aucun dépassement"));

    mettreAJourAlerte(vues);

    clearBudgetCards();
    for (const BudgetItemView &item : vues) {
        m_listeLayout->insertWidget(m_listeLayout->count() - 1, buildBudgetRowCard(item));
    }
}

void BudgetsPage::onMoisPrecedent()
{
    m_moisCourant = m_moisCourant.addMonths(-1);
    rafraichir();
}

void BudgetsPage::onMoisSuivant()
{
    m_moisCourant = m_moisCourant.addMonths(1);
    rafraichir();
}

void BudgetsPage::onNouveauBudget()
{
    QString erreur;
    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    BudgetDialog dlg(categories, Budget(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Budget nouveau = dlg.budget();
    if (!m_budgets.create(nouveau, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de créer le budget :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void BudgetsPage::onModifierBudget(int budgetId)
{
    QString erreur;
    const Budget existant = m_budgets.findById(budgetId, &erreur);
    if (!erreur.isEmpty() || existant.isNull()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger le budget :\n%1").arg(erreur));
        return;
    }

    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    BudgetDialog dlg(categories, existant, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_budgets.update(dlg.budget(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de modifier le budget :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void BudgetsPage::onSupprimerBudget(int budgetId)
{
    QString erreur;
    const Budget existant = m_budgets.findById(budgetId, &erreur);
    if (!erreur.isEmpty() || existant.isNull()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    const QString msg = tr("Supprimer le budget « %1 » ?\n\nCette action est irréversible.")
                            .arg(existant.nom());
    if (MessageBoxUtils::question(this, tr("Supprimer le budget"), msg,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    if (!m_budgets.remove(budgetId, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de supprimer le budget :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}
